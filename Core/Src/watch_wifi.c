/* ESP-12F on the FS-STM32db. No command waits in the GUI thread. */
#include "watch_wifi.h"
#include "watch_board.h"
#include "watch_profile.h"
static int autoJoin;
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include "watch_ai.h"
static volatile int overflow;
#ifndef WIFI_HOST_TEST
#include "main.h"
#endif

enum Step { IDLE, PROBE, ECHO, MODE, JOIN, CHECK, SNTP, WAIT_TIME, QUERY, LEAVE, MUX, OPEN, PROMPT, SENDING, CLOSE };
static enum Step step;
static unsigned deadline, nextCheck, nextSync;
static int connected, synced, attempts, requested, ip, gotTime;
static const char *status="Offline";
static char join[224],line[256];
static unsigned used;
static char tx[832];
static volatile unsigned sent, length;
static volatile unsigned head,tail;
static volatile unsigned char rx[4096];

static void wipe(char *p,unsigned n)
{
    volatile char *q=p;
    while(n--) *q++=0;
}

#ifndef WIFI_HOST_TEST
void UART5_IRQHandler(void)
{
    unsigned flags=UART5->ISR;
    if(flags&(USART_ISR_ORE|USART_ISR_FE|USART_ISR_NE))
        UART5->ICR=USART_ICR_ORECF|USART_ICR_FECF|USART_ICR_NECF;
    if(flags&USART_ISR_RXNE_RXFNE){
        unsigned char c=UART5->RDR;
        unsigned n=(head+1)&4095;
        if(n!=tail){rx[head]=c; head=n;} else overflow=1;
    }
    if((flags&USART_ISR_TXE_TXFNF) && (UART5->CR1&USART_CR1_TXEIE_TXFNFIE)){
        if(sent<length){
            UART5->TDR=tx[sent];
            tx[sent++]=0;
        }
        if(sent>=length) UART5->CR1&=~USART_CR1_TXEIE_TXFNFIE;
    }
}
static void uart_init(void)
{
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_UART5_CLK_ENABLE();
    GPIO_InitTypeDef io={0};
    io.Pin=GPIO_PIN_12;
    io.Mode=GPIO_MODE_AF_PP;
    io.Pull=GPIO_PULLUP;
    io.Speed=GPIO_SPEED_FREQ_HIGH;
    io.Alternate=GPIO_AF8_UART5;
    HAL_GPIO_Init(GPIOC,&io);
    io.Pin=GPIO_PIN_2;
    HAL_GPIO_Init(GPIOD,&io);
    UART5->CR1=0;
    UART5->BRR=(HAL_RCC_GetPCLK1Freq()+57600U)/115200U;
    UART5->CR1=USART_CR1_UE|USART_CR1_TE|USART_CR1_RE|USART_CR1_RXNEIE_RXFNEIE;
    HAL_NVIC_SetPriority(UART5_IRQn,6,0);
    HAL_NVIC_EnableIRQ(UART5_IRQn);
}
#endif

static void command(enum Step s,const char *str,unsigned timeout)
{
    step=s;
    deadline=watch_ms()+timeout;
    unsigned n=strlen(str);
#ifndef WIFI_HOST_TEST
    HAL_NVIC_DisableIRQ(UART5_IRQn);
#endif
    memcpy(tx,str,n);
    tx[n++]='\r'; tx[n++]='\n';
    sent=0; length=n;
#ifndef WIFI_HOST_TEST
    UART5->CR1|=USART_CR1_TXEIE_TXFNFIE;
    HAL_NVIC_EnableIRQ(UART5_IRQn);
#endif
}
void wifi_init(void)
{
#ifndef WIFI_HOST_TEST
    uart_init();
#endif
    autoJoin=WATCH_LOCAL_SSID[0]!=0;
    nextCheck=watch_ms()+2500;
}
int wifi_online(void){return connected;}
const char *wifi_status(void){return status;}
static int due(unsigned when){return (int32_t)(watch_ms()-when)>=0;}
static void idle(const char *msg)
{
    wipe(join,sizeof join);
    requested=0;
    step=IDLE;
    status=msg;
    nextCheck=watch_ms()+(connected?30000:15000);
}
/* Single active-mode TCP connection, shared AT command scheduler. */
static char address[16], outgoing[820], incoming[832];
static unsigned inlen, remaining;
static int channel, closing;

