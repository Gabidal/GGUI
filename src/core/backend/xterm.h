#ifndef _XTERM_H_
#define _XTERM_H_

#include "dec.h"
#include "../utils/utils.h"
#include "../utils/types.h"

namespace GGUI::terminal::xterm {
    extern ecma::configuration::cellPatch csiPatch;
    extern ecma::configuration::page NullPage;

    namespace table {
        constexpr auto toInt = ecma::table::toInt;

        enum class finalWithoutIntermediate : uint8_t {
            __min = toInt(4, 0),  // For internal automation
    
            // Column 4                         // Column 6                         // Column 7
                                                                                    XTVERSION   = toInt(7, 1),
            // ...                              ...                                 ...
            MOUSE_PRESS     = toInt(4, 13),     MOUSE_RELEASE   = toInt(6, 13),
        };

        
        enum class finalWithIntermediate : uint8_t {
            __min = toInt(4, 0),  // For internal automation
    
            // Column 4                         // Column 6                         // Column 7
                                                                                    DECRQM      = toInt(7, 0),
            //                                                                      ...
                                                                                    DECRPM      = toInt(7, 9),
        };
    }

    namespace mode {

        enum class types : uint16_t {   TODO("Slice this into three smaller enums and a jumper")
            __min = GGUI::table::alias(dec::VT100::modeTypes::__min),
            DEFAULT = __min,

            sendMouseXY = 9,                        //  Send Mouse X & Y on button press.  See the section Mouse Tracking.  This is the X10 xterm mouse protocol.
            showToolbar        = 10,                //  Show toolbar (rxvt).
            startBlinkingCursor = 12,               //  Start blinking cursor (AT&T 610).
            startBlinkingCursorReadOnly = 13,       //  Start blinking cursor (read-only, set only via resource or menu).
            enableXOR   = 14,                       //  Enable XOR of blinking cursor control sequence and menu (read-only, set via resource).

            showScrollbar   = 30,                   //  Show scrollbar (rxvt).
            enableFontShift = 35,                   //  Enable font-shifting functions (rxvt).

            allow_80_and_132_modes  = 40,           //  Allow 80 ⇒  132 mode, xterm.
            moreFix = 41,                           //  more(1) fix (see curses resource).
            
            turnMarginBell = 44,                    //  Turn on margin bell, xterm.
            XTREVWRAP = 45,                         //  Reverse-wraparound mode (XTREVWRAP), xterm.
            XTLOGGING = 46,                         //  Start logging (XTLOGGING), xterm.  This is normally disabled by a compile-time option.
            useAlternateScreenBuffer = 47,          //  Use Alternate Screen Buffer, xterm.  This may be disabled by the titeInhibit resource.

