#include <texts/TextKeysAndLanguages.hpp>
#include <touchgfx/Color.hpp>
#include <gui/aboutscreen_screen/AboutScreenView.hpp>

AboutScreenView::AboutScreenView()
{

}

void AboutScreenView::setupScreen()
{
    AboutScreenViewBase::setupScreen();
    version.setPosition(190,60,100,40);
    version.setTypedText(touchgfx::TypedText(T_G5ENVIRONMENTSCREENTEMPERATURE));
    version.setColor(touchgfx::Color::getColorFromRGB(84,45,22));
    touchgfx::Unicode::snprintf(versionText,8,"2.00");
    version.setWildcard(versionText);
    add(version);
}

void AboutScreenView::tearDownScreen()
{
    AboutScreenViewBase::tearDownScreen();
}