enum { DOWN, OPENING, UP, BROKEN };
int wifi_link(void){return channel;}
int wifi_open(const char *host)
{
    /* Let the user open AI during the SNTP polling interval. */
    if(connected && step==WAIT_TIME){step=IDLE;nextSync=watch_ms()+30000;}
    if(!connected || step!=IDLE || channel!=DOWN || !*host || strlen(host)>15 ||
       strspn(host,"0123456789.")!=strlen(host)) return 0;
    strcpy(address,host);
    channel=OPENING;
    closing=0;
    inlen=remaining=0;
    command(MUX,"AT+CIPMUX=0",3000);
    return 1;
}
int wifi_send(const char *msg)
{
    if(channel!=UP || *outgoing || strlen(msg)>sizeof outgoing-4 || closing) return 0;
    strcpy(outgoing,msg);
    return 1;
}
void wifi_close(void)
{
    if(channel!=DOWN) closing=1;
}
static void lost(void)
{
    channel=closing?DOWN:BROKEN;
    closing=0;
    inlen=remaining=0;
    wipe(outgoing,sizeof outgoing);
    idle(connected?(synced?"Online UTC+8":"Online no NTP"):"Offline");
}
static void tcp_schedule(void)
{
    if(channel==BROKEN && closing){
        command(CLOSE,"AT+CIPCLOSE",2000);
        return;
    }
    if(channel!=UP) return;
    if(closing){command(CLOSE,"AT+CIPCLOSE",2000);return;}
    if(*outgoing){
        char cmd[40];
        snprintf(cmd,sizeof cmd,"AT+CIPSEND=%u",(unsigned)strlen(outgoing)+2);
        command(PROMPT,cmd,3000);
    }
}
static void tcp_byte(unsigned char c)
{
    if(c=='\n'){
        incoming[inlen]=0;
        if(channel==UP && !closing && inlen) ai_line(incoming);
        inlen=0;
    }else if(c!='\r'){
        if(c<32 || c>126 || inlen>=sizeof incoming-1){overflow=1;return;}
        incoming[inlen++]=c;
    }
}
static int tcp_reply(const char *s)
{
    if(!strcmp(s,"CLOSED") && channel!=DOWN){lost();return 1;}
    if(step<MUX) return 0;
    if(!strcmp(s,"ERROR") || !strcmp(s,"FAIL") || !strcmp(s,"SEND FAIL") ||
       !strcmp(s,"ALREADY CONNECTED") || !strncmp(s,"busy",4)){
        lost();return 1;
    }
    if(step==MUX && !strcmp(s,"OK")){
        char cmd[64];
        snprintf(cmd,sizeof cmd,"AT+CIPSTART=\"TCP\",\"%s\",8765",address);
        command(OPEN,cmd,9000);
    }else if(step==OPEN && !strcmp(s,"OK")){
        channel=UP; step=IDLE;
    }else if(step==SENDING && !strcmp(s,"SEND OK")){
        step=IDLE;
    }else if(step==CLOSE && !strcmp(s,"OK")) lost();
    return 1;
}

