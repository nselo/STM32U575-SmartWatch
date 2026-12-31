#ifndef HEALTHSCREENPRESENTER_HPP
#define HEALTHSCREENPRESENTER_HPP

#include <gui/model/ModelListener.hpp>
#include <mvp/Presenter.hpp>

using namespace touchgfx;

class HealthScreenView;

class HealthScreenPresenter : public touchgfx::Presenter, public ModelListener
{
public:
    HealthScreenPresenter(HealthScreenView& v);

    /**
     * The activate function is called automatically when this screen is "switched in"
     * (ie. made active). Initialization logic can be placed here.
     */
    virtual void activate();

    /**
     * The deactivate function is called automatically when this screen is "switched out"
     * (ie. made inactive). Teardown functionality can be placed here.
     */
    virtual void deactivate();

    virtual ~HealthScreenPresenter() {};

private:
    HealthScreenPresenter();

    HealthScreenView& view;
};

#endif // HEALTHSCREENPRESENTER_HPP
