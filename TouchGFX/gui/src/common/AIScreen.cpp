#include <touchgfx/TypedText.hpp>
#include <gui/common/AIScreen.hpp>
#include <gui/common/FrontendApplication.hpp>
#include <touchgfx/Color.hpp>
#include <touchgfx/hal/HAL.hpp>
#include <texts/TextKeysAndLanguages.hpp>
#include <cstring>
#include <cstdio>
#include <cmath>
#ifdef LINK_HARDWARE
#include "watch_ai.h"
#include "watch_profile.h"
#else
enum {AI_IDLE,AI_CONNECT,AI_LISTEN,AI_STOP,AI_CONFIRM,AI_THINK,AI_DONE,AI_ERROR};
static int ai_state(){return AI_IDLE;}
static void ai_cancel(){}
static void ai_stop(){}
static int ai_pages(){return 0;}
static const uint8_t* ai_page(int){return 0;}
static const char* ai_message(){return "Simulator";}
#endif
using namespace touchgfx;
namespace {
#ifdef LINK_HARDWARE
// Git builds start with the manual editor. Only the private profile enables direct pairing.
char ip[16]=WATCH_LOCAL_IP,code[7]=WATCH_LOCAL_PIN;
#else
char ip[16]={},code[7]={};
#endif
FrontendApplication& app(){return *static_cast<FrontendApplication*>(Application::getInstance());}
}
void AIScreen::begin()
{
    panel.editing=true;
    panel.msg="PC + PIN";
#ifdef LINK_HARDWARE
    if(ai_start(ip,code)) panel.editing=false;
    else if(*ip || *code) panel.msg="Check input";
#else
    panel.msg="Simulator";
#endif
    panel.invalidate();
}
void AIScreen::setupScreen()
{
    app().aiActive=true;
    ticks=0;
    panel.setPosition(0,0,320,240);
    panel.phase=panel.field=panel.page=0;
    panel.state=AI_IDLE;
    add(panel);
    begin();
}
void AIScreen::tearDownScreen()
{
    app().aiActive=false;
    ai_cancel();
}
void AIScreen::handleTickEvent()
{
    if(panel.editing)return;
    int state=ai_state();
    if(state!=panel.state){
        panel.state=state;
        panel.msg=ai_message();
        panel.page=state==AI_DONE?1:0;
        panel.invalidate();
    }
    if(++ticks%8==0 && (state==AI_LISTEN || state==AI_THINK || state==AI_CONNECT)){
        panel.phase=(panel.phase+1)%12;
        Rect part=state==AI_THINK?Rect(256,0,64,45):Rect(66,59,188,121);
        panel.invalidateRect(part);
    }
}
void AIScreen::handleClickEvent(const ClickEvent& e)
{
    if(e.getType()!=ClickEvent::RELEASED)return;
    int x=e.getX(),y=e.getY();
    if(x<0 || x>=320 || y<0 || y>=240)return;
    if(y<42 && x<80){ai_cancel();app().gotoHomePageScreenNoTransition();return;}
    if(panel.editing){
        if(y>=42 && y<112) panel.field=(y>=77);
        else if(y>=112){
            int k=(y-112)/32*4+x/80;
            char *s=panel.field?code:ip;
            unsigned n=strlen(s);
            const char *keys="123D456C789F.0GG";
            char c=keys[k];
            if(c=='G'){begin();return;}
            if(c=='F')panel.field^=1;
            else if(c=='D'){if(n)s[n-1]=0;}
            else if(c=='C')s[0]=0;
            else if(n<(panel.field?6U:15U) && (!panel.field || c!='.')){
                s[n]=c;s[n+1]=0;
            }
        }
        panel.invalidate();
    }else if(y>=190){
        if(panel.state==AI_DONE && x<205){
            if(x<103 && panel.page>0)--panel.page;
            if(x>=103 && panel.page<ai_pages())++panel.page;
            panel.invalidate();
        }else if(panel.state==AI_LISTEN) ai_stop();
        else if(panel.state==AI_DONE || panel.state==AI_ERROR){
            if(panel.state==AI_ERROR && x<160){
                panel.editing=true;panel.msg="PC + PIN";panel.invalidate();
            }else begin();
        }else {ai_cancel();app().gotoHomePageScreenNoTransition();}
    }
}

