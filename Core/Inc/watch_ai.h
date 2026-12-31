#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum AIState {AI_IDLE, AI_CONNECT, AI_LISTEN, AI_STOP, AI_CONFIRM, AI_THINK, AI_DONE, AI_ERROR};
void ai_init(void);
void ai_service(void);
void ai_edge(void);
int ai_key(void);
void ai_line(char *line);
int ai_start(const char *host,const char *pin);
void ai_cancel(void);
void ai_stop(void);
enum AIState ai_state(void);
const char *ai_message(void);
int ai_pages(void);
const uint8_t *ai_page(int n);
#ifdef __cplusplus
}
#endif
