#include "ui/keyboard.h"

#ifdef _WIN32

#include <conio.h>

namespace ui
{
    bool keyPressed()
    {
        if (_kbhit()) {
            _getch();
            return true;
        }
        return false;
    }
}

#else

#include <sys/select.h>
#include <termios.h>
#include <unistd.h>

namespace ui
{
    bool keyPressed()
    {
        // Briefly switch the terminal to unbuffered, no-echo input so one key press is visible
        // without waiting for Enter, then put it back.
        termios saved;
        const bool isTerminal = (tcgetattr(STDIN_FILENO, &saved) == 0);
        if (isTerminal) {
            termios raw = saved;
            raw.c_lflag &= ~static_cast<tcflag_t>(ICANON | ECHO);
            raw.c_cc[VMIN] = 0;
            raw.c_cc[VTIME] = 0;
            tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        }

        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(STDIN_FILENO, &readable);
        timeval none{ 0, 0 };

        bool pressed = false;
        if (select(STDIN_FILENO + 1, &readable, nullptr, nullptr, &none) > 0) {
            char key;
            pressed = (read(STDIN_FILENO, &key, 1) > 0);
        }

        if (isTerminal)
            tcsetattr(STDIN_FILENO, TCSANOW, &saved);
        return pressed;
    }
}

#endif
