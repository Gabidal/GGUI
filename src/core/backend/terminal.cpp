#include "terminal.h"
#include "../core.h"
#include "../../elements/element.h"
#include "../../elements/listView.h"

#include "../utils/logger.h"
#include "../utils/utils.h"

#include <vector>
#include <string_view>
#include <cstdint>

/**
 * Cross platform functions and containers are held here:
*/

namespace GGUI::terminal {
    base* currentStates = nullptr;

    extern void platformInit();         // Platform Specific

    extern void queryInput();          // Platform Specific

    extern void queryOutput(std::vector<std::string_view>&& queue);     // Platform Specific

    extern void queryResponse();        // Platform Specific
    
    extern void parseInput();           // Terminal Specific

    extern void updateScreenDimensions(); // Platform Specific

    extern bool isConnected();          // Platform Specific

    void outputCapture::link(element* DOM) {
        dom = DOM;
    }

    // Used as an helper tool to easily transform between the two identities.
    constexpr ecma::activeSGRStyle rasterize(activeStyle point) {
        ecma::activeSGRStyle result;

        if (point.opacity != UINT8_MAX) {
            // we need to ask the terminal for the active default colors
            TODO("Needs XTERM module, for active default terminal colors.")
        }

        // Since the activeTextAttributes are aliased from ecma::textAttributes this is ok.
        result.textAttributes = point.activeTextAttributes;
        result.textColor = point.activeTextColor;
        result.backgroundColor = point.activeBackgroundColor;

        return result;
    }

    // first we go recursively inside the container and the content that contains this point.
    std::pair<bool, activeStyle> outputCapture::trace(IVector2 point, const element* currentElement) {
        // since overflow content inside a container only is allowed is the container is dynamic in size, otherwise overflow content is always hidden, so the lowest identity pool is always the largest. 
        if (currentElement->graphicalIdentityPool.empty() || !currentElement->graphicalIdentityPool.back().area.hits(point)) { return {false, {} }; }

        std::pair<bool, activeStyle> handle = {false, {} };
        
        // now check if this element is a container and if it contains a closer matching element inside it.
        if (dynamic_cast<const listView*>(currentElement)) {
            for (const auto* content : static_cast<const listView*>(currentElement)->getVisibleOrderedContent()) {
                auto [visibleArea, remainder] = core::getFittingArea(currentElement, content);
                
                // Since getFittingArea uses relative positions, we need to make it absolute.
                visibleArea.position += currentElement->getAbsolutePosition();
                if (!visibleArea.hits(point)) continue;
                handle = trace(point, content);   // this should return the closest hit.

                if (handle.first) break;    // since z-priority the first match should be the best one.
            }
        }

        // If none of the contents hit, then this current Container is the closest hit
        if (!handle.first) {      
            for (const auto& localGraphicalPool : currentElement->graphicalIdentityPool) {
                if (localGraphicalPool.area.hits(point)) {
                    handle.second = localGraphicalPool;    // this is the closest hit.
                    handle.first = true;
                    handle.second.activeTextAttributes.add(textAttributeTypes::FOREGROUND_COLOR);
                    handle.second.activeTextAttributes.add(textAttributeTypes::BACKGROUND_COLOR);
                    break;
                }
            }

            // regardless of opacity there is no more data here, we need to go back to current containers container container.
            return handle;
        }

        // only process further if opacity is not 100%
        if (handle.second.opacity == UINT8_MAX) return handle;

        // here we now have to process the opacity.
        // Since we are currently in the >>second<< closest hit element
        // Two probable instances: 
        //   first: the incoming handle still hovers over some other current container content reflection pool
        //   second: the incoming handle needs to be calculated via this current containers own identity pool
        // Since the second is an extension of the first instance, we can do both of them at the same time.
        
        size_t start = 0;

        // First find the index of the handle
        for (; start < currentElement->graphicalReflectionPool.size(); start++) {
            const activeStyle* current = currentElement->graphicalReflectionPool[start];
            if (current->origin == handle.second.origin && current->area.hits(point)) break;    // we found the handle, now we can start processing from this index onwards.
        }
        
        // skip styles from the same origin and find the layer below
        for (; 
            start < currentElement->graphicalReflectionPool.size() && 
            currentElement->graphicalReflectionPool[start]->origin == handle.second.origin
            ; start++
        );

        // now that we have the start index, we can start iterating from that point onwards and every reflected style that hits should contribute to the color via the opacity compute.
        for (; start < currentElement->graphicalReflectionPool.size(); start++) {
            const auto* reflectedStyle = currentElement->graphicalReflectionPool[start];

            if (reflectedStyle->area.hits(point)) {
                handle.second = handle.second.computeColor(reflectedStyle);

                if (handle.second.opacity == UINT8_MAX) break;    // if we reach 100% opacity, we can stop processing further.
            }
        }

        // It is ok if handles opacity is not 100% here, we just let the recursion handle the rest.
        // Note that if an x<100% opacity handle gets into the final SGR style, then it will be mixed by the terminals active default colors.
        return handle;
    }

