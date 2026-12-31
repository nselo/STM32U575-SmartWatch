#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>
#ifdef LINK_HARDWARE
#include "watch_wifi.h"
#endif
#include <gui/common/WatchDemo.hpp>
#include <gui/homepage_screen/HomePageView.hpp>

#include <stdio.h>
#include <string.h>
HomePageView::HomePageView()
{

}

void HomePageView::setupScreen()
{
    HomePageViewBase::setupScreen();
    aiLabel.setPosition(42,0,42,26);
    aiLabel.setTypedText(touchgfx::TypedText(T_CLOCKSECOND));
    aiLabel.setColor(touchgfx::Color::getColorFromRGB(84,45,22));
    touchgfx::Unicode::snprintf(label,3,"AI");
    aiLabel.setWildcard(label);
    add(aiLabel);
    netState=-1;
    for(int i=0;i<3;i++){
        netBars[i].setPosition(12+i*7,12-i*4,5,5+i*4);
        add(netBars[i]);
    }
    handleTickEvent();
    textClockSecond.setVisible(WatchDemo::prefs().seconds);
#ifdef LINK_HARDWARE
    int d[5];
    int sec=WatchDemo::readClock(d);
    updateTime(d[3],d[4],sec);
    updateDate(d[0]-2000,d[1],d[2],0);
#endif
    
}

void HomePageView::tearDownScreen()
{
    
}


void HomePageView::updateTime(uint8_t newHours, uint8_t newMinutes, uint8_t newSeconds)
{
		if(!WatchDemo::prefs().use24) newHours=(newHours+11)%12+1;
        Unicode::snprintf(textSystemClockBuffer1, TEXTSYSTEMCLOCKBUFFER1_SIZE, "%02d", newHours);
		Unicode::snprintf(textSystemClockBuffer2, TEXTSYSTEMCLOCKBUFFER2_SIZE, "%02d", newMinutes);
	  textSystemClock.invalidate();
		
		Unicode::snprintf(textClockSecondBuffer, TEXTCLOCKSECOND_SIZE, "%02d", newSeconds);
    textClockSecond.invalidate();	
}
//更新日期
void HomePageView::updateDate(uint8_t newYear, uint8_t newMonth, uint8_t newDate, uint8_t newWeekDay)
{
		Unicode::snprintf(textSystemYearBuffer, TEXTSYSTEMYEAR_SIZE, "%04d", newYear + 2000);
    textSystemYear.invalidate();	
		//
		Unicode::snprintf(textSystemDateBuffer1, TEXTSYSTEMDATEBUFFER1_SIZE, "%02d", newMonth);
		Unicode::snprintf(textSystemDateBuffer2, TEXTSYSTEMDATEBUFFER2_SIZE, "%02d", newDate);
	  textSystemDate.invalidate();
		//
}


void HomePageView::handleTickEvent()
{
    HomePageViewBase::handleTickEvent();
    int online=0;
#ifdef LINK_HARDWARE
    online=wifi_online();
#endif
    if(netState==online) return;
    netState=online;
    for(int i=0;i<3;i++){
        netBars[i].setColor(online?touchgfx::Color::getColorFromRGB(17,123,87):touchgfx::Color::getColorFromRGB(157,142,123));
        netBars[i].invalidate();
    }
}

void HomePageView::handleClickEvent(const touchgfx::ClickEvent& e)
{
    if(e.getX()<88 && e.getY()<30){
        if(e.getType()==touchgfx::ClickEvent::RELEASED)application().openAI();
        return;
    }
    HomePageViewBase::handleClickEvent(e);
}
