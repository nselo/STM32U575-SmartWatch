#pragma once
#include <gui_generated/levelscreen_screen/LevelScreenViewBase.hpp>
#include <gui/levelscreen_screen/LevelScreenPresenter.hpp>
class LevelScreenView : public LevelScreenViewBase
{
public:
#ifdef LINK_HARDWARE
    void handleTickEvent() override;
#endif
    void setupScreen() override;
    void handleClickEvent(const touchgfx::ClickEvent& e) override;
    void handleDragEvent(const touchgfx::DragEvent& e) override;
private:
    bool dragging;
    void tilt(int x,int y);
};
