#ifndef _TERMINAL_H_
#define _TERMINAL_H_

#include <cstdint>
#include <condition_variable>
#include <mutex>
#include <array>
#include <vector>
#include <string>
#include <variant>

// Modules:
#include "ecma.h"
#include "dec.h"
#include "xterm.h"
// -----

#include "../converter.h"
#include "../utils/types.h"
#include "utils.h"

namespace GGUI {
    namespace thread {
        void renderer();
    }

    // This is what styling compiles during element::render().
    struct alignas(64) activeStyle {
        rectangle area              = {};    // absolute position
        RGB activeTextColor         = {};
        RGB activeBackgroundColor   = {};
        unsigned char opacity       = UINT8_MAX;
        linearMask<terminal::textAttributeTypes, uint64_t> activeTextAttributes = terminal::textAttributeTypes::DEFAULT;
        element* origin             = nullptr;

        constexpr activeStyle computeColor(const activeStyle* other) const {
            activeStyle result = *other;
            result.activeTextColor.add(activeTextColor, opacity);
            result.activeBackgroundColor.add(activeBackgroundColor, opacity);
            result.activeTextAttributes = activeTextAttributes;
            result.opacity = combineOpacity(opacity, other->opacity);
            return result;
        }

    protected:
        // from: Porter-Duff
        constexpr unsigned char combineOpacity(unsigned char top, unsigned char bottom) const {
            if (top == 0) return bottom;
            if (top == UINT8_MAX) return UINT8_MAX;

            const unsigned int inv = UINT8_MAX - top;
            return (unsigned char)(top + ((unsigned int)bottom * inv + (UINT8_MAX / 2)) / UINT8_MAX);
        }
    };

    class element;

    // ggui::terminal's job is to be the bridge between the serial/device and platform specificity and the standard ecma/dec/xterm protocol
    namespace terminal {
        extern void init(converter::input::base* inputPoller);                 // non-Platform Specific
        
        extern void deinit();               // non-platform Specific

        extern void setGlyphWidth(cell&);

        // Call this before spawning new threads
        extern void requestPlatformRequiredSignalHandlingSetupBeforeThreadSpawn();

        // Links into different components and their properties to update and keep track of them while rendering
        class alignas(64) outputCapture {
        protected:
            IVector2& cursor;
            IVector2& dimensions;
            std::vector<terminal::cell>** buffer;                // This is what the terminal::render(main) gives us, this is different from the output, because of unicode strings, which would break the activePresentationPointer, since some unicodes can be longer than one index.
            std::string* liquefiedBuffer = nullptr;             // This is what send back into the output device to be rendered into the screen.       
            std::vector<ecma::activeSGRStyle>& activeGraphicAttributes;     // this is the liquefied graphic area metadata which is ecma-48 compatible.
            element* dom = nullptr;       // the primary element tree to be rendered.
        public:
            outputCapture(
                IVector2& presentationPosition,
                IVector2& presentationDimension,
                std::vector<terminal::cell>** activeBuffer,
                std::vector<ecma::activeSGRStyle>& RGA
            ) : cursor(presentationPosition), dimensions(presentationDimension), buffer(activeBuffer), activeGraphicAttributes(RGA) {}

            // === Render pipeline  ===
            
            // Calls getRoot()->render()
            void update();

            // Setups what element to read from
            void link(element* DOM);

            // Compute SGR areas from linked element
            void computeSGRAreas();

            // Combines computed traced SGR areas into buffer with text from linked element::render()
            void preparePresentationBuffer();

            // Sends the combined presentation buffer into cross-platform outputing device
            void renderBuffer();

            // === Helpers ===
            IVector2 getDimensions() const;
            IVector2 getCursor() const;
            
            // Returns position as buffer index
            size_t getIndexOf(IVector2) const;
        protected:
            // Ray-tracing inspired SGR baker
            std::pair<bool, activeStyle> trace(IVector2 point, const element* currentElement);
        public:
            // ===                  ===
            
            friend void thread::renderer();
            friend void updateScreenDimensions();
        };