            sendMouseXYOnPressAndRelease = 1000,            //  Send Mouse X & Y on button press and release.  See the section Mouse Tracking.  This is the X11 xterm mouse protocol.
            useHighliteMouseTracking = 1001,                //  Use Highlite Mouse Tracking, xterm.
            useCellMotionMouseTracking = 1002,              //  Use Cell Motion Mouse Tracking, xterm.  See the section Button-event tracking.
            useAllMotionMouseTracking = 1003,               //  Use All Motion Mouse Tracking, xterm.  See the section Any-event tracking.
            sendFocusEvents = 1004,                         //  Send FocusIn/FocusOut events, xterm.
            enableUTF8MouseMode = 1005,                     //  Enable UTF-8 Mouse Mode, xterm.
            enableSGRMouseMode = 1006,                      //  Enable SGR Mouse Mode, xterm.
            enableAlternateScrollMode = 1007,               //  Enable Alternate Scroll Mode, xterm.  This corresponds to the alternateScroll resource.
            scrollToBottomOnTTYOutput = 1010,               //  Scroll to bottom on tty output (rxvt). This sets the scrollTtyOutput resource to "true".
            scrollToBottomOnKeyPress = 1011,                //  Scroll to bottom on key press (rxvt).  This sets the scrollKey resource to "true".
            enableFastScroll = 1014,                        //  Enable fastScroll resource, xterm.
            enableUrxvtMouseMode = 1015,                    //  Enable urxvt Mouse Mode.
            enableSGRMousePixelMode = 1016,                 //  Enable SGR Mouse PixelMode, xterm.
            utf8ReadOnly = 1020,                            //  utf8 resource (read-only), xterm.
            cjkWidthReadOnly = 1021,                        //  cjkWidth resource (read-only), xterm.
            emojiWidthReadOnly = 1022,                      //  emojiWidth resource (read-only), xterm.
            privateWidthReadOnly = 1023,                    //  privateWidth resource (read-only), xterm.
            interpretMetaKey = 1034,                        //  Interpret "meta" key, xterm.  This sets the eighth bit of keyboard input (and enables the eightBitInput resource).
            enableSpecialAltAndNumLockModifiers = 1035,     //  Enable special modifiers for Alt and NumLock keys, xterm.  This enables the numLock resource.
            metaSendsEscape = 1036,                         //  Send ESC   when Meta modifies a key, xterm. This enables the metaSendsEscape resource.
            deleteKeySendsDEL = 1037,                       //  Send DEL from the editing-keypad Delete key, xterm.
            altSendsEscape = 1039,                          //  Send ESC  when Alt modifies a key, xterm. This enables the altSendsEscape resource, xterm.
            keepSelection = 1040,                           //  Keep selection even if not highlighted, xterm.  This enables the keepSelection resource.
            selectToClipboard = 1041,                       //  Use the CLIPBOARD selection, xterm.  This enables the selectToClipboard resource.
            bellIsUrgent = 1042,                            //  Enable Urgency window manager hint when Control-G is received, xterm.  This enables the bellIsUrgent resource.
            popOnBell = 1043,                               //  Enable raising of the window when Control-G is received, xterm.  This enables the popOnBell resource.
            keepClipboard = 1044,                           //  Reuse the most recent data copied to CLIPBOARD, xterm.  This enables the keepClipboard resource.
            XTREVWRAP2 = 1045,                              //  Extended Reverse-wraparound mode (XTREVWRAP2), xterm.
            enableAlternateScreenBufferSwitching = 1046,    //  Enable switching to/from Alternate Screen Buffer, xterm.  This works for terminfo-based systems, updating the titeInhibit resource.
            useAlternateScreenBuffer1047 = 1047,            //  Use Alternate Screen Buffer, xterm.  This may be disabled by the titeInhibit resource.
            saveCursor = 1048,                              //  Save cursor as in DECSC, xterm.  This may be disabled by the titeInhibit resource.
            saveCursorAndUseAlternateScreenBuffer = 1049,   /*  Save cursor as in DECSC, xterm.
                                                                After saving the cursor, switch to the Alternate Screen Buffer, clearing it first.
                                                                This may be disabled by the titeInhibit resource.
                                                                This control combines the effects of the 1 0 4 7 and 1 0 4 8  modes.
                                                                Use this with terminfo-based applications rather than the 4 7  mode. 
                                                            */
            setTerminfoFunctionKeyMode = 1050,              //  Set terminfo/termcap function-key mode, xterm.
            setSunFunctionKeyMode = 1051,                   //  Set Sun function-key mode, xterm.
            setHPFunctionKeyMode = 1052,                    //  Set HP function-key mode, xterm.
            setSCOFunctionKeyMode = 1053,                   //  Set SCO function-key mode, xterm.
            setLegacyKeyboardEmulation = 1060,              //  Set legacy keyboard emulation, i.e, X11R6, xterm.
            setVT220KeyboardEmulation = 1061,               //  Set VT220 keyboard emulation, xterm.
            enableReadlineMouseButton1 = 2001,              //  Enable readline mouse button-1, xterm.
            enableReadlineMouseButton2 = 2002,              //  Enable readline mouse button-2, xterm.
            enableReadlineMouseButton3 = 2003,              //  Enable readline mouse button-3, xterm.
            setBracketedPasteMode = 2004,                   //  Set bracketed paste mode, xterm.
            enableReadlineCharacterQuoting = 2005,          //  Enable readline character-quoting, xterm.
            enableReadlineNewlinePasting = 2006,            //  Enable readline newline pasting, xterm.

            __max,
        };
    
        class base {
            enum class typesA : uint16_t {
                __min = GGUI::table::alias(types::__min),
                DEFAULT = __min,
                __max = GGUI::table::alias(types::useAlternateScreenBuffer),
            };
            
            enum class typesB : uint16_t {
                __min = GGUI::table::alias(types::sendMouseXYOnPressAndRelease),
                DEFAULT = __min,
                __max = GGUI::table::alias(types::setVT220KeyboardEmulation),
            };

            enum class typesC : uint16_t {
                __min = GGUI::table::alias(types::enableReadlineMouseButton1),
                DEFAULT = __min,
                __max = GGUI::table::alias(types::__max),
            };
            
            ecma::mode::base<typesA, uint64_t> maskA;
            ecma::mode::base<typesB, uint64_t> maskB;
            ecma::mode::base<typesC> maskC;
            
