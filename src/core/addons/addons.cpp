#include "addons.h"
#include "../../elements/element.h"
#include "../../elements/listView.h"
#include "../../elements/textField.h"

#include "../core.h"
#include "../utils/utils.h"

#include <vector>

namespace GGUI{
    std::vector<element*> addons;

    namespace INTERNAL{
        extern element* main;
    }

    /**
     * @brief Initializes all addons and adds them to the main internal structure.
     *
     * This function first calls the initializer for the inspect tool addon.
     * After all addons are loaded, it iterates through the list of addons
     * and adds each one to the main internal structure.
     */
    void initAddons() {
        // Call addon initializers.
        initInspectTool();

        // Finally after all addons are loaded
        for (auto* a : addons){
            getRoot()->add(a);
        }
    }

    void deinitAddons() {
        for (auto* a : addons){
            delete a;
        }
        addons.clear();
    }

    /**
     * @brief Generates a string containing various internal statistics.
     * 
     * This function collects and formats several internal statistics into a single
     * string. The statistics include:
     * - Encoded buffer size
     * - Raw buffer size
     * - Number of elements
     * - Render delay in milliseconds
     * - Event delay in milliseconds
     * - Input delay in milliseconds
     * - Resolution (width x height)
     * - Task scheduler update speed in milliseconds
     * 
     * @return A formatted string containing the collected statistics.
     */
    std::string getStatsText(){


        return "";  TODO("Re-write this section")
    }
    
    /**
     * @brief Updates the stats panel with the number of elements, render time, and event time.
     * @param Event The event that triggered the update.
     * @return True if the update was successful, false otherwise.
     * @details This function should be called by the main event loop to update the stats panel.
     */
    bool updateStats([[maybe_unused]] converter::output::event::base* Event){
        // Check if the inspect tool is displayed
        element* Inspect_Tool = getRoot()->getElement("Inspect");

        if (!Inspect_Tool || !Inspect_Tool->getDisplay())
            return false;

        // find the stats element
        textField* Stats = (textField*)getRoot()->getElement("STATS");

        if (!Stats) // This normally should not happen, but can happen if main thread is lagging behind.
            return false;

        std::string new_stats = getStatsText();

        // Update the stats
        if (new_stats != Stats->getText()){
            Stats->setText(new_stats);
        }

        return true;
    }

    /**
     * @brief Initializes the inspect tool.
     * @details This function initializes the inspect tool which is a debug tool that displays the number of elements, render time, and event time.
     * @see GGUI::updateStats
     */
    void initInspectTool(){
        // const char* ERROR_logger = "_ERROR_logger_";

        // addons.push_back(new GGUI::listView(
        //     width(0.5f) | height(1.0f) | 
        //     textColor(1.0f) | backgroundColor(GGUI::COLOR::BLACK) |
        //     // Set the flow direction to column so the elements stack vertically
        //     flowPriority(DIRECTION::COLUMN) | 
        //     // Set the position of the list view to the right side of the main window
        //     position(
        //         STYLES::top + STYLES::right + STYLES::prioritize
        //     ) | 
        //     // Set the opacity of the list view to 0.8
        //     opacity(0.8f) |
        //     // Set the name of the list view to "Inspect"
        //     name("Inspect") |

        //     // enable_border(true) |     // <- will crash since the content nodes do not have borders enabled.

        //     // Add the error logger kidnapper:
        //     node(new element(
        //         width(1.0f) | height(0.5f) |
        //         enableBorder(true) | 
        //         title("LOG: ") | 
        //         // Set the name of the window to "LOG"
        //         name(ERROR_logger) | 
        //         // Allow the window to overflow, so that the text can be seen even if it is longer than the window
        //         allowOverflow(true)
        //     )) | 
                        
        //     // Add a count for how many UTF are being streamed.
        //     node(new textField(
        //         anchor(ANCHOR::LEFT) | 
        //         width(1.0f) |
        //         height(9) |
        //         // Set the name of the text field to "STATS"
        //         name("STATS")
        //         // text(getStatsText().c_str())
        //     )) | 

        //     // Hide the inspect tool by default
        //     display(false) | 

        //     onInit([](element* self){
        //         // Register an event handler to toggle the inspect tool on and off
        //         GGUI::getRoot()->on(
        //             {
        //                 converter::input::key::types::SHIFT, 
        //                 converter::input::key::types::CTRL, 
        //                 (converter::input::key::types)'i'
        //             }, 
        //             [self](converter::output::event::base*){
        //                 // Toggle the inspect tool, so if it is hidden, show it and if it is shown, hide it
        //                 self->display(!self->getDisplay());

        //                 // Return true to indicate that the event was handled
        //                 return true;
        //             }, 
        //         true);

        //         // Remember the inspect tool, so it will be updated every second
        //         core::remember([](std::vector<converter::output::event::memory>& rememberable){
        //             rememberable.push_back(
        //                 converter::output::event::memory(
        //                     std::chrono::seconds(1),
        //                     updateStats,
        //                     converter::output::event::memory::types::RETRIGGER,
        //                     "Update Stats"
        //                 )
        //             );
        //         });
        //     })
        // ));
    }

}