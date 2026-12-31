#ifndef FRONTENDAPPLICATION_HPP
#define FRONTENDAPPLICATION_HPP

#include <gui_generated/common/FrontendApplicationBase.hpp>

class FrontendHeap;

using namespace touchgfx;

class FrontendApplication : public FrontendApplicationBase
{
public:
    FrontendApplication(Model& m, FrontendHeap& heap);
    virtual ~FrontendApplication() { }

    bool aiActive;
    void openAI();
    void checkKey();
    void handleClickEvent(const touchgfx::ClickEvent& event) override;
    void handleTickEvent() override
    {
        checkKey();
        model.tick();
        FrontendApplicationBase::handleTickEvent();
    }
private:
    Callback<FrontendApplication> aiCallback;
    void enterAI();
};

#endif // FRONTENDAPPLICATION_HPP