void AIScreen::Panel::draw(const Rect& dirty) const
{
    Rect base=getAbsoluteRect();
    auto rgb=[](int r,int g,int b){return Color::getColorFromRGB(r,g,b);};
    const colortype ink=rgb(85,47,27),cream=rgb(255,241,196),paper=rgb(255,252,237),
        orange=rgb(255,199,121),mint=rgb(162,224,180),fur=rgb(195,129,73);
    auto fill=[&](int x,int y,int w,int h,colortype color){
        Rect r=Rect(x,y,w,h)&dirty;
        if(r.isEmpty())return;
        r.x+=base.x;r.y+=base.y;
        HAL::lcd().fillRect(r,color);
    };
    auto oval=[&](int x,int y,int a,int b,colortype color){
        for(int j=-b;j<=b;j++){
            int dx=int(a*sqrtf(float(b*b-j*j))/b);
            fill(x-dx,y+j,2*dx+1,1,color);
        }
    };
    auto text=[&](int x,int y,int w,const char *s){
        Rect area(x,y,w,27),r=area&dirty;
        if(r.isEmpty())return;
        r.x-=x;r.y-=y;area.x+=base.x;area.y+=base.y;
        LCD::StringVisuals style;
        style.font=TypedText(T_CLOCKSECOND).getFont();
        style.alignment=CENTER;style.color=ink;
        Unicode::UnicodeChar buf[40];
        Unicode::fromUTF8((const uint8_t*)s,buf,40);
        HAL::lcd().drawString(area,r,style,buf);
    };
    auto button=[&](int x,int w,const char *s,colortype c){
        fill(x,193,w,40,c);text(x,201,w,s);
    };
    fill(0,0,320,240,cream);
    fill(5,5,67,34,orange);text(5,10,67,"Back");
    char title[28];
    if(!editing && state==AI_DONE){
        if(page)snprintf(title,sizeof title,"Answer %d - %d",page,ai_pages());
        else strcpy(title,"Question");
    }else snprintf(title,sizeof title,"%s",msg);
    text(75,10,175,title);
    // Capybara mascot with tiny orange and blinking eyes.
    int cy=23+((!editing && state==AI_THINK && phase<5)?2:0);
    oval(270,cy-10,5,5,ink);oval(302,cy-10,5,5,ink);
    oval(286,cy,22,15,fur);oval(286,cy+5,10,7,orange);
    oval(286,cy+3,3,2,ink);fill(285,cy+4,2,5,ink);
    for(int j=-1;j<=1;j+=2)fill(284+12*j,cy-4,4,phase==3?1:4,ink);
    oval(286,cy-15,6,5,rgb(244,136,38));oval(291,cy-19,3,1,mint);
    if(editing){
        fill(4,43,312,32,field?paper:mint);fill(4,78,312,32,field?mint:paper);
        text(5,47,62,"PC");text(68,47,245,ip);
        char mask[7]="------";mask[strlen(code)]=0;
        text(5,82,62,"PIN");text(68,82,245,mask);
        const char* labels[]={"1","2","3","Del","4","5","6","Clear","7","8","9","Next",".","0","Start"};
        for(int i=0;i<15;i++){
            int x=i%4*80+1,y=i/4*32+112,w=i==14?158:78;
            fill(x,y,w,30,i==14?mint:i%4==3?orange:paper);
            text(x,y+3,w,labels[i]);
        }
        return;
    }
    fill(8,46,304,140,paper);
    const uint8_t *data=ai_page(page);
    if(data && (state==AI_THINK || state==AI_DONE)){
        for(int y=0;y<120;y++){
            int start=-1;
            for(int x=0;x<=288;x++){
                bool on=x<288 && (data[y*36+x/8]&(128>>(x%8)));
                if(on && start<0) start=x;
                if(!on && start>=0){fill(16+start,56+y,x-start,1,ink);start=-1;}
            }
        }
    }else if(state==AI_LISTEN){
        oval(160,86,11,15,ink);fill(149,83,23,14,ink);
        fill(141,90,3,18,ink);fill(176,90,3,18,ink);fill(141,106,38,3,ink);
        fill(158,109,4,9,ink);fill(149,117,22,3,ink);
        for(int i=0;i<17;i++){
            int h=4+((i*7+phase*3)%13);
            fill(76+i*10,150-h,6,2*h,fur);
        }
    }else{
        text(10,95,300,state==AI_ERROR?"Check phone and WiFi":"Group5 AI");
        if(state!=AI_ERROR)for(int i=0;i<3;i++)oval(140+i*20,140,5,5,i==phase/4?ink:orange);
    }
    if(state==AI_DONE){
        button(6,94,"Prev",orange);button(104,98,"Next",orange);button(206,108,"Ask",mint);
    }else if(state==AI_ERROR){
        button(6,151,"Edit",orange);button(162,152,"Retry",mint);
    }else button(6,308,state==AI_LISTEN?"Stop":"Cancel",orange);
}