    size_t outputCapture::getIndexOf(IVector2 val) const {
        return (val.y() * dom->getWidth()) + val.x();
    }

    void outputCapture::computeSGRAreas() {
        // Clear residue from previous render
        activeGraphicAttributes.clear();    TODO("Change this to a dif to only render changed areas.")

        // ask for points where the styling changes
        for (const auto& pos : dom->getDeltaPoints()) {
            // trace from top to bottom style
            auto currentCellStyle = trace(pos, dom).second;

            // transform GGUI style into SGR style
            auto rasterizedCellStyle = rasterize(currentCellStyle);

            // Only save changes, to minimize SGR sequences
            if (!activeGraphicAttributes.empty() && rasterizedCellStyle == activeGraphicAttributes.back()) continue;
            
            rasterizedCellStyle.start = pos; // SGR needs to know where this style begins
            activeGraphicAttributes.push_back(rasterizedCellStyle);
        }
    }

    void outputCapture::preparePresentationBuffer() {
        static std::string result; // internal cache between renders

        size_t liquefiedSize = 0;

        TODO("Remove this when moving from compactString into std::u32string")
        for (const auto& currentCell : **buffer) {
            liquefiedSize += currentCell.getLength();
        }

        static std::vector<std::string> preBakedSGRSequences;
        
        // update the baked SGR container.
        preBakedSGRSequences.resize(activeGraphicAttributes.size(), {});

        // Since we know how many SGR style attributes were gonna get
        for (size_t i = 0; i < activeGraphicAttributes.size(); i++) {
            preBakedSGRSequences[i] = ecma::sequence::toString(
                ecma::sequences::presentationControlFunctions::SELECT_GRAPHIC_RENDITION.compile(activeGraphicAttributes[i].compile())
            );

            liquefiedSize += preBakedSGRSequences[i].size();
        }

        result.resize(liquefiedSize, '\0');

        // real heading of the current output buffer index
        unsigned int outputIndex = 0;

        size_t currentSGRIndex = 0;             // pre baked SGR code accessor.
        size_t nextSGRStartPositionAsIndex;     // this tells if the current cell index should take an SGR or not.

        if (!activeGraphicAttributes.empty()) {     // Set the initial SGR index.
            nextSGRStartPositionAsIndex = getIndexOf(activeGraphicAttributes[currentSGRIndex].start);
        } else {
            nextSGRStartPositionAsIndex = UINT32_MAX;   // never trigger SGR
        }

        IVector2 start = {0, 0};
        IVector2 end = IVector2{dom->getWidth(), dom->getHeight()};

        TODO("Since we know where SGR's are and delta of text, we could just jump between and write the small delta areas only!")
        for (int y = start.y(); y < end.y(); y++) {
            for (int x = start.x(); x < end.x(); x++) {
                // Add styling
                if (getIndexOf({x, y}) == nextSGRStartPositionAsIndex) {
                    // Insert the SGR sequence into the output buffer
                    const auto& sgrSequence = preBakedSGRSequences[currentSGRIndex];

                    std::memcpy(result.data() + outputIndex, sgrSequence.data(), sgrSequence.size());
                    outputIndex += sgrSequence.size();

                    currentSGRIndex++;

                    if (currentSGRIndex < activeGraphicAttributes.size()) {
                        nextSGRStartPositionAsIndex = getIndexOf(activeGraphicAttributes[currentSGRIndex].start);
                    } else {
                        nextSGRStartPositionAsIndex = UINT32_MAX; // No more SGR sequences to insert
                    }
                }

                // Add text
                terminal::cell data = (**buffer)[(y * dom->getWidth()) + x];

                std::memcpy(result.data() + outputIndex, data.getGlyphs().data(), data.getLength());
                outputIndex += data.getLength();
            }
        }

        liquefiedBuffer = &result;
    }

