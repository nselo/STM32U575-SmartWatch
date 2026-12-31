#pragma once
#include <stdint.h>
#ifdef LINK_HARDWARE
#include "watch_board.h"
#else
#include <ctime>
#include <chrono>
#endif
namespace WatchDemo {
struct Preferences {
    bool use24, seconds, sound;
    int date[5];
    long long offset;
};
inline Preferences& prefs() {
    static Preferences state = {true,true,false,{2026,12,16,12,0},0};
    return state;
}
inline int readClock(int* out, bool systemTime=false) {
#ifndef LINK_HARDWARE
    time_t now = time(0) + (systemTime ? 0 : prefs().offset);
    tm t = *localtime(&now);
    out[0]=1900+t.tm_year;
    out[1]=1+t.tm_mon;
    out[2]=t.tm_mday;
    out[3]=t.tm_hour;
    out[4]=t.tm_min;
    return t.tm_sec;
#else
    int sec=watch_clock(out);
    if(sec>=0) return sec;
    for(int i=0;i<5;++i) out[i]=prefs().date[i];
    return 0;
#endif
}
inline void saveClock(int* d) {
#ifndef LINK_HARDWARE
    tm t = {};
    t.tm_year=d[0]-1900;
    t.tm_mon=d[1]-1;
    t.tm_mday=d[2];
    t.tm_hour=d[3];
    t.tm_min=d[4];
    t.tm_isdst=-1;
    time_t value=mktime(&t);
    if(value!=(time_t)-1) prefs().offset=value-time(0);
#else
    if(!watch_set_clock(d)) return;
    for(int i=0;i<5;++i) prefs().date[i]=d[i];
#endif
}
}