        public:
            static constexpr size_t capacity = (
                (size_t)typesA::__max - (size_t)typesA::__min + 1 +
                (size_t)typesB::__max - (size_t)typesB::__min + 1 +
                (size_t)typesC::__max - (size_t)typesC::__max + 1
            );

            using dynamicLinearMask = std::vector<std::pair<types, bool>>;   

            // Write defaults
            constexpr base(const base& other) : maskA(other.maskA), maskB(other.maskB), maskC(other.maskC) {}

            constexpr base(std::initializer_list<std::pair<types, bool>> defaults) {
                for (auto d : defaults) {
                    set(d.first, d.second);
                }
            }

            // re-router
            constexpr void set(types bit, bool isSet) {
                if ((uint16_t)bit <= (uint16_t)typesA::__max) {
                    maskA.set((typesA)bit, static_cast<bool>(isSet));
                } else if ((uint16_t)typesB::__min <= (uint16_t)bit && (uint16_t)typesB::__max >= (uint16_t)bit) {
                    maskB.set((typesB)bit, static_cast<bool>(isSet));
                } else if ((uint16_t)typesC::__min <= (uint16_t)bit && (uint16_t)typesC::__max >= (uint16_t)bit) {
                    maskC.set((typesC)bit, static_cast<bool>(isSet));
                }
            }

            constexpr bool get(types t) const {
                if ((uint16_t)t <= (uint16_t)typesA::__max) {
                    return maskA.has((typesA)t);
                } else if ((uint16_t)typesB::__min <= (uint16_t)t && (uint16_t)typesB::__max >= (uint16_t)t) {
                    return maskB.has((typesB)t);
                } else if ((uint16_t)typesC::__min <= (uint16_t)t && (uint16_t)typesC::__max >= (uint16_t)t) {
                    return maskC.has((typesC)t);
                }

                return false;
            }

            // Update deviations
            constexpr void update(const dynamicLinearMask& changes) {
                for (const auto& [bit, value] : changes) {
                    set(bit, value);
                }
            }

            // Use these to determine what modes need to be reverted back
            constexpr dynamicLinearMask getDeviations() const {
                dynamicLinearMask result;

                auto deviationShardA = maskA.getDeviations();
                auto deviationShardB = maskB.getDeviations();
                auto deviationShardC = maskC.getDeviations();

                result.reserve(deviationShardA.size() + deviationShardB.size() + deviationShardC.size());

                for (auto [t, set] : deviationShardA) { result.push_back({(types)t, set}); }
                for (auto [t, set] : deviationShardB) { result.push_back({(types)t, set}); }
                for (auto [t, set] : deviationShardC) { result.push_back({(types)t, set}); }

                return result;
            }
            
            constexpr void invertModes(dynamicLinearMask& filtered) const {
                for (auto& [mode, isSet] : filtered) {
                    isSet = !isSet;
                }
            }

            // Also updates internal synced deviation, so only use this once per requested modes.
            using filteredModeParameters = std::vector<std::pair<ecma::sequence::parameter::numeric, bool>>;
            [[nodiscard("Unique instanced return")]] filteredModeParameters filterModeRequests(const dynamicLinearMask& requested) {
                inplaceVector<std::pair<typesA, bool>, (size_t)typesA::__max - (size_t)typesA::__min> requestedAShard;
                inplaceVector<std::pair<typesB, bool>, (size_t)typesB::__max - (size_t)typesB::__min> requestedBShard;
                inplaceVector<std::pair<typesC, bool>, (size_t)typesC::__max - (size_t)typesC::__min> requestedCShard;

                for (auto [t, set] : requested) {
                    if ((uint16_t)t <= (uint16_t)typesA::__max) {
                        requestedAShard.push_back({(typesA)t, set});
                    } else if ((uint16_t)typesB::__min <= (uint16_t)t && (uint16_t)typesB::__max >= (uint16_t)t) {
                        requestedBShard.push_back({(typesB)t, set});
                    } else if ((uint16_t)typesC::__min <= (uint16_t)t && (uint16_t)typesC::__max >= (uint16_t)t) {
                        requestedCShard.push_back({(typesC)t, set});
                    }
                }

                auto differencesToSyncOnShardA = maskA.getRawDeviations(requestedAShard);
                auto differencesToSyncOnShardB = maskB.getRawDeviations(requestedBShard);
                auto differencesToSyncOnShardC = maskC.getRawDeviations(requestedCShard);

                filteredModeParameters result;
                result.reserve(differencesToSyncOnShardA.size() + differencesToSyncOnShardB.size() + differencesToSyncOnShardC.size());

                for (const auto& [mode, isSet] : differencesToSyncOnShardA) { result.push_back({(uint16_t)mode, isSet}); }
                for (const auto& [mode, isSet] : differencesToSyncOnShardB) { result.push_back({(uint16_t)mode, isSet}); }
                for (const auto& [mode, isSet] : differencesToSyncOnShardC) { result.push_back({(uint16_t)mode, isSet}); }

                // Update deviations based on the requested modes
                maskA.update(differencesToSyncOnShardA);
                maskB.update(differencesToSyncOnShardB);
                maskC.update(differencesToSyncOnShardC);

                return result;
            }
        };
    }