static void check_ip(void)
{
    ip=0;
    command(CHECK,"AT+CIFSR",2500);
}
static void sync_time(void)
{
    attempts=0;
    synced=0;
    nextSync=watch_ms()+600000;
    status="Online + NTP";
    command(SNTP,"AT+CIPSNTPCFG=1,8,\"ntp.aliyun.com\",\"ntp.tencent.com\"",2500);
}
static char *quoted(char *p,const char *s)
{
    *p++='"';
    while(*s){
        if(*s=='"' || *s==',' || *s=='\\') *p++='\\';
        *p++=*s++;
    }
    *p++='"'; *p=0;
    return p;
}
int wifi_connect(const char *name,const char *key)
{
    if(step!=IDLE || channel!=DOWN){
        if(!requested) status="Busy retry";
        return 0;
    }
    if(!*name || strlen(name)>32 || strlen(key)>63 || (*key && strlen(key)<8) ||
       strpbrk(name,"\r\n") || strpbrk(key,"\r\n")){
        status="Check input";
        return 0;
    }
    autoJoin=0; /* Manual joins supersede the boot profile. */
    strcpy(join,"AT+CWJAP=");
    char *p=quoted(join+strlen(join),name);
    *p++=',';
    quoted(p,key);
    requested=1;
    status="Connecting";
    command(PROBE,"AT",1600);
    return 1;
}
void wifi_disconnect(void)
{
    autoJoin=0;
    if(channel==DOWN && (step==IDLE || step==WAIT_TIME)){
        status="Leaving";
        command(LEAVE,"AT+CWQAP",2500);
    }
}
static int number(const char **s)
{
    while(**s==' ') ++*s;
    int n=0,k=0;
    while(**s>='0' && **s<='9'){
        if(++k>4) return -1;
        n=n*10+*(*s)++-'0';
    }
    return k?n:-1;
}
/* ESP-AT returns local time: Wed Dec 16 08:05:03 2026. */
static int set_time(const char *s)
{
    const char *months="JanFebMarAprMayJunJulAugSepOctNovDec";
    while(*s==' ') ++s;
    if(strlen(s)<22 || s[3]!=' ' || s[7]!=' ') return 0;
    int m=0;
    while(m<12 && strncmp(s+4,months+3*m,3)) ++m;
    if(m==12) return 0;
    s+=8;
    int day=number(&s);
    if(*s!=' ') return 0;
    int hour=number(&s);
    if(*s++!=':') return 0;
    int min=number(&s);
    if(*s++!=':') return 0;
    int sec=number(&s);
    if(*s!=' ') return 0;
    int year=number(&s);
    int days[]={31,28,31,30,31,30,31,31,30,31,30,31};
    if(year%4==0) days[1]++;
    if(year<2025 || year>2099 || day<1 || day>days[m] ||
       hour<0 || hour>23 || min<0 || min>59 || sec<0 || sec>59) return 0;
    int d[]={year,m+1,day,hour,min};
    return watch_set_seconds(d,sec);
}
static void failed(void)
{
    if(step==SNTP || step==QUERY){idle("Online no NTP"); return;}
    connected=synced=0;
    idle(step==PROBE?"No AT reply":step==JOIN?"Join failed":"Offline");
}
static void reply(const char *s)
{
    if(channel!=DOWN && (!strcmp(s,"ready") || !strcmp(s,"WIFI DISCONNECT"))){
        connected=synced=0;lost();return;
    }
    if(tcp_reply(s)) return;
    if(!strcmp(s,"ready")){connected=synced=0;idle("Restarted");return;}
    if(!strcmp(s,"WIFI DISCONNECT")){
        connected=synced=0;
        if(step==IDLE || step==WAIT_TIME) idle("Offline");
        return;
    }
    if(step==IDLE || step==WAIT_TIME) return;
    if(!strcmp(s,"ERROR") || !strcmp(s,"FAIL") || !strcmp(s,"SEND FAIL")){failed();return;}
    if(step==CHECK && !strncmp(s,"+CIFSR:STAIP,\"",14) && s[14]>='1' && s[14]<='9') ip=1;
    if(step==QUERY && !strncmp(s,"+CIPSNTPTIME:",13)) gotTime=set_time(s+13);
    if(strcmp(s,"OK")) return;
    switch(step){
    case PROBE: command(ECHO,"ATE0",1000); break;
    case ECHO:
        if(requested) command(MODE,"AT+CWMODE=1",2500);
        else check_ip();
        break;
    case MODE: command(JOIN,join,25000); wipe(join,sizeof join); break;
    case JOIN: connected=synced=0; check_ip(); break;
    case CHECK:
        if(!ip){failed();break;}
        if(!connected || due(nextSync)){
            connected=1;sync_time();
        } else idle(synced?"Online UTC+8":"Online no NTP");
        break;
    case SNTP: step=WAIT_TIME;deadline=watch_ms()+2500;break;
    case QUERY:
        if(gotTime){
            synced=1;
            nextSync=watch_ms()+21600000;
            idle("Online UTC+8");
        } else if(++attempts>=5) failed();
        else {step=WAIT_TIME;deadline=watch_ms()+2000;}
        break;
    case LEAVE: connected=synced=0;idle("Offline");break;
    default: break;
    }
}
void wifi_service(void)
{
    if(overflow){
        overflow=0; tail=head; used=remaining=inlen=0;
        if(channel!=DOWN) lost();
    }
    for(int i=0;i<2048 && tail!=head;i++){
        unsigned char c=rx[tail];
        rx[tail]=0;
        tail=(tail+1)&4095;
        if(remaining){--remaining;tcp_byte(c);continue;}
        if(c=='>' && step==PROMPT){
            used=0;
            command(SENDING,outgoing,5000);
            wipe(outgoing,sizeof outgoing);
            continue;
        }
        if(!used && c==' ') continue;
        if(c==':' && used>5 && !memcmp(line,"+IPD,",5)){
            line[used]=0;
            char *end;
            unsigned long n=strtoul(line+5,&end,10);
            if(*end || n>65535) overflow=1;
            else remaining=(unsigned)n;
            used=0;continue;
        }
        if(c=='\n'){
            line[used]=0;
            if(used) reply(line);
            wipe(line,used);
            used=0;
        } else if(c!='\r' && used<sizeof line-1) line[used++]=c;
    }
    if(step==IDLE){
        if(channel!=DOWN) tcp_schedule();
        else if(due(nextCheck)){
            if(autoJoin && !connected){
                if(wifi_connect(WATCH_LOCAL_SSID,WATCH_LOCAL_KEY)) autoJoin=1;
                else autoJoin=0;
            } else command(PROBE,"AT",1500);
        }
    } else if(due(deadline)){
        if(step>=MUX){lost();return;}
        if(step==WAIT_TIME){gotTime=0;command(QUERY,"AT+CIPSNTPTIME?",2000);}
        else failed();
    }
}
