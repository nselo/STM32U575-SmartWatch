#include <gui/settingsscreen_screen/SettingsScreenView.hpp>
#include <gui/common/WatchDemo.hpp>
#include <touchgfx/hal/HAL.hpp>
#include <touchgfx/Color.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <string.h>
#ifdef LINK_HARDWARE
#include "watch_wifi.h"
#include "watch_profile.h"
#endif
using namespace touchgfx;

namespace {
const char *keys[]={
    "1234567890qwertyuiopasdfghjkl-zxcvbnm._+",
    "1234567890QWERTYUIOPASDFGHJKL-ZXCVBNM._+",
    "1234567890!@#$%&*()=:-+._"
};
const char *stateText()
{
#ifdef LINK_HARDWARE
    return wifi_status();
#else
    return "Simulator";
#endif
}
const char special[]="_!@#$%&*";
const unsigned char glyph[][7]={
    {0,0,0,0,0,0,31},{4,4,4,4,4,0,4},{14,17,23,21,23,16,14},
    {10,10,31,10,31,10,10},{4,15,20,14,5,30,4},{25,26,2,4,8,11,19},
    {12,18,20,8,21,18,13},{0,4,21,14,21,4,0}
};
}

void SettingsScreenView::Panel::draw(const Rect& dirty) const
{
    const Rect origin=getAbsoluteRect();
    const colortype ink=Color::getColorFromRGB(84,45,22);
    const colortype cream=Color::getColorFromRGB(255,240,192);
    const colortype white=Color::getColorFromRGB(255,251,234);
    const colortype gold=Color::getColorFromRGB(255,204,131);
    const colortype green=Color::getColorFromRGB(172,228,189);
    auto fill=[&](int x,int y,int w,int h,colortype color){
        Rect r=Rect(x,y,w,h)&dirty;
        if(r.isEmpty()) return;
        r.x+=origin.x; r.y+=origin.y;
        HAL::lcd().fillRect(r,color);
    };
    auto label=[&](int x,int y,int w,const char* s){
        if(!s[0]) return;
        const char *mark=strchr(special,s[0]);
        if(mark && !s[1]){
            for(int j=0;j<7;j++) for(int k=0;k<5;k++)
                if(glyph[mark-special][j]&(16>>k)) fill(x+w/2-5+2*k,y+5+2*j,2,2,ink);
            return;
        }
        Rect r(x,y,w,26),clip=r&dirty;
        if(clip.isEmpty()) return;
        clip.x-=x; clip.y-=y;
        r.x+=origin.x; r.y+=origin.y;
        LCD::StringVisuals style;
        style.font=TypedText(T_CLOCKSECOND).getFont();
        style.color=ink; style.alignment=CENTER;
        Unicode::UnicodeChar buf[32];
        Unicode::fromUTF8((const uint8_t*)s,buf,32);
        HAL::lcd().drawString(r,clip,style,buf);
    };
    fill(0,0,320,240,cream);
    fill(2,2,68,31,gold); label(2,5,68,"Back");
    label(72,5,182,state);
    fill(255,2,63,31,gold); label(255,5,63,"Off");
    for(int row=0;row<2;row++){
        int y=35+row*30;
        fill(3,y,314,28,row==field?green:white);
        label(4,y+1,68,row?"Key":"SSID");
        const char *s=row?key:name;
        int n=strlen(s);
        for(int j=0;j<n && j<14;j++){
            char c[2]={row?'-':s[(n>14?n-14:0)+j],0};
            label(72+j*17,y+1,20,c);
        }
    }
    for(int i=0;keys[page][i];i++){
        int x=i%10*32,y=96+i/10*28;
        fill(x+1,y,30,26,white);
        char c[2]={keys[page][i],0};
        label(x,y,32,c);
    }
    const char *actions[]={page==0?"ABC":page==1?"123":"abc","Space","Del","Join"};
    for(int i=0;i<4;i++){
        fill(i*80+1,209,78,30,i==3?green:gold);
        label(i*80,211,80,actions[i]);
    }
}

