#include "elements/listView.h"
#include "elements/textField.h"
#include "core/core.h"

using namespace GGUI;

int main() {
    // As long as this object exists GGUI will be accessible
    gguiHandle app;
    app.accessBackend()->requestModes({
        {terminal::dec::VT220::modeTypes::TEXT_CURSOR_ENABLE, false},
        {terminal::xterm::mode::types::useAllMotionMouseTracking, true},
        {terminal::xterm::mode::types::enableSGRMouseMode, true},
        {terminal::xterm::mode::types::saveCursorAndUseAlternateScreenBuffer, true},
        {terminal::interrupt::types::CTRL_C, true}
    });
    
    pauseGGUI([&app](){
        app.addContent(
            (new listView{
                // You want press this one, since it does not have an on_click handle
                (new textField("You Can't press me"))->setTextAlignment(
                    textField::alignments::CENTER
                )->setPosition({0, 0.5f}),
                
                // This one you can press because of the on_click event present
                (new textField("You Can press me"))->setTextAlignment(
                    textField::alignments::CENTER
                )->setPosition({1.0f, 0.5f})->onClick(
                    [](converter::output::event::base*) -> action::responses {
                        return action::responses::DONE;
                    }
                ),
              
            })->setDynamic(false)->setDimensions({1.0f, 1.0f})->setBackgroundColor(COLOR::AQUA)
        );
    });

    // Your program...
    GGUI::waitForTermination();
    // sleep(5);
}