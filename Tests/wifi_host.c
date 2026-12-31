#define WIFI_HOST_TEST
#include "../Core/Src/watch_wifi.c"
void ai_line(char *s){(void)s;}
#include <assert.h>
#include <stdio.h>
static uint32_t now;
static int writes;
uint32_t watch_ms(void){return now;}
int watch_set_seconds(const int *d,int sec)
{
    assert(d[0]==2026 && d[1]==12 && d[2]==16 && d[3]==8 && d[4]==5 && sec==3);
    ++writes;
    return 1;
}
static void feed(const char *s)
{
    while(*s){
        rx[head]=*s++;
        head=(head+1)&4095;
    }
    wifi_service();
}
static void advance(unsigned ms){now+=ms;wifi_service();}
int main(void)
{
    wifi_init();
    advance(2501);
    assert(step==PROBE);
    advance(1600);
    assert(!wifi_online() && step==IDLE);
    assert(!wifi_connect("a","123"));
    assert(!wifi_connect("a\n","12345678"));
    assert(wifi_connect("demo","12345678"));
    feed("OK\r\nOK\r\nOK\r\nFAIL\r\n");
    assert(!wifi_online() && step==IDLE);
    assert(wifi_connect("demo","12345678"));
    feed("OK\r\nOK\r\nOK\r\n");
    assert(step==JOIN && !join[0]);
    feed("WIFI CONNECTED\r\nWIFI GOT IP\r\nOK\r\n+CIFSR:ST");
    feed("AIP,\"192.168.1.8\"\r\nOK\r\n");
    assert(step==SNTP && wifi_online());
    feed("OK\r\n");
    advance(2600);
    feed("+CIPSNTPTIME:Thu Jan  1 08:00:00 1970\r\nOK\r\n");
    assert(!writes && step==WAIT_TIME);
    advance(2100);
    feed("+CIPSNTPTIME:Wed Dec 16 08:05:03 2026\r\nOK\r\n");
    assert(writes==1 && synced && wifi_online());
    assert(!set_time("Mon Feb 29 12:00:00 2025"));
    assert(!set_time("Mon Dec 16 25:00:00 2026"));
    feed("WIFI DISCONNECT\r\n");
    assert(!wifi_online());
    advance(16000);
    feed("OK\r\nOK\r\n+CIFSR:STAIP,\"10.0.0.2\"\r\nOK\r\nERROR\r\n");
    assert(wifi_online() && !synced && writes==1 && step==IDLE);
    wifi_disconnect();feed("OK\r\n");
    assert(!wifi_online());
    puts("PASS: AT timeout, rejected input, join, IP, UTC+8, invalid clock, disconnect, unsupported SNTP");
}
