#pragma once
#include <gui_generated/timerscreen_screen/TimerScreenViewBase.hpp>
#include <gui/timerscreen_screen/TimerScreenPresenter.hpp>
class TimerScreenView : public TimerScreenViewBase
{
public:
    void setupScreen() override;
    void handleClickEvent(const touchgfx::ClickEvent& e) override;
    void handleTickEvent() override;
private:
    void refresh();
};
