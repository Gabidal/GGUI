#ifdef __linux__
#include <sys/ioctl.h>
#include <termios.h>
#include <unistd.h>
#include <sys/uio.h> // Needed for writev
#include <sys/fcntl.h>
#include <sys/stat.h>
#include <signal.h>
#include <errno.h>
#include <cstring>
#include <poll.h>

#include "../utils/logger.h"

#include "terminal.h"

#include "../core.h"

// Sources for interrupts
// https://man7.org/linux/man-pages/man3/termios.3.html
// https://www.ecma-international.org/wp-content/uploads/ECMA-16_2nd_edition_june_1973.pdf

namespace GGUI::terminal {
    // These are re-routable, set these to master/slave handles for PTY or anything really.
    static struct device {
    protected:
        // This has a potential problem where, one of the two devices constructs after the other when on same tty configs
        // And when destructs, the latter constructor which took the first constructs tcsetattr as terminal default!!!
        termios previousState;
    public:
        static constexpr int32_t CLOSED_HANDLE = -1;

        int32_t handle;
        termios state;

        device() : handle(CLOSED_HANDLE), state({}) {}

        ~device() {
            if (handle == CLOSED_HANDLE) return;
        
            // Default terminal state to previousState
            if (tcsetattr(handle, TCSANOW, &previousState) < 0) {
                GGUI::logger::log("ERROR: Failed to restore terminal attributes: " + std::string(strerror(errno)) + " for handle: " + std::to_string(handle));
            }

            close(handle); // Clean up handle on destruction
        }

        constexpr const termios& getDefault() const { return previousState; } 

        void update(int32_t newHandle) {
            if (handle != CLOSED_HANDLE) close(handle); // Close previous handle if open

            handle = newHandle;

            // Only do termios checks and binds if the given route is a tty valid, if not we dont need termios and are probably buffering into a file or a pipe.
            if (isatty(handle)) {
                if (tcgetattr(handle, &previousState) < 0) {    // fetch tty attributes from kernel
                    GGUI::logger::log("ERROR: Failed to get terminal attributes: " + std::string(strerror(errno)));
                }

                // Copy current configs to the new active states
                state = previousState;

                // Since we have our own control sequence parsing we need the line discipline to be raw
                cfmakeraw(&state);
                state.c_lflag |= ISIG;  TODO("Try to find a way to distinguish between normal transmission ETX and ctrl+c given as ETX")

                // Since cfmakeraw does not push the update, we need to push it manually:
                if (tcsetattr(handle, TCSANOW, &state) < 0) {
                    GGUI::logger::log("ERROR: Failed to set terminal attributes: " + std::string(strerror(errno)));
                }
            }
        }
    } 
        input,          // Used to read input from the incoming transmission
        output;         // Used to write into the presentation buffer, which is shown

    // Simple helper struct for packaging custom flags and device serial locations to be opened and routed into. 
    struct routable {
        std::string_view AbsolutePath;
        int32_t flags;
    };

    void routeTo(routable in, routable out) {
        // Open the input and output files with the specified flags
        int32_t inHandle = open(in.AbsolutePath.data(), in.flags | O_RDONLY);
        if (inHandle == device::CLOSED_HANDLE) {
            GGUI::logger::log("ERROR: Failed to open input route: " + std::string(strerror(errno)));
            return;
        }

        int32_t outHandle = open(out.AbsolutePath.data(), out.flags | O_WRONLY);
        if (outHandle == device::CLOSED_HANDLE) {
            GGUI::logger::log("ERROR: Failed to open output route: " + std::string(strerror(errno)));
            close(inHandle);    // close inHandle if inHandle succeeds but outHandle fails
            return;
        }

        // Update the input and output handles and states
        input.update(inHandle);
        output.update(outHandle);
    }

    IVector2 getScreenDimensions() {
        struct winsize w;
        if (ioctl(output.handle, TIOCGWINSZ, &w) == -1) {
            GGUI::logger::log("ERROR: Failed to get window size: " + std::string(strerror(errno)));
            return { 0, 0 }; // Return a default size on error
        }
        return { w.ws_col, w.ws_row };
    }

    // Updates main dom and terminal.screen.dimensions
    void updateScreenDimensions() {
        IVector2 newSize = getScreenDimensions();
        
        // Update terminal backend
        currentStates->screen.dimensions = newSize;

        // Notify the renderer of change
        getRoot()->setDimensions(newSize);  TODO("Move this into renderer thread and flag resize here.")
    }

    void setAutomaticScreenResizeHandler() {
        // Create a sigaction for window resize
        struct sigaction resizeHandler;

        resizeHandler.sa_handler = [](int) {
            updateScreenDimensions();
        };

        sigemptyset(&resizeHandler.sa_mask);    // Clears any other handler which could potentially hinder this handler.

        resizeHandler.sa_flags = 0;              // Since sigaction flags does not get auto constructed, we need to clean it.

        if (sigaction(SIGWINCH, &resizeHandler, nullptr) == -1) {
            GGUI::logger::log("ERROR: Failed to set SIGWINCH handler: " + std::string(strerror(errno)));
        }
    }
    
    // Whitelist of what signals are permitted to terminate GGUI
    struct SignalWhitelist {
    protected:
        static constexpr std::array<int, 4> defaultSignalTriggers = {
            SIGINT,     // ctrl+c
            SIGSTOP,    // ctrl+z
            SIGTERM,
            SIGQUIT,
        };
    public:

        sigset_t listed;
        device* pipe;

        SignalWhitelist(device& targetPipe) : pipe(&targetPipe) {
            sigemptyset(&listed);
            for (auto i : defaultSignalTriggers) {
                sigaddset(&listed, i);
            }
        }
        
