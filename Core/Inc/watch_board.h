#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct {
    int fan, beep, motor, led1, led3;
} WatchOutputs;
typedef struct {
    int temperature10, humidity, lux; /* -999 if unavailable */
} WatchEnvironment;
typedef struct {
    int bpm, spo2; /* zero until a valid window */
    int wave[92];
} WatchPulse;
void watch_init(void);
void watch_fan_tick(void);
uint32_t watch_ms(void);
void watch_service(void);
void watch_click(void);
WatchOutputs watch_get_outputs(void);
void watch_apply(WatchOutputs state);
int watch_touch(int32_t *x, int32_t *y);
int watch_clock(int *date);
int watch_set_seconds(const int *d,int seconds);
int watch_set_clock(const int *date);
int watch_level(int *x10,int *y10,int calibrate);
WatchEnvironment watch_environment(void);
int watch_measure(int enable);
int watch_sampling(void);
const WatchPulse *watch_pulse(void);
#ifdef __cplusplus
}
#endif