    namespace sequences {
        using namespace ecma::sequences;
        
        namespace miscellaneousControlFunctions {
            /**
             * Ps = 0  ⇒  Report xterm name and version (XTVERSION).
             * The response is a DSR sequence identifying the version:
             * DCS > | text ST
             * @example CSI > Ps q
             */
            const inline auto REQUEST_XTVERSION = makeSequencePreset(
                ecma::sequence::control<ecma::sequence::parameter::numeric, table::finalWithoutIntermediate>(table::finalWithoutIntermediate::XTVERSION),
                {},
                &NullPage,
                dec::sequence::specialParameter(ecma::table::parameters::GREATERTHAN),
                0
            );
        }

        namespace modeSettingFunctions {
            extern void operate_RESET_PRIVATE_MODE(ecma::sequence::base*);
            extern void operate_SET_PRIVATE_MODE(ecma::sequence::base*);
            extern void operate_REQUEST_ANSI_MODE(ecma::sequence::base*);
            extern void operate_REPLY_REQUESTED_ANSI_MODE(ecma::sequence::base*);

            const inline auto RESET_PRIVATE_MODE = makeSequencePatch<specialTypes::HAS_INFINITE_PARAMETERS>(
                ecma::sequence::control<ecma::sequence::parameter::selectable<mode::types>, ecma::table::finalWithoutIntermediate>(ecma::table::finalWithoutIntermediate::RM),
                operate_RESET_PRIVATE_MODE,
                &csiPatch,
                (mode::types)0
            );

            const inline auto SET_PRIVATE_MODE = makeSequencePatch<specialTypes::HAS_INFINITE_PARAMETERS>(
                ecma::sequence::control<ecma::sequence::parameter::selectable<mode::types>, ecma::table::finalWithoutIntermediate>(ecma::table::finalWithoutIntermediate::SM),
                operate_SET_PRIVATE_MODE,
                &csiPatch,
                (mode::types)0
            );

            const inline auto REQUEST_ANSI_MODE = makeSequencePatch(
                ecma::sequence::control<ecma::sequence::parameter::selectable<mode::types>, table::finalWithIntermediate>(table::finalWithIntermediate::DECRQM),
                operate_REQUEST_ANSI_MODE,
                &csiPatch
            );

            const inline auto REPLY_REQUESTED_ANSI_MODE = makeSequencePatch(
                ecma::sequence::control<ecma::sequence::parameter::selectable<mode::types>, table::finalWithIntermediate>(table::finalWithIntermediate::DECRPM),
                operate_REPLY_REQUESTED_ANSI_MODE,
                &csiPatch
            );
        }

        namespace mouseFunctions {
            extern void operate_MOUSE_PRESS(ecma::sequence::base*);
            extern void operate_MOUSE_RELEASE(ecma::sequence::base*);

            /**
             * @brief SGR (1006) mouse encoding reports button presses, motion and wheel events.
             * @example `CSI < Cb ; Cx ; Cy M`. Cb uses mouseButtonTypes bits without the legacy +32 offset. 
             * Coordinates start at 1.
             */
            const inline auto MOUSE_PRESS = makeSequencePatch(
                ecma::sequence::control<ecma::sequence::parameter::numeric, table::finalWithoutIntermediate>(table::finalWithoutIntermediate::MOUSE_PRESS),
                operate_MOUSE_PRESS, &csiPatch, 0, 1, 1
            );

            /**
             * @brief SGR (1006) mouse releases retain the released button's number.
             * @example `CSI < Cb ; Cx ; Cy m`. The lowercase final byte indicates release; 
             * coordinates and modifiers have the same meaning as on press.
             */
            const inline auto MOUSE_RELEASE = makeSequencePatch(
                ecma::sequence::control<ecma::sequence::parameter::numeric, table::finalWithoutIntermediate>(table::finalWithoutIntermediate::MOUSE_RELEASE),
                operate_MOUSE_RELEASE, &csiPatch, 0, 1, 1
            );
        }    
    }

