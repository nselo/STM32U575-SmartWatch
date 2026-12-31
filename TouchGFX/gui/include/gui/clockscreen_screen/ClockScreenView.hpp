#pragma once
#include <gui_generated/clockscreen_screen/ClockScreenViewBase.hpp>
#include <gui/clockscreen_screen/ClockScreenPresenter.hpp>
class ClockScreenView : public ClockScreenViewBase
{
public:
    void setupScreen() override;
    void handleClickEvent(const touchgfx::ClickEvent& e) override;
private:
    bool synced;
    int d[5];
    void refresh();
};
