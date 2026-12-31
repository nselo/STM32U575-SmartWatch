#include <gui/common/WatchDemo.hpp>
#include <gui/controlscreen_screen/ControlScreenView.hpp>

ControlScreenView::ControlScreenView() : fanChanged(this, &ControlScreenView::showSpeed)
{

}

void ControlScreenView::setupScreen()
{
    ControlScreenViewBase::setupScreen();
    changingFan=false;
#ifdef LINK_HARDWARE
    WatchOutputs s=watch_get_outputs();
    sliderFan.setValue(s.fan);
    toggleBeep.forceState(s.beep);
    toggleMotor.forceState(s.motor);
    toggleLED1.forceState(s.led1);
    toggleLED3.forceState(s.led3);
#endif
    sliderFan.setNewValueCallback(fanChanged);
    showSpeed(sliderFan, sliderFan.getValue());
}

void ControlScreenView::tearDownScreen()
{
    ControlScreenViewBase::tearDownScreen();
}

void ControlScreenView::showSpeed(const touchgfx::Slider&, int value)
{
    touchgfx::Unicode::snprintf(textFanSpeedBuffer, TEXTFANSPEED_SIZE, "%d", value);
    textFanSpeed.invalidate();
#ifdef LINK_HARDWARE
    WatchOutputs s={value,toggleBeep.getState(),toggleMotor.getState(),toggleLED1.getState(),toggleLED3.getState()};
    watch_apply(s);
#endif
}

void ControlScreenView::setFanAt(int x)
{
    int value=x<=30?0:x>=288?100:((x-30)*100+129)/258;
    sliderFan.setValue(value);
    sliderFan.invalidate();
    showSpeed(sliderFan,value);
}

void ControlScreenView::handleClickEvent(const touchgfx::ClickEvent& e)
{
    if(e.getType()==touchgfx::ClickEvent::PRESSED)
        changingFan=e.getY()>=36 && e.getY()<90 && e.getX()>=10 && e.getX()<310;
    if(changingFan){
        if(e.getType()!=touchgfx::ClickEvent::CANCEL) setFanAt(e.getX());
        if(e.getType()!=touchgfx::ClickEvent::PRESSED) changingFan=false;
        return;
    }
    ControlScreenViewBase::handleClickEvent(e);
    showSpeed(sliderFan,sliderFan.getValue());
}
void ControlScreenView::handleDragEvent(const touchgfx::DragEvent& e)
{
    if(changingFan) setFanAt(e.getNewX());
    else ControlScreenViewBase::handleDragEvent(e);
}
