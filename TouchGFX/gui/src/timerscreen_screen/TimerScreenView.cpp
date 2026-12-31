#include <gui/timerscreen_screen/TimerScreenView.hpp>
#include <gui/common/WatchDemo.hpp>
using namespace touchgfx;
namespace {
bool running=false;
uint32_t started=0,saved=0;
#ifdef LINK_HARDWARE
uint32_t nowMs(){return watch_ms();}
#else
uint32_t nowMs(){
    using namespace std::chrono;
    return uint32_t(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
#endif
}
void TimerScreenView::setupScreen()
{
    TimerScreenViewBase::setupScreen();
    refresh();
}

void TimerScreenView::refresh()
{
    unsigned cs=(saved+(running?nowMs()-started:0))/10;
    Unicode::snprintf(elapsedBuffer,ELAPSED_SIZE,"%02d:%02d.%02d",int(cs/6000),int(cs/100%60),int(cs%100));
    elapsed.invalidate();
    progress.invalidate();
    progress.setWidth(1+int(cs%6000)*259/5999);
    progress.invalidate();
    pauseLabel.setVisible(running);
    startLabel.setVisible(!running && !saved);
    resumeLabel.setVisible(!running && saved);
}
void TimerScreenView::handleTickEvent()
{

    if(running) refresh();
}
void TimerScreenView::handleClickEvent(const ClickEvent& e)
{
    TimerScreenViewBase::handleClickEvent(e);
    if(e.getType()!=ClickEvent::RELEASED) return;
    if(resetLabelBox.getRect().intersect(e.getX(),e.getY())) {
        running=false;
        saved=0;
    } else if(startLabelBox.getRect().intersect(e.getX(),e.getY())) {
        if(running) saved+=nowMs()-started;
        else started=nowMs();
        running=!running;
    } else return;
    refresh();
    startLabelBox.invalidate();
}