    void outputCapture::renderBuffer() {
        // Write cursor-home, then the frame buffer. Avoid stdio printf/fflush.
        static const std::string cursorReset = ecma::sequence::toString(ecma::sequences::cursorControlFunctions::CURSOR_POSITION.compile({0, 0}));

        queryOutput({
            cursorReset,
            *currentStates->screen.liquefiedBuffer
        });
    }

    IVector2 outputCapture::getDimensions() const {
        return dimensions;
    }

    IVector2 outputCapture::getCursor() const {
        return cursor;
    }

    void outputCapture::update() {
        *buffer = &dom->render();
    }

    bool query::isConnected() {
        std::unique_lock lock(mutex);
        return state >= status::CONNECTED;
    }

    bool query::acknowledgeConnection() {
        if (terminal::isConnected()) {      // asks the linux/win .cpp if the handles are connected properly
            std::unique_lock lock(mutex);
            state = status::CONNECTED;
            condition.notify_all();

            return true;
        }

        return false;
    }

    void query::addToQueue(std::string_view input) {
        {
            std::unique_lock lock(mutex);
            state = status::SENDING;
            condition.notify_all();
        }

        queryOutput({input});
    }

    void query::informParsedInput() {
        // Only notify
        if (inputSize > 0) {
            std::unique_lock lock(mutex);
            state = status::RECEIVING;
            condition.notify_all();
        }
    }

    void query::pollInput() {
        queryInput();
    }

    void query::send(const ecma::sequence::base& parsed) {
        std::string output;
        parsed.toString(output);
        addToQueue(output);
    }

    bool query::waitForInput() {
        std::unique_lock lock(mutex);
        // Only wait for some time and not stall
        condition.wait(lock, [&](){ return state == status::RECEIVING; });

        // check if timeout or successful
        return state == status::RECEIVING;
    }

    void base::enableExtensions() {
        std::vector<ecma::sequence::base*> unwantedSequences;

        // Transmit the sequence
        transmission.send(ecma::sequences::miscellaneousControlFunctions::DEVICE_ATTRIBUTES.compile({}));

        // Call additional identification requests needed by 3'rd party modules
        xtermComponents.requestCustomIdentification();

        // Wait for parsed answer
        transmission.waitForInput();

        auto sequences = transmission.parsedInputBuffer;

        for (auto* sequence : sequences) {
            if (decComponents.verifyExtensions(sequence)) continue;          // skip going through with others.
            if (xtermComponents.verifyExtensions(sequence)) continue;        // skip going through with others.
            // if (kittyComponents.verifyExtensions(sequence)) continue;     // skip going through with others.
        }

        notifyExtensionIdentification();
    }

    void base::notifyExtensionIdentification() {
        std::unique_lock lock(mutex);
        extensionIdentificationComplete = true;
        condition.notify_all();
    }

    void base::waitForExtensionIdentificationToBeCompleted() {
        std::unique_lock lock(mutex);
        // Only wait for some time and not stall
        condition.wait(lock, [&](){ return extensionIdentificationComplete; });

        return;
    }

