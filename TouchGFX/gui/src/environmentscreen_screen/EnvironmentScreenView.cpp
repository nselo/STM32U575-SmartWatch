#include <gui/environmentscreen_screen/EnvironmentScreenView.hpp>
#include <gui/common/WatchDemo.hpp>
using namespace touchgfx;

void EnvironmentScreenView::setupScreen()
{
    EnvironmentScreenViewBase::setupScreen();
    ticks=0;
#ifdef LINK_HARDWARE
    hint.setVisible(false);
    handleTickEvent();
#endif
}

void EnvironmentScreenView::handleTickEvent()
{
#ifdef LINK_HARDWARE
    WatchEnvironment s=watch_environment();
    if(ticks++%10) return;
    int t=s.temperature10<0?-s.temperature10:s.temperature10;
    Unicode::snprintf(temperatureBuffer,TEMPERATURE_SIZE,t==999?"--":s.temperature10<0?"-%d.%d":"%d.%d",t/10,t%10);
    Unicode::snprintf(humidityBuffer,HUMIDITY_SIZE,s.humidity<0?"--":"%d",s.humidity);
    Unicode::snprintf(lightBuffer,LIGHT_SIZE,s.lux<0?"--":"%d",s.lux);
#else
    if(++ticks%120) return;
    const int sample[]={0,1,2,1,0,-1,-2,-1};
    int step=sample[ticks/120%8];
    Unicode::snprintf(temperatureBuffer,TEMPERATURE_SIZE,"26.%d",5+step);
    Unicode::snprintf(humidityBuffer,HUMIDITY_SIZE,"%d",58-step);
    Unicode::snprintf(lightBuffer,LIGHT_SIZE,"%d",320+step*13);
#endif
    temperature.invalidate();
    humidity.invalidate();
    light.invalidate();
}
