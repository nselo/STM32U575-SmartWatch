#pragma once
#include <gui_generated/healthscreen_screen/HealthScreenViewBase.hpp>
#include <gui/healthscreen_screen/HealthScreenPresenter.hpp>
class HealthScreenView : public HealthScreenViewBase
{
public:
#ifdef LINK_HARDWARE
    void tearDownScreen() override;
#endif
    void setupScreen() override;
    void handleClickEvent(const touchgfx::ClickEvent& e) override;
    void handleTickEvent() override;
private:
    class Trace : public touchgfx::Widget {
    public:
        int points[92];
        void draw(const touchgfx::Rect& dirty) const override;
        touchgfx::Rect getSolidRect() const override {return touchgfx::Rect();}
    } trace;
    touchgfx::TextAreaWithOneWildcard lastLabel;
    touchgfx::Unicode::UnicodeChar lastText[6];
    void updateButton();
    bool measuring;
    unsigned ticks;
    void plot();
};
