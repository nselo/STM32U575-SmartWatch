#pragma once
#include <gui_generated/settingsscreen_screen/SettingsScreenViewBase.hpp>
#include <gui/settingsscreen_screen/SettingsScreenPresenter.hpp>
class SettingsScreenView : public SettingsScreenViewBase
{
public:
    void setupScreen() override;
    void handleTickEvent() override;
private:
    touchgfx::TextAreaWithOneWildcard entry;
    touchgfx::Unicode::UnicodeChar title[6];
    class Panel : public touchgfx::Widget {
    public:
        int field,page;
        char name[33],key[64];
        const char *state;
        void tap(int x,int y);
        void draw(const touchgfx::Rect& dirty) const override;
        touchgfx::Rect getSolidRect() const override {return touchgfx::Rect(0,0,320,240);}
    } panel;
public:
    void handleClickEvent(const touchgfx::ClickEvent& e) override;
};
