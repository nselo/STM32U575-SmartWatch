/* Exercise automatic provisioning without importing real private settings. */
#define WIFI_HOST_TEST
#include "watch_profile.h"
#undef WATCH_LOCAL_SSID
#undef WATCH_LOCAL_KEY
#define WATCH_LOCAL_SSID "test-lab"
#define WATCH_LOCAL_KEY "00001111"
#include "../Core/Src/watch_wifi.c"
#include <assert.h>
static unsigned now;
uint32_t watch_ms(void){return now;}
int watch_set_seconds(const int *d,int sec){(void)d;(void)sec;return 0;}
void ai_line(char *s){(void)s;}
int main(void)
{
    wifi_init();
    assert(autoJoin);
    now=2501;
    wifi_service();
    assert(step==PROBE);
    reply("OK");reply("OK");reply("OK");
    assert(step==JOIN && !memcmp(tx,"AT+CWJAP=\"test-lab\",\"00001111\"",30));
    reply("OK");reply("+CIFSR:STAIP,\"192.168.1.20\"");reply("OK");
    assert(wifi_online());
    reply("OK");
    assert(step==WAIT_TIME);
    assert(wifi_open("192.168.1.2"));
    wifi_close();reply("ERROR");wifi_service();reply("ERROR");
    wifi_disconnect();reply("OK");
    assert(!autoJoin);
    puts("PASS: private profile boot, join, AI opens before SNTP, Off disables rejoin");
    return 0;
}
