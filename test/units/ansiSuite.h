#ifndef _ANSI_SUITE_H_
#define _ANSI_SUITE_H_

#include "utils.h"
#include <ggui_dev.h>

// ANSI escape sequence and UTF conversion validation.

namespace tester {
    class ansiSuite : public utils::TestSuite {
    public:
        ansiSuite() : utils::TestSuite("ANSI / UTF core tester") {
            // add_test("sgr_basic_enable", "Enable basic SGR features", test_sgr_basic_enable);
            // add_test("private_sgr_enable_disable", "Enable/Disable private SGR features", test_private_sgr_enable_disable);
            // add_test("cursor_shape_sequences", "Cursor shape control sequence formatting", test_cursor_shape_sequences);
            // add_test("rgb_overhead_generation", "RGB overhead (text/background) generation & overload parity", test_rgb_overhead_generation);
            // add_test("utf_superstring_transparency", "UTF toSuperString transparent vs opaque background", test_utf_superstring_transparency);
        }

    private:
        

    };
}

#endif