    TODO("Replace this with a abstraction layer to hide ugly backend specifics")
    void base::requestModes(std::initializer_list<std::pair<std::variant<
        ecma::mode::types, 
        dec::VT100::modeTypes,
        dec::VT220::modeTypes,
        dec::VT420::modeTypes,
        xterm::mode::types,
        interrupt::types>, bool>> allModes) 
    {
        ecma::mode::base<>::dynamicLinearMask ecmaModes;
        ecma::mode::base<dec::VT100::modeTypes>::dynamicLinearMask VT100Modes;
        ecma::mode::base<dec::VT220::modeTypes>::dynamicLinearMask VT220Modes;
        ecma::mode::base<dec::VT420::modeTypes>::dynamicLinearMask VT420Modes;
        xterm::mode::base::dynamicLinearMask xtermModes;
        interrupt::dynamicLinearMask interrupts;

        for (auto someMode : allModes) {
            if (std::holds_alternative<ecma::mode::types>(someMode.first)) {
                ecmaModes.push_back({std::get<ecma::mode::types>(someMode.first), someMode.second});
            } else if (std::holds_alternative<dec::VT100::modeTypes>(someMode.first)) {
                VT100Modes.push_back({std::get<dec::VT100::modeTypes>(someMode.first), someMode.second});
            } else if (std::holds_alternative<dec::VT220::modeTypes>(someMode.first)) {
                VT220Modes.push_back({std::get<dec::VT220::modeTypes>(someMode.first), someMode.second});
            } else if (std::holds_alternative<dec::VT420::modeTypes>(someMode.first)) {
                VT420Modes.push_back({std::get<dec::VT420::modeTypes>(someMode.first), someMode.second});
            } else if (std::holds_alternative<xterm::mode::types>(someMode.first)) {
                xtermModes.push_back({std::get<xterm::mode::types>(someMode.first), someMode.second});
            } else if (std::holds_alternative<interrupt::types>(someMode.first)) {
                interrupts.push_back({std::get<interrupt::types>(someMode.first), someMode.second});
            }
        }

        waitForExtensionIdentificationToBeCompleted();

        if (ecmaModes.empty()  || (!ecmaModes.empty() && ecmaComponents.enabled)) logger::log("Requesting ecma modes failed.");
        if (VT100Modes.empty() || (!VT100Modes.empty() && decComponents.VT100Components.enabled)) logger::log("Requesting VT100 modes failed.");
        if (VT220Modes.empty() || (!VT220Modes.empty() && decComponents.VT220Components.enabled)) logger::log("Requesting VT220 modes failed.");
        if (VT420Modes.empty() || (!VT420Modes.empty() && decComponents.VT420Components.enabled)) logger::log("Requesting VT420 modes failed.");
        if (xtermModes.empty() || (!xtermModes.empty() && xtermComponents.enabled)) logger::log("Requesting xterm modes failed.");

        ecmaComponents.requestModes(ecmaModes);
        decComponents.VT100Components.requestModes(VT100Modes);
        decComponents.VT220Components.requestModes(VT220Modes);
        decComponents.VT420Components.requestModes(VT420Modes);
        xtermComponents.requestModes(xtermModes);
        interrupt::flush(interrupts);
    }

    void base::reset() {
        resetModes();
    }

    void base::resetModes() {
        ecmaComponents.resetModes();
        decComponents.VT100Components.resetModes();
        decComponents.VT220Components.resetModes();
        decComponents.VT420Components.resetModes();
        xtermComponents.resetModes();
    }

    void init(converter::input::base* inputPoller) {
        currentStates = new base(inputPoller);

        // connect to I/O
        platformInit();

        // Check whether the platform specific connection was established correctly.
        currentStates->transmission.acknowledgeConnection();

        // Start probing connection features
        currentStates->enableExtensions();

        // Fetch the initial window size, the linux/win- cpp will automatically update it.
        updateScreenDimensions();
    }

    extern void platformDeinit();
    
    void deinit() {
        logger::log("Reverting to normal console mode...");

        // Calls based on feature flags correct public and/or private SGR or other extension CSI's.

        // Now cal platform specific de-initializers
        platformDeinit();
    }