        void modify(inplaceVector<std::pair<interrupt::types, bool>, interrupt::dynamicLinearMask::capacity> given) {
            for (auto i : given) {
                int setValue;

                // We cant just set as boolean true, these need to contain the actual remapping values like ETX for ctrl+c, etc...
                if (i.second) setValue = pipe->getDefault().c_cc[static_cast<int>(i.first)]; 
                else setValue = _POSIX_VDISABLE;

                pipe->state.c_cc[static_cast<int>(i.first)] = setValue;
            }

            if (tcsetattr(pipe->handle, TCSANOW, &pipe->state) < 0) {
                GGUI::logger::log("ERROR: Failed to set terminal attributes for signal whitelist: " + std::string(strerror(errno)));
            }
        }
    } activeSignalWhitelist(input);

    // Signal handler thread function
    void onTerminationCleanupThread() {
        int sig = 0;
        while (true) {
            if (sigwait(&activeSignalWhitelist.listed, &sig) != 0) continue;

            // Got signal: safe context here!
            core::SignalWorkerThreadTermination();
            break;  // Or handle multiple if needed
        }
    }

    // Call this before spawning new threads
    void requestPlatformRequiredSignalHandlingSetupBeforeThreadSpawn() {
        // Block in all current/future threads
        pthread_sigmask(SIG_BLOCK, &activeSignalWhitelist.listed, nullptr);  
    }

    /*
     * As mentioned by https://docs.oracle.com/cd/E19120-01/open.solaris/816-5137/gen-75415/index.html
     * "All signals identified by the set argument must be blocked on all threads, including the calling thread. Otherwise, sigwait() might not work correctly."
     */
    TODO("NOTE: the activesignalWhitelist is not updated here!!!")
    void setGracefulExitOnCrash() {
        std::thread sigThread(onTerminationCleanupThread);
        sigThread.detach(); // Make it independent.
    }

    void platformInit() {
        // By default we route to the standard streams, but this can be changed by calling routeTo with custom paths and flags.
        routeTo(
            { "/dev/stdin",  0 },   // Input route
            { "/dev/stdout", 0 }    // Output route
        );

        // Set up automatic screen resize handling
        setAutomaticScreenResizeHandler();

        // Handles what the ~gguiHandler() cant
        setGracefulExitOnCrash();
    }

    // Used from outside linux.cpp to ask regardless of platform type, whether the connection was established correctly
    bool isConnected() {
        return input.handle != device::CLOSED_HANDLE && output.handle != device::CLOSED_HANDLE;
    }

    // Default deinit (NOP)
    void platformDeinit() {}

    void interrupt::flush(interrupt::dynamicLinearMask requested) {
        activeSignalWhitelist.modify(requested);
    }

    // Here we translate the linux specific termios and API it back via the terminal::transmission data
    void queryInput() {
        // Use poll to wait briefly for readability; if not readable, sleep a bit to avoid busy-loop.
        struct pollfd pollFileDescriptor = {
            input.handle,
            POLLIN,
            0
        };

        constexpr nfds_t  fileDescriptorCount = 1;

        if (poll(
            &pollFileDescriptor,
            fileDescriptorCount,
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::seconds(10)).count()
        ) <= 0) {
            // No data; avoid spinning
            currentStates->transmission.inputSize = 0;
            
            // GGUI::logger::log("poll timeout!");
            return;
        }

        ssize_t potentiallyNegative = read(input.handle, currentStates->transmission.inputBuffer.data(), currentStates->transmission.capacity);
        if (potentiallyNegative <= 0) {
            // EOF or error; normalize to 0 to signal no input
            potentiallyNegative = 0;
        }
        
        currentStates->transmission.inputSize = static_cast<unsigned int>(potentiallyNegative);
    }

    void queryOutput(std::vector<std::string_view>&& queue) {
        // transforms the incoming queued vector of strings into iovec
        std::vector<iovec> vec;
        vec.reserve(queue.size());

        ssize_t totalSize = 0;

        for (const auto& str : queue) {
            vec.push_back({ (void*)str.data(), str.size() });
            totalSize += str.size();
        }

        // GGUI::logger::log("sending bytes...");
        ssize_t wrote = writev(output.handle, vec.data(), vec.size());
        if (wrote != totalSize) {
            GGUI::logger::log("Failed to fully write to: '" + std::to_string(output.handle) + "' (wrote " + std::to_string(wrote) + " of " + std::to_string(totalSize) + ")");
        }

        // force the PTY to flush our bytes
        if (tcdrain(output.handle) < 0) {
            GGUI::logger::log("ERROR: Failed to drain terminal output: " + std::string(strerror(errno)));
        }
    }

    void setGlyphWidth(cell& data) {
        std::string_view glyphs = data.getGlyphs();

        if (glyphs.empty()) {
            data.width = 0;
            return;
        }

        // Check if it's single-byte ASCII
        if (static_cast<unsigned char>(glyphs[0]) < 0x80) {
            data.width = (glyphs[0] >= 0x20 && glyphs[0] != 0x7F) ? 1 : 0;
            return;
        }

        // Check decode UTF-8 string_view to a single wchar_t code point
        wchar_t wc = 0;
        
        // std::mbtowc parses single multibyte characters using the system locale
        // Ensure setlocale(LC_CTYPE, "") has been called elsewhere in app initialization
        int bytes_read = std::mbtowc(&wc, glyphs.data(), glyphs.size());

        if (bytes_read <= 0) {
            // Invalid UTF-8 sequence or null byte
            data.width = 0;
            return;
        }

        // Check query system terminal width
        int width = wcwidth(wc);

        // wcwidth returns -1 for unprintable characters (e.g. control chars, formatting marks)
        data.width = static_cast<uint8_t>(std::max(0, width));
    }
}

#endif