    inline const mode::base defaultModes = {
        {mode::types::sendMouseXY, false},
        {mode::types::showToolbar, true}, // When toolbar support is compiled in.
        {mode::types::startBlinkingCursor, false},
        {mode::types::startBlinkingCursorReadOnly, false},
        {mode::types::enableXOR, true},
        {mode::types::showScrollbar, false},
        {mode::types::enableFontShift, true},
        {mode::types::allow_80_and_132_modes, false},
        {mode::types::moreFix, false},
        {mode::types::turnMarginBell, false},
        {mode::types::XTREVWRAP, false},
        {mode::types::XTLOGGING, false},
        {mode::types::useAlternateScreenBuffer, false},
        {mode::types::sendMouseXYOnPressAndRelease, false},
        {mode::types::useHighliteMouseTracking, false},
        {mode::types::useCellMotionMouseTracking, false},
        {mode::types::useAllMotionMouseTracking, false},
        {mode::types::sendFocusEvents, false},
        {mode::types::enableUTF8MouseMode, false},
        {mode::types::enableSGRMouseMode, false},
        {mode::types::enableAlternateScrollMode, false},
        {mode::types::scrollToBottomOnTTYOutput, true},
        {mode::types::scrollToBottomOnKeyPress, false},
        {mode::types::enableFastScroll, true},
        {mode::types::enableUrxvtMouseMode, false},
        {mode::types::enableSGRMousePixelMode, false},
        {mode::types::utf8ReadOnly, true}, // Assume a UTF-8 locale.
        {mode::types::cjkWidthReadOnly, false},
        {mode::types::emojiWidthReadOnly, false},
        {mode::types::privateWidthReadOnly, true},
        {mode::types::interpretMetaKey, false}, // eightBitMeta defaults to off in a UTF-8 locale.
        {mode::types::enableSpecialAltAndNumLockModifiers, true},
        {mode::types::metaSendsEscape, false},
        {mode::types::deleteKeySendsDEL, false},
        {mode::types::altSendsEscape, false},
        {mode::types::keepSelection, true},
        {mode::types::selectToClipboard, false},
        {mode::types::bellIsUrgent, false},
        {mode::types::popOnBell, false},
        {mode::types::keepClipboard, false},
        {mode::types::XTREVWRAP2, false},
        {mode::types::enableAlternateScreenBufferSwitching, true},
        {mode::types::useAlternateScreenBuffer1047, false},
        {mode::types::saveCursor, true}, // xterm saves the initial cursor in both screen buffers.
        {mode::types::saveCursorAndUseAlternateScreenBuffer, false},
        {mode::types::setTerminfoFunctionKeyMode, false},
        {mode::types::setSunFunctionKeyMode, false},
        {mode::types::setHPFunctionKeyMode, false},
        {mode::types::setSCOFunctionKeyMode, false},
        {mode::types::setLegacyKeyboardEmulation, false},
        {mode::types::setVT220KeyboardEmulation, false},
        {mode::types::enableReadlineMouseButton1, false},
        {mode::types::enableReadlineMouseButton2, false},
        {mode::types::enableReadlineMouseButton3, false},
        {mode::types::setBracketedPasteMode, false},
        {mode::types::enableReadlineCharacterQuoting, false},
        {mode::types::enableReadlineNewlinePasting, false},
    };

    struct components {
    protected:
        // Some xterm implementations do not obey XTVERSION or full standard, partial check is used to determine which parts are accessible, via the requestedModes.
        inplaceVector<mode::types, mode::base::capacity> partiallySupportedModes;
    public:

        enum class stateTypes {
            DISABLED,
            REMAP,
            PARTIAL,
            FULL
        } status = stateTypes::DISABLED;

        constexpr bool enabled() { return (size_t)status >= (size_t)stateTypes::REMAP; }

        constexpr bool enabled(mode::types search) const {
            // We can skip search we FULL support enabled
            if (status == stateTypes::FULL) return true;

            return partiallySupportedModes.empty() || partiallySupportedModes.end() != std::find_if(partiallySupportedModes.begin(), partiallySupportedModes.end(), [&](const auto& val) {
                return val == search;
            });
        }

        mode::base activeModes = defaultModes;
        
        // The xterm mouse extension, represents highlight area data for copy/paste and locations.
        rectangle selectedArea;
        
        void validateXTERM();

        void validateXTVersionDCS(ecma::sequence::base* input);

        bool verifyFullExtensionSupport(ecma::sequence::base* parsed);
        
        void registerPatches();

        void requestCustomIdentification();

        void requestModes(const mode::base::dynamicLinearMask& requestedModes);

        void resetModes();
    private:
        // Only used when partial mode is enabled
        bool checkPartialModeAvailability(mode::types);
    };
}

#endif