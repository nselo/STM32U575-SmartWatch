#include <gui/homepage_screen/HomePageView.hpp>
#include <gui/homepage_screen/HomePagePresenter.hpp>

HomePagePresenter::HomePagePresenter(HomePageView& v)
    : view(v)
{

}

void HomePagePresenter::activate()
{

}

void HomePagePresenter::deactivate()
{

}

//更新日期
void HomePagePresenter::updateTime(uint8_t newHours, uint8_t newMinutes, uint8_t newSeconds)
{
    view.updateTime(newHours, newMinutes, newSeconds);
}

void HomePagePresenter::updateDate(uint8_t newYear, uint8_t newMonth, uint8_t newDate, uint8_t newWeekDay)
{
    view.updateDate(newYear, newMonth, newDate, newWeekDay);
}