        struct alignas(128) query {
            // Some compile time constants; 510, is enough. If need raise this.
            static constexpr unsigned int capacity = UINT8_MAX * 2;

            std::array<char, capacity> inputBuffer = {};     // This is what we receive
            unsigned int inputSize = 0;

            // Outside reads from here
            std::vector<ecma::sequence::base*> parsedInputBuffer;

            // mutex for waiting input
            std::mutex mutex;
            std::condition_variable condition;
            enum class status : uint8_t {
                NONE,
                CONNECTED,      // Check if above this state for approved polling/writing to I/O
                SENDING,
                RECEIVING
            } state = status::NONE;

            query() = default;

            // Use this to check connection status
            bool isConnected();

            // Used internally on initialization to confirm cross-platform acknowledgement of connection success
            bool acknowledgeConnection();
            
            // Cross-platform input poller
            void pollInput();
            
            // Simple helper called from base::parseInput
            void informParsedInput();
            
            // Activates when the polled is received and parsed
            bool waitForInput();
            
            // Transforms given sequence into a string, calls its operate_* and adds to output Queue
            void send(const ecma::sequence::base& parsed);

        private:
            // Cross-platform output writer
            void addToQueue(std::string_view input);
        };

        namespace interrupt {
            enum class types : uint8_t {
                    __min       = 0,

                    CTRL_C      = __min,
                    CTRL_Z,
                    // idk if we need ctrl+backspace
                    CTRL_S      = 3,
                    CTRL_Q,
                    CTRL_D,
                    CTRL_U,
                    CTRL_W,
                    CTRL_R,
                    CTRL_V,
                    BACKSPACE,

                    __max,
                };
            using dynamicLinearMask = inplaceVector<std::pair<types, bool>, (size_t)types::__max - (size_t)types::__min>;

            void flush(dynamicLinearMask);
        }

        class base {
        public:
            ecma::components ecmaComponents;
            dec::components decComponents;
            xterm::components xtermComponents;

            converter::input::base* keyRegistry = nullptr;    // This is where we will be outputting polled data into.

            std::array<RGB, UINT8_MAX> colorIndexMap = {};  // Used for custom color indicies for SGR.

            outputCapture screen = outputCapture(
                ecmaComponents.activePresentationPosition, 
                ecmaComponents.activeScreenDimensions,
                &ecmaComponents.activePresentationBuffer, 
                ecmaComponents.registeredGraphicAttributes
            );

            query transmission;

            base(converter::input::base* reg) : keyRegistry(reg) {}

            ~base() { reset(); }

            // Used in converter::input thread to read incoming buffer and parses them. Parsed sequences are stored inside base::transmission.
            void parseInput();

            // Checks for terminal extensions and enables them if available.
            void enableExtensions();
            
            // Use this to check wether the extensions and subsequent modules are loaded or not
            void waitForExtensionIdentificationToBeCompleted();

            void requestModes(std::initializer_list<std::pair<std::variant<
                ecma::mode::types, 
                dec::VT100::modeTypes,
                dec::VT220::modeTypes,
                dec::VT420::modeTypes,
                xterm::mode::types,
                interrupt::types>, bool>>
            );

            void reset();

        protected:
            bool extensionIdentificationComplete = false;
            std::mutex mutex;
            std::condition_variable condition;
            void notifyExtensionIdentification();
        
            void resetModes();
        };

        struct alignas(128) renderable {
            // Updated by element: Only fetch one container UP, and own position +, then content repeat in Render pipeline.
            IVector3 absolutePositionCache;
            linearMask<terminal::textAttributeTypes, uint64_t> textAttributes = terminal::textAttributeTypes::DEFAULT;
    
            std::vector<terminal::cell> cellBuffer;
            std::vector<activeStyle> graphicalIdentityPool;
            std::vector<const activeStyle*> graphicalReflectionPool;
            
            // Returns list of minimum points of the deltas.
            std::vector<IVector2> getDeltaPoints();

            void compileActiveGraphics();
            
            void updateAbsolutePositionCache();
        };

        // Read from this to get current device states of the terminal peripherals.
        extern base* currentStates;
    }
}


#endif