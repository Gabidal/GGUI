#include "xterm.h"
#include "terminal.h"
#include "../utils/logger.h"

namespace GGUI::terminal::xterm {
    ecma::configuration::cellPatch csiPatch(ecma::table::C1::CSI);
    ecma::configuration::page NullPage;

    namespace sequences {
        namespace modeSettingFunctions {
            void operate_RESET_PRIVATE_MODE(ecma::sequence::base* input) {
                auto controlSequence = modeSettingFunctions::RESET_PRIVATE_MODE.transform(input);

                auto params = controlSequence.getParameters();

                // Check if the first parameter is private indicator, if not forward to dec
                if (static_cast<ecma::table::parameters>(params.front().getValueAsInteger()) != ecma::table::parameters::PRIVATE) {
                    TODO("Make a proper orphan sequence adopt system for these kind of situation!")
                    if (currentStates->decComponents.isEnabled()) dec::VT100::sequences::modeSettingFunctions::operate_RESET_MODE(input);
                    else ecma::sequences::modeSettingFunctions::operate_RESET_MODE(input);
                }
            }

            void operate_SET_PRIVATE_MODE(ecma::sequence::base* input) {
                auto controlSequence = modeSettingFunctions::SET_PRIVATE_MODE.transform(input);

                auto params = controlSequence.getParameters();

                // Check if the first parameter is private indicator, if not forward to dec
                if (static_cast<ecma::table::parameters>(params.front().getValueAsInteger()) != ecma::table::parameters::PRIVATE) {
                    TODO("Make a proper orphan sequence adopt system for these kind of situation!")
                    if (currentStates->decComponents.isEnabled()) dec::VT100::sequences::modeSettingFunctions::operate_SET_MODE(input);
                    else ecma::sequences::modeSettingFunctions::operate_SET_MODE(input);
                }
            }

            TODO("move REQUEST_ANSI_MODE and REPLY_REQUESTED_ANSI_MODE into dec.h:VT300")

            // If the connected other terminal asks us what modes we support, this will trigger and we send with a REPLY_REQUESTED_ANSI_MODE
            void operate_REQUEST_ANSI_MODE(ecma::sequence::base* input) {
                auto controlSequence = modeSettingFunctions::REQUEST_ANSI_MODE.transform(input);

                auto params = controlSequence.getParameters();

                
            }

            // This is triggered after we send a REQUEST_ANSI_MODE and receive a REPLY_REQUESTED_ANSI_MODE
            void operate_REPLY_REQUESTED_ANSI_MODE(ecma::sequence::base* input) {
                auto controlSequence = modeSettingFunctions::REPLY_REQUESTED_ANSI_MODE.transform(input);

                auto params = controlSequence.getParameters();
            }
        }

