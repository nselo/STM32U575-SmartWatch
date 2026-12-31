#pragma once
#include <gui_generated/environmentscreen_screen/EnvironmentScreenViewBase.hpp>
#include <gui/environmentscreen_screen/EnvironmentScreenPresenter.hpp>
class EnvironmentScreenView : public EnvironmentScreenViewBase
{
public:
    void setupScreen() override;
    void handleTickEvent() override;
private:
    unsigned ticks;
};
