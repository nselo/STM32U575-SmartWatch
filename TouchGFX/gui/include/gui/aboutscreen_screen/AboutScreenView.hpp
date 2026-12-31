#ifndef ABOUTSCREENVIEW_HPP
#define ABOUTSCREENVIEW_HPP

#include <gui_generated/aboutscreen_screen/AboutScreenViewBase.hpp>
#include <gui/aboutscreen_screen/AboutScreenPresenter.hpp>

class AboutScreenView : public AboutScreenViewBase
{
public:
    AboutScreenView();
    virtual ~AboutScreenView() {}
    virtual void setupScreen();
    virtual void tearDownScreen();
protected:
    touchgfx::TextAreaWithOneWildcard version;
    touchgfx::Unicode::UnicodeChar versionText[8];
};

#endif // ABOUTSCREENVIEW_HPP
