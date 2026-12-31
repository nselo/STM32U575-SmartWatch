#pragma once
#ifdef __cplusplus
extern "C" {
#endif
void wifi_init(void);
void wifi_service(void);
int wifi_open(const char *host);
int wifi_send(const char *line);
void wifi_close(void);
int wifi_link(void); /* 0 closed, 1 opening, 2 ready, 3 failed */
int wifi_online(void);
const char *wifi_status(void);
int wifi_connect(const char *name,const char *key);
void wifi_disconnect(void);
#ifdef __cplusplus
}
#endif
