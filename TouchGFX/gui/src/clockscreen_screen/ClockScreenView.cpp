#include <gui/clockscreen_screen/ClockScreenView.hpp>
#include <gui/common/WatchDemo.hpp>
using namespace touchgfx;

void ClockScreenView::setupScreen()
{
    ClockScreenViewBase::setupScreen();
    synced=false;
    WatchDemo::readClock(d);
    refresh();
}

void ClockScreenView::refresh()
{
    Unicode::snprintf(yearBuffer,YEAR_SIZE,"%02d",d[0]);
    year.invalidate();
    Unicode::snprintf(monthBuffer,MONTH_SIZE,"%02d",d[1]);
    month.invalidate();
    Unicode::snprintf(dayBuffer,DAY_SIZE,"%02d",d[2]);
    day.invalidate();
    Unicode::snprintf(hourBuffer,HOUR_SIZE,"%02d",d[3]);
    hour.invalidate();
    Unicode::snprintf(minuteBuffer,MINUTE_SIZE,"%02d",d[4]);
    minute.invalidate();
}
void ClockScreenView::handleClickEvent(const ClickEvent& e)
{
    int x=e.getX(), y=e.getY();
    if(e.getType()==ClickEvent::RELEASED) {
        if(syncBox.getRect().intersect(x,y)) { WatchDemo::readClock(d,true); synced=true; }
        if(y>=67 && y<181 && x>=12 && x<308 && (y<105||y>=140)){
            synced=false;
            int i=x<84?0:1+(x-84)/56;
            int days[]={31,d[0]%4?28:29,31,30,31,30,31,31,30,31,30,31};
            int low[]={2000,1,1,0,0}, high[]={2099,12,days[d[1]-1],23,59};
            d[i]+=y<105?1:-1;
            if(d[i]>high[i]) d[i]=low[i];
            if(d[i]<low[i]) d[i]=high[i];
            days[1]=d[0]%4?28:29;
            if(d[2]>days[d[1]-1]) d[2]=days[d[1]-1];
        }
        refresh();
    }
    if(e.getType()==ClickEvent::RELEASED && applyBox.getRect().intersect(x,y)) { if(synced) WatchDemo::prefs().offset=0; else WatchDemo::saveClock(d); }
    ClockScreenViewBase::handleClickEvent(e);
}