void SettingsScreenView::Panel::tap(int x,int y)
{
    if(x<0 || x>=320 || y<0 || y>=240) return;
    char *s=field?key:name;
    unsigned n=strlen(s);
    char c=0;
    if(y<35){
#ifdef LINK_HARDWARE
        if(x>=255) wifi_disconnect();
#endif
    } else if(y<95) field=(y>=65);
    else if(y>=96 && y<208){
        unsigned i=(y-96)/28*10+x/32;
        if(i<strlen(keys[page])) c=keys[page][i];
    } else if(y>=209){
        switch(x/80){
        case 0: page=(page+1)%3; break;
        case 1: c=' '; break;
        case 2: if(n) s[n-1]=0; break;
        case 3:
#ifdef LINK_HARDWARE
            if(wifi_connect(name,key)) memset(key,0,sizeof key);
#endif
            break;
        }
    }
    // Never send the prefilled password to a different SSID.
    if(!field && (c || (y>=209 && x>=160 && x<240))) memset(key,0,sizeof key);
    if(c && n<(field?63U:32U)){s[n]=c;s[n+1]=0;}
    state=stateText();
    invalidate();
}

void SettingsScreenView::setupScreen()
{
    SettingsScreenViewBase::setupScreen();
    formatSwitch.forceState(WatchDemo::prefs().use24);
    secondsSwitch.forceState(WatchDemo::prefs().seconds);
    soundSwitch.forceState(WatchDemo::prefs().sound);
    entry.setPosition(248,4,70,30);
    entry.setColor(Color::getColorFromRGB(29,107,78));
    entry.setTypedText(TypedText(T_CLOCKSECOND));
    Unicode::snprintf(title,6,"WiFi");
    entry.setWildcard(title);
    add(entry);
    panel.setPosition(0,0,320,240);
    panel.setVisible(false);
    panel.state=stateText();
    panel.field=panel.page=0;
    panel.setTouchable(false);
    memset(panel.name,0,sizeof panel.name);
    memset(panel.key,0,sizeof panel.key);
#ifdef LINK_HARDWARE
    static_assert(sizeof WATCH_LOCAL_SSID<=sizeof panel.name && sizeof WATCH_LOCAL_KEY<=sizeof panel.key,"Profile too long");
    memcpy(panel.name,WATCH_LOCAL_SSID,sizeof WATCH_LOCAL_SSID);
#endif
    add(panel);
}
void SettingsScreenView::handleTickEvent()
{
    SettingsScreenViewBase::handleTickEvent();
    if(panel.isVisible() && panel.state!=stateText()){
        panel.state=stateText();
        panel.invalidate();
    }
}
void SettingsScreenView::handleClickEvent(const ClickEvent& e)
{
    int x=e.getX(),y=e.getY();
    if(panel.isVisible()){
        if(e.getType()==ClickEvent::RELEASED){
            if(x<72 && y<35){
                memset(panel.key,0,sizeof panel.key);
                panel.invalidate();
                panel.setVisible(false);
            } else panel.tap(x,y);
        }
        return;
    }
    if(x>=235 && y<38){
        if(e.getType()==ClickEvent::RELEASED){
#ifdef LINK_HARDWARE
            if(!strcmp(panel.name,WATCH_LOCAL_SSID) && !panel.key[0])
                memcpy(panel.key,WATCH_LOCAL_KEY,sizeof WATCH_LOCAL_KEY);
#endif
            panel.setVisible(true);
            panel.invalidate();
        }
        return;
    }
    SettingsScreenViewBase::handleClickEvent(e);
    WatchDemo::prefs().use24=formatSwitch.getState();
    WatchDemo::prefs().seconds=secondsSwitch.getState();
    WatchDemo::prefs().sound=soundSwitch.getState();
}
