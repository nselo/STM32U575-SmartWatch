#pragma once
#include <mvp/View.hpp>
#include <mvp/Presenter.hpp>
#include <gui/model/ModelListener.hpp>
#include <touchgfx/widgets/Widget.hpp>
class AIScreen;
class AIPresenter : public touchgfx::Presenter, public ModelListener {
public:
    AIPresenter(AIScreen&) {}
    void activate() override {}
    void deactivate() override {}
};
class AIScreen : public touchgfx::View<AIPresenter> {
public:
    void setupScreen() override;
    void tearDownScreen() override;
    void handleTickEvent() override;
    void handleClickEvent(const touchgfx::ClickEvent& e) override;
private:
    class Panel : public touchgfx::Widget {
    public:
        int page,phase,field,state;
        bool editing;
        const char *msg;
        void draw(const touchgfx::Rect& dirty) const override;
        touchgfx::Rect getSolidRect() const override {return touchgfx::Rect(0,0,320,240);}
    } panel;
    unsigned ticks;
    void begin();
};