    void base::parseInput() {
        // Parses input based on modular features, each brought by their own respective flag.

        // If special loaders needed to be present they better have been initialized properly at initialization phase when the handshake/probing happens.
        transmission.parsedInputBuffer = ecma::sequence::parse(std::string_view(transmission.inputBuffer.data(), transmission.inputSize));   // move the parsed sequences into the public buffer for outside access.
    
        // Inform waiters that the polled data has been received
        terminal::currentStates->transmission.informParsedInput();
    }

    std::vector<IVector2> renderable::getDeltaPoints() {
        std::vector<IVector2> result;
        // Rough heuristic to prevent constant reallocations
        result.reserve(graphicalReflectionPool.size() * 50);    // multiply by the probable vertical length

        for (const auto* reflection : graphicalReflectionPool) {
            // no need to skip hidden since the reflection pool already filters them out.

            const std::vector<IVector2>& tmp = reflection->area.getVerticalFaces();

            // blind add
            result.insert(result.end(), tmp.begin(), tmp.end());
        }

        // sort the points
        std::sort(result.begin(), result.end(), [](const IVector2& a, const IVector2& b) {
            return std::tie(a.y(), a.x()) < std::tie(b.y(), b.x());
        });

        // remove duplicates
        result.erase(
            std::unique(result.begin(), result.end()),
            result.end()
        );

        // account only hits that are inside the dom area
        result.erase(
            std::remove_if(result.begin(), result.end(), [this](const IVector2& point) {
                return graphicalIdentityPool.back().area.hits(point) == false;
            }),
            result.end()
        );

        return result;
    }

    void renderable::compileActiveGraphics() {
        graphicalIdentityPool.reserve(2);

        // We need to promote to an element to get some information
        element* owner = static_cast<element*>(this);

        RGB textColor = owner->getTextColor();
        RGB backgroundColor = owner->getBackgroundColor();

        int borderOffset = owner->hasBorder();

        // Add the inner area
        graphicalIdentityPool.emplace_back(
            rectangle{
                absolutePositionCache + IVector3{borderOffset, borderOffset, 0},
                {owner->getWidth() - borderOffset*2, owner->getHeight() - borderOffset*2}
            },
            textColor, backgroundColor,
            owner->getOpacity() * UINT8_MAX,
            textAttributes,
            owner
        );

        // Add the border area; To keep z-priority, so largest view is last
        if (owner->hasBorder()) {     TODO("This seems very inefficient!")
            RGB borderColor = owner->getBorderGlyphColor();
            RGB borderBackgroundColor = owner->getBorderBackgroundColor();

            TODO("Add here the border width into the offset calculation")

            graphicalIdentityPool.emplace_back(
                rectangle{
                    absolutePositionCache,
                    {owner->getWidth(), owner->getHeight()}
                },
                borderColor, borderBackgroundColor,
                owner->getOpacity() * UINT8_MAX,
                textAttributes,
                owner
            );
        }

        std::transform(
            graphicalIdentityPool.begin(), graphicalIdentityPool.end(),
            std::back_inserter(graphicalReflectionPool),
            [](activeStyle& as) { return &as; }
        );
    }
    
    void renderable::updateAbsolutePositionCache() {
        const auto previousPosition = absolutePositionCache;
        absolutePositionCache = {0, 0, 0};
        
        // We need to promote to an element to get some information
        element* current = static_cast<element*>(this);

        if (current->container) {
            // Get the position of the container
            absolutePositionCache = current->container->getAbsolutePosition();

            absolutePositionCache.z() += 1;   // mainly used for the compute of rectangle priority
        }

        // Add the position of the element to the position of its container
        // If borders collude their affects should have been computed either at adding or computeDynamics functions!!!
        absolutePositionCache += current->getPosition();

        if (previousPosition != absolutePositionCache) current->flags |= stain::types::GRAPHICS;

        // Moving a container also moves the style rectangles of its descendants.
        if (auto* list = dynamic_cast<listView*>(current)) {
            current->flags |= stain::types::DEEP;   // Force the render() to go through content
            for (auto* child : list->getContent()) child->flags |= stain::types::MOVE;
        }
    }
}