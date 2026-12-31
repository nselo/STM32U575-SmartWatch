#include "watch_ai.h"
#include "watch_wifi.h"
#include "watch_board.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef AI_HOST_TEST
#include "main.h"
#endif

/* 288 x 120, one question and up to three answer pages. */
static uint8_t image[4][4320];
static unsigned rows[4];
static char host[16],pin[7],rid[12],question[385];
static int pages,opening,logged,stopping;
static uint32_t since,serial;
static enum AIState state;
static const char *message="Ready";
static volatile int edge;
static int tracking,pressed,held,event;
static uint32_t changed,down;
void ai_edge(void){edge=1;}
int ai_key(void){int result=event;event=0;return result;}
void ai_init(void)
{
#ifndef AI_HOST_TEST
    GPIO_InitTypeDef io={0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    io.Pin=GPIO_PIN_12;
    io.Mode=GPIO_MODE_IT_FALLING;
    io.Pull=GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA,&io);
    HAL_NVIC_SetPriority(EXTI12_IRQn,7,0);
    HAL_NVIC_EnableIRQ(EXTI12_IRQn);
#endif
}
static void key_sample(int low,uint32_t now)
{
    if(!tracking && !edge) return;
    edge=0;
    if(!tracking){tracking=1;changed=now;}
    if(tracking!=(low?1:2)){tracking=low?1:2;changed=now;}
    if(now-changed<30) return;
    if(low){
        if(!pressed){pressed=1;held=0;down=changed;}
        if(!held && now-down>=900){held=1;event=2;}
    }else{
        if(pressed && !held) event=changed-down>=900?2:1;
        pressed=tracking=0;
    }
}
enum AIState ai_state(void){return state;}
const char *ai_message(void){return message;}
int ai_pages(void){return pages;}
const uint8_t *ai_page(int n){return n>=0 && n<=pages && rows[n]==15?image[n]:NULL;}
static void set(enum AIState s,const char *msg)
{
    state=s;message=msg;since=watch_ms();
}
static void fail(const char *msg)
{
    wifi_close();
    set(AI_ERROR,msg);
}
void ai_cancel(void)
{
    wifi_close();
    memset(pin,0,sizeof pin);
    memset(question,0,sizeof question);
    memset(rows,0,sizeof rows);
    pages=0;
    set(AI_IDLE,"Ready");
}
int ai_start(const char *addr,const char *code)
{
    if(strlen(addr)>15 || strlen(code)!=6 || strspn(code,"0123456789")!=6) return 0;
    const char *p=addr;
    for(int i=0;i<4;i++){
        char *end;
        long v=strtol(p,&end,10);
        if(end==p || end-p>3 || v<0 || v>255 || *end!=(i==3?0:'.'))return 0;
        p=end+1;
    }
    ai_cancel();
    strcpy(host,addr);strcpy(pin,code);
    snprintf(rid,sizeof rid,"%lu",(unsigned long)(watch_ms()+ ++serial));
    opening=logged=stopping=0;
    set(AI_CONNECT,"Connecting");
    return 1;
}
void ai_stop(void)
{
    if(state==AI_LISTEN) stopping=1;
}
static int nibble(char c)
{
    if(c>='0' && c<='9') return c-'0';
    if(c>='a' && c<='f') return c-'a'+10;
    return -1;
}
static int decode(const char *hex,uint8_t *dst,unsigned size)
{
    for(unsigned i=0;i<size;i++){
        int a=nibble(hex[2*i]),b=nibble(hex[2*i+1]);
        if(a<0 || b<0)return 0;
        dst[i]=(a<<4)|b;
    }
    return 1;
}
void ai_line(char *s)
{
    if(state==AI_IDLE || state>=AI_DONE || !logged) return;
    if(!strcmp(s,"DENIED")){fail("Check PIN");return;}
    char *id=strchr(s,' ');
    if(!id)return;
    *id++=0;
    char *arg=strchr(id,' ');
    if(arg)*arg++=0;
    if(strcmp(id,rid))return;
    if(!strcmp(s,"ERR")){
        fail(arg && !strcmp(arg,"PHONE")?"Open phone":arg && !strcmp(arg,"API")?"API error":"Relay busy");
    }else if(!strcmp(s,"READY") && state==AI_CONNECT){
        set(AI_LISTEN,"Listening");
    }else if(!strcmp(s,"Q") && arg && (state==AI_LISTEN || state==AI_STOP)){
        unsigned n=strlen(arg);
        if(!n || n>768 || n%2 || !decode(arg,(uint8_t*)question,n/2) ||
           memchr(question,0,n/2)){fail("Bad question");return;}
        question[n/2]=0;
        /* Rebuild the request from the question received by the MCU. */
        static const char digits[]="0123456789abcdef";
        char out[800];
        int k=snprintf(out,sizeof out,"ASK %s ",rid);
        for(unsigned i=0;i<n/2;i++){
            unsigned char c=question[i];
            out[k++]=digits[c>>4];out[k++]=digits[c&15];
        }
        out[k]=0;
        if(!wifi_send(out)){fail("Send failed");return;}
        set(AI_CONFIRM,"Question");
    }else if(!strcmp(s,"B") && arg && (state==AI_CONFIRM || state==AI_THINK)){
        if(arg[0]<'0'||arg[0]>'3'||arg[1]!=' '){fail("Bad page");return;}
        int page=arg[0]-'0';
        char *data;
        unsigned long row=strtoul(arg+2,&data,10);
        if(data==arg+2 || *data!=' ' || row>=15 || row!=rows[page] || strlen(data+1)!=576 ||
           !decode(data+1,image[page]+288*row,288)){fail("Bad data");return;}
        rows[page]++;
    }else if(!strcmp(s,"THINK") && state==AI_CONFIRM && rows[0]==15){
        set(AI_THINK,"Thinking");
    }else if(!strcmp(s,"END") && state==AI_THINK && arg && strlen(arg)==1 && *arg>='1' && *arg<='3'){
        pages=*arg-'0';
        for(int i=1;i<=pages;i++) if(rows[i]!=15){fail("Missing data");return;}
        set(AI_DONE,"Answer");
        wifi_close();
    }
}
void ai_service(void)
{
#ifndef AI_HOST_TEST
    key_sample(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_12)==GPIO_PIN_RESET,watch_ms());
#endif
    if(state==AI_IDLE || state>=AI_DONE)return;
    uint32_t elapsed=watch_ms()-since;
    if(elapsed>(state==AI_CONNECT?40000U:state==AI_STOP?15000U:50000U)){
        fail(wifi_online()?"Timeout":"Check WiFi");return;
    }
    if(!opening){
        if(wifi_online())opening=wifi_open(host);
        else if(elapsed>30000)fail("Check WiFi");
        return;
    }
    int link=wifi_link();
    if(!link || link==3){fail("Link lost");return;}
    if(link!=2)return;
    char msg[32];
    if(!logged){
        snprintf(msg,sizeof msg,"W %s %s",pin,rid);
        logged=wifi_send(msg);
        if(logged)memset(pin,0,sizeof pin);
    }else if(stopping && state==AI_LISTEN){
        snprintf(msg,sizeof msg,"STOP %s",rid);
        if(wifi_send(msg))set(AI_STOP,"Recognizing");
    }
}
