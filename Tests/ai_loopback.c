/* Host-only harness: translate outbound CIPSEND into TCP payload via stdio. */
#define main ai_unit_test
#include "ai_host.c"
#undef main

int main(void)
{
    char input[1024];
    wifi_init();
    connected=1;
    if(!ai_start("127.0.0.1","012345"))return 2;
    ai_service();
    feed("OK\r\nCONNECT\r\nOK\r\n");
    while(ai_state()!=AI_DONE && ai_state()!=AI_ERROR){
        wifi_service();ai_service();wifi_service();
        if(step==PROMPT){
            feed("OK\r\n> ");
            fwrite(tx,1,length,stdout);fflush(stdout);
            feed("SEND OK\r\n");
        }
        if(!fgets(input,sizeof input,stdin))return 3;
        for(char *s=input;*s;){
            char part[44]={0};
            unsigned n=strlen(s);if(n>43)n=43;
            memcpy(part,s,n);ipd(part);s+=n;
        }
    }
    if(ai_state()!=AI_DONE)return 4;
    for(int p=0;p<=ai_pages();p++){
        for(int i=0;i<4320;i++)printf("%02x",ai_page(p)[i]);
        puts("");
    }
    return 0;
}
