#define WIFI_HOST_TEST
#define AI_HOST_TEST
#include "../Core/Src/watch_wifi.c"
#include "../Core/Src/watch_ai.c"
#include <assert.h>
static uint32_t now;
uint32_t watch_ms(void){return now;}
int watch_set_seconds(const int *d,int sec){(void)d;(void)sec;return 0;}
static void feed(const char *s)
{
    while(*s){
        rx[head]=*s++;
        head=(head+1)&4095;
        wifi_service();
    }
    ai_service();
}
static void ipd(const char *s)
{
    char h[32];
    snprintf(h,sizeof h,"+IPD,%u:",(unsigned)strlen(s));
    feed(h);feed(s);
}
int main(void)
{
    ai_edge();key_sample(1,0);key_sample(0,6);key_sample(0,40);assert(!ai_key());
    ai_edge();key_sample(1,50);key_sample(1,85);key_sample(0,100);key_sample(0,140);assert(ai_key()==1);
    ai_edge();key_sample(1,200);key_sample(1,235);key_sample(1,1110);assert(ai_key()==2);
    key_sample(0,1111);key_sample(0,1150);assert(!ai_key());
    wifi_init();connected=1;
    assert(!ai_start("192.168.300.2","000000"));
    assert(ai_start("192.168.1.2","123456"));
    ai_service();assert(step==MUX);
    feed("OK\r\nCONNECT\r\nOK\r\n");
    wifi_service();assert(step==PROMPT);
    feed("OK\r\n> ");
    assert(!memcmp(tx,"W 123456 1\r\n",12));
    feed("SEND OK\r\n");
    ipd("REA");ipd("DY 1\n");
    assert(ai_state()==AI_LISTEN);
    ai_stop();ai_service();wifi_service();
    feed("> ");assert(!memcmp(tx,"STOP 1\r\n",8));
    feed("SEND OK\r\n");
    ipd("Q 999 61\nQ 1 e4");ipd("b8ad\n");
    feed("> ");assert(!memcmp(tx,"ASK 1 e4b8ad\r\n",14));
    feed("SEND OK\r\n");
    char row[650];
    for(int p=0;p<2;p++){
        for(int i=0;i<15;i++){
            int n=snprintf(row,sizeof row,"B 1 %d %d ",p,i);
            memset(row+n,'a',576);strcpy(row+n+576,"\n");
            ipd(row);
        }
        if(!p)ipd("THINK 1\n");
    }
    ipd("END 1 1\n");
    assert(ai_state()==AI_DONE && ai_pages()==1 && ai_page(1)[4319]==0xaa);
    feed("CLOSED\r\nOK\r\n");
    ai_cancel();assert(ai_state()==AI_IDLE && !ai_page(1));
    assert(ai_start("192.168.1.2","123456"));
    ai_service();now+=41000;ai_service();assert(ai_state()==AI_ERROR);
    puts("PASS: debounce, hold, TCP prompts, segmented IPD, stale ID, ASK, pages, cancel, timeout");
    return 0;
}