        namespace mouseFunctions {
            bool decodeMouseButtons(const ecma::sequence::parameter::numeric& encoded, ecma::sequence::prefix<ecma::table::finalWithoutIntermediate> tail) {
                if (
                    !currentStates->xtermComponents.activeModes.get(mode::types::useAllMotionMouseTracking) &&
                    !currentStates->xtermComponents.activeModes.get(mode::types::sendMouseXYOnPressAndRelease)
                ) return false;

                uint16_t encodedValue;

                if (currentStates->xtermComponents.activeModes.get(mode::types::enableSGRMouseMode)) {
                    // secondary since < and b are combined because of missing separator
                    encodedValue = encoded.getPrimaryValueAndSecondaries().back().first;
                } else {
                    encodedValue = encoded.getValueAsInteger() - 32;
                }
                
                bool motion = encodedValue & 32;
                bool shift = encodedValue & 4;
                bool alt = encodedValue & 8;
                bool control = encodedValue & 16;
                
                // check shift
                currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::SHIFT)].setState(shift);
                // meta
                currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::ALT)].setState(alt);
                // control
                currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::CTRL)].setState(control);

                // Detect shift, meta and control
                uint8_t buttons = encodedValue & 0xc3;

                bool release;

                TODO("Add UTF-8 tracking mode support")
                TODO("Add SGR-Pixels tracking mode support")
                TODO("Add URXVT tracking mode support")

                // SGR mode
                if (currentStates->xtermComponents.activeModes.get(mode::types::enableSGRMouseMode)) {
                    /** CSI < b ; Px ; Py m/M
                    * coordinates and a final character which is M for button press and m for button release.
                    * The encoded button value in this case does not add 32 since that was useful only in the X10
                    * scheme for ensuring that the byte containing the button value is a printable code.
                    */

                    // Dl = M and SGR = m    
                    release = tail.getValue() == ecma::table::finalWithoutIntermediate::SGR;

                    if (!release && tail.getValue() != ecma::table::finalWithoutIntermediate::DL)
                        return motion;
                } else {    // Normal tracking mode
                    // CSI M @ Cx ; Cy
                    // Where: @ = 32 + 0 (button 1) + 32 (motion indicator). Similarly,motion with button 3 down is reported as CSI M B ; Cx ; Cy.
                    // Where: B = 32 + 2 (button 3) + 32 (motion indicator)

                    release = buttons == 3;

                    // If motion mode is given then this packet is only about mouse movements and not our problem.
                    if (motion && release) return motion;
                }
                
                if (buttons & 0x40) {
                    switch (buttons & 3) {
                        case 0:
                            currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::SCROLL_UP)].setState(!release);
                            currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::SCROLL_DOWN)].setState(false);
                            break;
                        case 1:
                            currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::SCROLL_DOWN)].setState(!release);
                            currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::SCROLL_UP)].setState(false);
                            break;
                        // case 2:
                        //     currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::SCROLL_LEFT)].setState(true);
                        // case 3:
                        //     currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::SCROLL_RIGHT)].setState(true);
                    }
                } else if (buttons & 0x80) {
                    // buttons 8 - 11
                } else {
                    switch (buttons & 3) {
                        case 0:
                            currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::LEFT_CLICK)].setState(!release);
                            break;
                        case 1:
                            currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::MIDDLE_CLICK)].setState(!release);
                            break;
                        case 2:
                            currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::RIGHT_CLICK)].setState(!release);
                            break;
                    }

                    // only on normal tracking mode, otherwise individual button disabling.
                    if (release && !currentStates->xtermComponents.activeModes.get(mode::types::enableSGRMouseMode)) {
                        currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::LEFT_CLICK)].setState(false);
                        currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::MIDDLE_CLICK)].setState(false);
                        currentStates->keyRegistry->currentKeyboardState[GGUI::table::getRelative(converter::input::key::types::RIGHT_CLICK)].setState(false);
                    }
                }

                return motion;
            }

            void decodeMouseCoordinates(const std::span<ecma::sequence::parameter::numeric> params, bool confirmedMotion) {
                if (
                    !currentStates->xtermComponents.activeModes.get(mode::types::useAllMotionMouseTracking) && 
                    !currentStates->xtermComponents.activeModes.get(mode::types::sendMouseXYOnPressAndRelease) && 
                    !confirmedMotion
                ) return;

                switch (params.size()) {
                    // CSI M ... CxCy
                    case 1: {   // CxCy, down shift and -32 on both
                        uint16_t encodedPosition = params.front().getValueAsInteger();

                        uint8_t Cx = (encodedPosition >> 8) - 32 - 1;   // additional -1 since we use zero as origin.
                        uint8_t Cy = (encodedPosition & 0xff) - 32 - 1;

                        currentStates->keyRegistry->activeMouse.position = {Cx, Cy};
                        break;
                    } case 2: {
                        currentStates->keyRegistry->activeMouse.position = {
                            params[0].getValueAsInteger(),  // x
                            params[1].getValueAsInteger()   // y
                        };
                        break;
                    }
                }
            }

            void operate_MOUSE_PRESS(ecma::sequence::base* input) {
                auto controlSequence = mouseFunctions::MOUSE_PRESS.transform(input);

                auto params = controlSequence.getParameters();

                // Check if the specialized '<' is present or not, if not then we will default to one lower layer e.g: ecma-48
                const auto& greaterThan = params.front().getValueAsInteger();

                if ((ecma::table::parameters)greaterThan != ecma::table::parameters::LESSTHAN) {
                    ecma::sequences::editorFunctions::operate_DELETE_LINE(input);
                    return;
                }

                bool confirmedMotion = decodeMouseButtons(params.front(), static_cast<ecma::table::finalWithoutIntermediate>(controlSequence.getPostfix().getFinalByte()));

                decodeMouseCoordinates(std::span<ecma::sequence::parameter::numeric>(params.begin() + 1, params.end()), confirmedMotion);

            }

            void operate_MOUSE_RELEASE(ecma::sequence::base* input) {
                auto controlSequence = mouseFunctions::MOUSE_RELEASE.transform(input);

                auto params = controlSequence.getParameters();

                // Check if the specialized '<' is present or not, if not then we will default to one lower layer e.g: ecma-48
                const auto& greaterThan = params.front().getValueAsInteger();

                if ((ecma::table::parameters)greaterThan != ecma::table::parameters::LESSTHAN) {
                    ecma::sequences::presentationControlFunctions::operate_SELECT_GRAPHIC_RENDITION(input);
                    return;
                }

                bool confirmedMotion = decodeMouseButtons(params.front(), static_cast<ecma::table::finalWithoutIntermediate>(controlSequence.getPostfix().getFinalByte()));

                decodeMouseCoordinates(std::span<ecma::sequence::parameter::numeric>(params.begin() + 1, params.end()), confirmedMotion);

            }
        }
    }

    void components::validateXTVersionDCS(ecma::sequence::base* input) {
        auto DCS = static_cast<ecma::sequence::string*>(input);
        
        // Check if prefix holds DCS
        if (DCS->getValue() != ecma::table::C1::DCS) return;

        // Answer string is something like this: ">|XTerm(...)"
        auto preview = DCS->preview();

        if (!preview.starts_with(">|XTerm(")) return;   // We dont really care about the VT emulation number here, since our later probe system will regardless recognize capabilities

        // We assume that xterm interpreters that have most of implementation done also respond to XTVERSION codes.
        status = stateTypes::FULL;
        currentStates->ecmaComponents.enabled = true;
    }

    bool components::verifyFullExtensionSupport(ecma::sequence::base* parsed) {
        if (parsed->getType() != ecma::sequence::types::STRING || enabled()) return false;   // XTerm 95 does not qualify
        
        validateXTVersionDCS(parsed);

        registerPatches();

        return enabled();
    }

    void components::validateXTERM() {
        // First we try Full support:

        // Call additional identification requests needed by 3'rd party modules
        requestCustomIdentification();

        // Wait for parsed answer
        currentStates->transmission.waitForInput();

        for (auto* sequence : currentStates->transmission.parsedInputBuffer) {
            if (verifyFullExtensionSupport(sequence)) continue;        // skip going through with others.
        }

        if (enabled()) return;
    }

    void components::registerPatches() {
        if (!enabled()) return;

        auto& pages = currentStates->ecmaComponents.pageManager;
        pages.patch(csiPatch, ecma::configuration::repertoire::C1);
    }

    void components::requestCustomIdentification() {
        currentStates->transmission.send(
            sequences::miscellaneousControlFunctions::REQUEST_XTVERSION.compile()
        );
    }
    
    bool components::checkPartialModeAvailability(mode::types toCheck) {
        // now we try partial setup with DECRQM
    }

    void components::requestModes(const mode::base::dynamicLinearMask& requestedModes) {
        if (!enabled()) return;

        if (status == stateTypes::PARTIAL) for (auto m : requestedModes) {
            if (!checkPartialModeAvailability(m.first)) {
                logger::log("xterm partial mode does not support requested mode: " + std::to_string((uint16_t)m.first));
                continue;
            }
        }

        auto filteredModes = activeModes.filterModeRequests(requestedModes);

        if (filteredModes.empty()) return;

        std::vector<ecma::sequence::parameter::numeric> setModes;
        std::vector<ecma::sequence::parameter::numeric> resetModes;

        setModes.push_back(dec::sequence::specialParameter(ecma::table::parameters::PRIVATE));
        resetModes.push_back(dec::sequence::specialParameter(ecma::table::parameters::PRIVATE));

        for (const auto& [param, isSet] : filteredModes) {
            if (isSet) {
                setModes.push_back(param);
            } else {
                resetModes.push_back(param);
            }
        }

        currentStates->transmission.send(
            sequences::modeSettingFunctions::SET_PRIVATE_MODE.compile(setModes)
        );
        
        currentStates->transmission.send(
            sequences::modeSettingFunctions::RESET_PRIVATE_MODE.compile(resetModes)
        );
    }
    
    void components::resetModes() {
        auto toReset = activeModes.getDeviations();
        requestModes(toReset);
    }
}