#include <texts/TextKeysAndLanguages.hpp>
#include <gui/healthscreen_screen/HealthScreenView.hpp>
#include <gui/common/WatchDemo.hpp>
#include <touchgfx/Color.hpp>
#include <touchgfx/hal/HAL.hpp>
using namespace touchgfx;

// One widget avoids a deep chain of overlapping drawables on the MCU.
void HealthScreenView::Trace::draw(const Rect& dirty) const
{
    Rect area=getAbsoluteRect();
    for(int i=0;i<92;i++){
        int y=24-points[i], prev=i?24-points[i-1]:y;
        Rect bar(3*i,y<prev?y:prev,3,2+(y<prev?prev-y:y-prev));
        bar=bar&dirty;
        if(bar.isEmpty()) continue;
        bar.x+=area.x;
        bar.y+=area.y;
        HAL::lcd().fillRect(bar,Color::getColorFromRGB(190,65,59));
    }
}

void HealthScreenView::setupScreen()
{
    HealthScreenViewBase::setupScreen();
    measuring=false;
    ticks=0;
#ifdef LINK_HARDWARE
    hint.setVisible(false);
    lastLabel.setPosition(250,5,68,30);
    lastLabel.setTypedText(TypedText(T_CLOCKSECOND));
    lastLabel.setColor(Color::getColorFromRGB(135,77,23));
    Unicode::snprintf(lastText,6,"Last");
    lastLabel.setWildcard(lastText);
    add(lastLabel);
#endif
    trace.setPosition(22,140,276,26);
    add(trace);
    updateButton();
    plot();
}

void HealthScreenView::updateButton()
{
    stopLabel.setVisible(measuring);
    measureLabel.setVisible(!measuring);
    stopLabelBox.setColor(measuring?Color::getColorFromRGB(255,199,189):Color::getColorFromRGB(169,229,190));
    stopLabelBox.invalidate();
}

void HealthScreenView::plot()
{
    int rate=0,sat=0;
    if(measuring){
#ifdef LINK_HARDWARE
        const WatchPulse& p=*watch_pulse();
        if(!watch_sampling()){
            measuring=false;
            updateButton();
        }
        rate=p.bpm;
        sat=p.spo2;
        for(int i=0;i<92;i++) trace.points[i]=p.wave[i];
#else
        const int wave[]={0,1,4,10,15,12,8,5,4,6,5,3,2,1,0,0,0,0,0,0,0,0,0};
        for(int i=0;i<92;i++) trace.points[i]=wave[(i+ticks/2)%23];
        rate=76+ticks/90%5;
        sat=98+ticks/90%2;
#endif
    }
    if(!measuring) for(int i=0;i<92;i++) trace.points[i]=0;
#ifdef LINK_HARDWARE
    // Hold each valid channel independently until power off, including across page changes.
    static int lastRate=0,lastSat=0;
    bool held=(lastRate && !rate) || (lastSat && !sat);
    if(rate>0) lastRate=rate;
    if(sat>0) lastSat=sat;
    rate=lastRate;
    sat=lastSat;
    if(lastLabel.isVisible()!=held){
        lastLabel.invalidate();
        lastLabel.setVisible(held);
        lastLabel.invalidate();
    }
#endif
    Unicode::snprintf(pulseBuffer,PULSE_SIZE,rate?"%d":"--",rate);
    Unicode::snprintf(oxygenBuffer,OXYGEN_SIZE,sat?"%d":"--",sat);
    pulse.invalidate();
    oxygen.invalidate();
    trace.invalidate();
}

void HealthScreenView::handleTickEvent()
{
    if(measuring && ++ticks%4==0) plot();
}
void HealthScreenView::handleClickEvent(const ClickEvent& e)
{
    HealthScreenViewBase::handleClickEvent(e);
    if(e.getType()!=ClickEvent::RELEASED || !stopLabelBox.getRect().intersect(e.getX(),e.getY())) return;
    measuring=!measuring;
#ifdef LINK_HARDWARE
    measuring=watch_measure(measuring)!=0;
#endif
    updateButton();
    plot();
}

#ifdef LINK_HARDWARE
void HealthScreenView::tearDownScreen()
{
    watch_measure(0);
    HealthScreenViewBase::tearDownScreen();
}
#endif
