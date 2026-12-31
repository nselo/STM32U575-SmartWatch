#ifndef HOMEPAGEVIEW_HPP
#define HOMEPAGEVIEW_HPP

#include <gui_generated/homepage_screen/HomePageViewBase.hpp>
#include <gui/homepage_screen/HomePagePresenter.hpp>

class HomePageView : public HomePageViewBase
{
public:
    HomePageView();
    virtual ~HomePageView() {}
    void setupScreen() override;
    void tearDownScreen() override;
			
		//更新日期和时间
		virtual void updateDate(uint8_t newYear, uint8_t newMonth, uint8_t newDate, uint8_t newWeekDay); 
		virtual void updateTime(uint8_t newHours, uint8_t newMinutes, uint8_t newSeconds);
		
    touchgfx::TextAreaWithOneWildcard aiLabel;
    touchgfx::Unicode::UnicodeChar label[3];
    void handleClickEvent(const touchgfx::ClickEvent& event) override;
    void handleTickEvent() override;
protected:
    touchgfx::Box netBars[3];
    int netState;
		
};

#endif // HOMEPAGEVIEW_HPP
