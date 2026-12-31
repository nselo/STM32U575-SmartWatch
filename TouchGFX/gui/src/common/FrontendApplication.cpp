#include <gui/common/FrontendApplication.hpp>

FrontendApplication::FrontendApplication(Model& m, FrontendHeap& heap)
    : FrontendApplicationBase(m, heap),aiActive(false),aiCallback(this,&FrontendApplication::enterAI)
{

}

#include <gui/common/WatchDemo.hpp>
#if defined(_WIN32) && !defined(LINK_HARDWARE)
#include <windows.h>
#endif
void FrontendApplication::handleClickEvent(const touchgfx::ClickEvent& event)
{
    FrontendApplicationBase::handleClickEvent(event);
#if defined(_WIN32) && !defined(LINK_HARDWARE)
    if(event.getType()==touchgfx::ClickEvent::RELEASED && WatchDemo::prefs().sound)
        MessageBeep(MB_OK);
#elif defined(LINK_HARDWARE)
    if(event.getType()==touchgfx::ClickEvent::RELEASED && WatchDemo::prefs().sound) watch_click();
#endif
}

#include <gui/common/FrontendHeap.hpp>
#include <touchgfx/transitions/NoTransition.hpp>
#ifdef LINK_HARDWARE
#include "watch_ai.h"
#endif
void FrontendApplication::enterAI()
{
    makeTransition<AIScreen,AIPresenter,NoTransition,Model>(&currentScreen,&currentPresenter,frontendHeap,&currentTransition,&model);
}
void FrontendApplication::openAI()
{
    if(!aiActive)pendingScreenTransitionCallback=&aiCallback;
}
void FrontendApplication::checkKey()
{
#ifdef LINK_HARDWARE
    int key=ai_key();
    if(key==2){ai_cancel();gotoHomePageScreenNoTransition();}
    if(key==1){
        if(!aiActive)openAI();
        else if(ai_state()==AI_LISTEN)ai_stop();
        else if(ai_state()==AI_ERROR || ai_state()==AI_DONE)pendingScreenTransitionCallback=&aiCallback;
    }
#endif
}
