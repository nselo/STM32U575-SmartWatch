#include <gui/levelscreen_screen/LevelScreenView.hpp>
#include <gui/common/WatchDemo.hpp>
using namespace touchgfx;
#include <math.h>
#include <stdlib.h>
void LevelScreenView::setupScreen()
{
    LevelScreenViewBase::setupScreen();
    dragging=false;
#ifdef LINK_HARDWARE
    hint.setVisible(false);
    handleTickEvent();
#endif
}

void LevelScreenView::tilt(int x,int y)
{
    // 0.2 degrees per pixel. Clamp the bubble to the inner edge.
    int dx=x-100, dy=y-137;
    float r=sqrtf(float(dx*dx+dy*dy));
    if(r>56) { dx=int(dx*56/r); dy=int(dy*56/r); }
    imageBubble.moveTo(86+dx,123+dy);
    int a=abs(dx)*2, b=abs(dy)*2;
    Unicode::snprintf(textAngleXBuffer,TEXTANGLEX_SIZE,dx<0?"-%d.%d":"%d.%d",a/10,a%10);
    Unicode::snprintf(textAngleYBuffer,TEXTANGLEY_SIZE,dy>0?"-%d.%d":"%d.%d",b/10,b%10);
    textAngleX.invalidate();
    textAngleY.invalidate();
}
void LevelScreenView::handleClickEvent(const ClickEvent& e)
{
    LevelScreenViewBase::handleClickEvent(e);
    int x=e.getX(),y=e.getY();
#ifdef LINK_HARDWARE
    if(e.getType()==ClickEvent::RELEASED && calibrateBox.getRect().intersect(x,y)) watch_level(&x,&y,1);
#else
    dragging=e.getType()==ClickEvent::PRESSED && x>=10 && x<190 && y>=44 && y<230;
    if(dragging) tilt(x,y);
    if(e.getType()==ClickEvent::RELEASED && calibrateBox.getRect().intersect(x,y)) tilt(100,137);
#endif
}
void LevelScreenView::handleDragEvent(const DragEvent& e)
{
    if(dragging) tilt(e.getNewX(),e.getNewY());
    else LevelScreenViewBase::handleDragEvent(e);
}

#ifdef LINK_HARDWARE
void LevelScreenView::handleTickEvent()
{
    int a,b;
    bool ok=watch_level(&a,&b,0);
    if(!ok) a=b=0;
    imageBubble.setVisible(ok);
    int dx=a/2,dy=-b/2;
    float r=sqrtf(float(dx*dx+dy*dy));
    if(r>56){dx=int(dx*56/r);dy=int(dy*56/r);}
    imageBubble.moveTo(86+dx,123+dy);
    Unicode::snprintf(textAngleXBuffer,TEXTANGLEX_SIZE,!ok?"--":a<0?"-%d.%d":"%d.%d",abs(a)/10,abs(a)%10);
    Unicode::snprintf(textAngleYBuffer,TEXTANGLEY_SIZE,!ok?"--":b<0?"-%d.%d":"%d.%d",abs(b)/10,abs(b)%10);
    textAngleX.invalidate();
    textAngleY.invalidate();
}
#endif
