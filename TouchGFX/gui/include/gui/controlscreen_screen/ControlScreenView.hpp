#ifndef CONTROLSCREENVIEW_HPP
#define CONTROLSCREENVIEW_HPP

#include <gui_generated/controlscreen_screen/ControlScreenViewBase.hpp>
#include <gui/controlscreen_screen/ControlScreenPresenter.hpp>

class ControlScreenView : public ControlScreenViewBase
{
public:
    void handleClickEvent(const touchgfx::ClickEvent& e) override;
    void handleDragEvent(const touchgfx::DragEvent& e) override;
    void setFanAt(int x);
    bool changingFan;
    ControlScreenView();
    virtual ~ControlScreenView() {}
    void setupScreen() override;
    void tearDownScreen() override;
protected:
    touchgfx::Callback<ControlScreenView, const touchgfx::Slider&, int> fanChanged;
    void showSpeed(const touchgfx::Slider&, int);
};

#endif // CONTROLSCREENVIEW_HPP
