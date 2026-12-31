#include "termatrix/terminal.h"

#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define TM_NANOSECONDS_PER_SECOND UINT64_C(1000000000)
#define TM_WRITE_CHUNK UINT64_C(1048576)

static volatile sig_atomic_t g_stop_requested = 0;

static void set_error(char *error, size_t error_size, const char *format, ...) {
    va_list args;

    if (error == NULL || error_size == 0U) {
        return;
    }
    va_start(args, format);
    (void)vsnprintf(error, error_size, format, args);
    va_end(args);
}

static BOOL WINAPI console_control_handler(DWORD control_type) {
    (void)control_type;
    g_stop_requested = 1;
    return TRUE;
}

bool tm_platform_install_signal_handlers(char *error, size_t error_size) {
    if (!SetConsoleCtrlHandler(console_control_handler, TRUE)) {
        set_error(error, error_size,
                  "failed to install console control handler (Windows error %lu)",
                  (unsigned long)GetLastError());
        return false;
    }
    return true;
}

bool tm_platform_stop_requested(void) {
    return g_stop_requested != 0;
}

uint64_t tm_platform_random_seed(void) {
    LARGE_INTEGER counter;
    uint64_t seed = (uint64_t)GetCurrentProcessId() << 32;

    seed ^= (uint64_t)GetTickCount();
    seed ^= (uint64_t)(uintptr_t)&counter;
    if (QueryPerformanceCounter(&counter)) {
        seed ^= (uint64_t)counter.QuadPart;
    }
    return seed;
}

uint64_t tm_platform_ticks_ns(void) {
    LARGE_INTEGER counter;
    LARGE_INTEGER frequency;
    uint64_t count;
    uint64_t rate;

    if (!QueryPerformanceCounter(&counter) || !QueryPerformanceFrequency(&frequency) ||
        frequency.QuadPart <= 0) {
        return 0U;
    }
    count = (uint64_t)counter.QuadPart;
    rate = (uint64_t)frequency.QuadPart;
    return (count / rate) * TM_NANOSECONDS_PER_SECOND +
           ((count % rate) * TM_NANOSECONDS_PER_SECOND) / rate;
}

void tm_platform_sleep_ns(uint64_t nanoseconds) {
    uint64_t milliseconds;

    if (nanoseconds == 0U) {
        return;
    }
    milliseconds = (nanoseconds + UINT64_C(999999)) / UINT64_C(1000000);
    if (milliseconds > (uint64_t)MAXDWORD) {
        milliseconds = (uint64_t)MAXDWORD;
    }
    Sleep((DWORD)milliseconds);
}

bool tm_terminal_open(tm_terminal *terminal, tm_terminal_redirect_policy redirect_policy,
                      char *error, size_t error_size) {
    HANDLE input;
    HANDLE output;
    DWORD input_mode = 0;
    DWORD output_mode = 0;
    DWORD raw_input_mode;
    UINT code_page;
    DWORD windows_error;

    if (terminal == NULL) {
        set_error(error, error_size, "internal error: terminal must not be NULL");
        return false;
    }
    memset(terminal, 0, sizeof(*terminal));
    input = GetStdHandle(STD_INPUT_HANDLE);
    output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (output == NULL || output == INVALID_HANDLE_VALUE) {
        set_error(error, error_size, "standard output is not available");
        return false;
    }
    terminal->input = input;
    terminal->output = output;
    if (input == NULL || input == INVALID_HANDLE_VALUE) {
        if (redirect_policy == TM_TERMINAL_ALLOW_REDIRECTED) {
            return true;
        }
        set_error(error, error_size,
                  "standard input is not available (keyboard control requires an interactive "
                  "terminal)");
        return false;
    }

    {
        bool input_is_console = GetConsoleMode(input, &input_mode) != 0;
        bool output_is_console = GetConsoleMode(output, &output_mode) != 0;

        if (!input_is_console || !output_is_console) {
            if (redirect_policy == TM_TERMINAL_ALLOW_REDIRECTED) {
                return true;
            }
            if (!output_is_console) {
                set_error(error, error_size,
                          "standard output is not a terminal (use --frames N for a finite "
                          "non-interactive run)");
            } else {
                set_error(error, error_size,
                          "standard input is not a terminal (keyboard control requires an "
                          "interactive terminal)");
            }
            return false;
        }
    }

    code_page = GetConsoleOutputCP();
    if (code_page == 0U || SetConsoleOutputCP(CP_UTF8) == 0) {
        set_error(error, error_size,
                  "failed to switch the console to UTF-8 output (Windows error %lu)",
                  (unsigned long)GetLastError());
        return false;
    }
    terminal->saved_output_code_page = code_page;
    terminal->output_code_page_changed = true;

    if (!SetConsoleMode(output, output_mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
        windows_error = GetLastError();
        set_error(error, error_size,
                  "failed to enable virtual terminal processing (Windows error %lu); Windows 10 "
                  "or newer is required",
                  (unsigned long)windows_error);
        tm_terminal_close(terminal);
        return false;
    }
    terminal->saved_output_mode = output_mode;
    terminal->output_mode_changed = true;

    raw_input_mode =
        input_mode & ~(DWORD)(ENABLE_ECHO_INPUT | ENABLE_LINE_INPUT | ENABLE_PROCESSED_INPUT |
                              ENABLE_MOUSE_INPUT | ENABLE_QUICK_EDIT_MODE);
    raw_input_mode |= ENABLE_EXTENDED_FLAGS;
    if (!SetConsoleMode(input, raw_input_mode)) {
        windows_error = GetLastError();
        set_error(error, error_size,
                  "failed to switch the console to raw input mode (Windows error %lu)",
                  (unsigned long)windows_error);
        tm_terminal_close(terminal);
        return false;
    }
    terminal->saved_input_mode = input_mode;
    terminal->input_mode_changed = true;

    if (!FlushConsoleInputBuffer(input)) {
        windows_error = GetLastError();
        set_error(error, error_size, "failed to clear pending console input (Windows error %lu)",
                  (unsigned long)windows_error);
        tm_terminal_close(terminal);
        return false;
    }
    terminal->interactive = true;
    return true;
}

void tm_terminal_close(tm_terminal *terminal) {
    if (terminal == NULL) {
        return;
    }
    if (terminal->input_mode_changed) {
        (void)SetConsoleMode(terminal->input, terminal->saved_input_mode);
        terminal->input_mode_changed = false;
    }
    if (terminal->output_mode_changed) {
        (void)SetConsoleMode(terminal->output, terminal->saved_output_mode);
        terminal->output_mode_changed = false;
    }
    if (terminal->output_code_page_changed) {
        (void)SetConsoleOutputCP(terminal->saved_output_code_page);
        terminal->output_code_page_changed = false;
    }
    terminal->interactive = false;
}

bool tm_terminal_size(tm_terminal *terminal, int *rows, int *cols, char *error, size_t error_size) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    int row_count;
    int column_count;

    if (terminal == NULL || rows == NULL || cols == NULL) {
        set_error(error, error_size, "internal error: terminal, rows and cols must not be NULL");
        return false;
    }
    if (!terminal->interactive) {
        *rows = TM_TERMINAL_FALLBACK_ROWS;
        *cols = TM_TERMINAL_FALLBACK_COLS;
        return true;
    }
    if (!GetConsoleScreenBufferInfo(terminal->output, &info)) {
        set_error(error, error_size, "failed to read the console size (Windows error %lu)",
                  (unsigned long)GetLastError());
        return false;
    }
    row_count = (int)(info.srWindow.Bottom - info.srWindow.Top) + 1;
    column_count = (int)(info.srWindow.Right - info.srWindow.Left) + 1;
    if (row_count < 1 || column_count < 1) {
        set_error(error, error_size, "console reported an empty size (%dx%d)", column_count,
                  row_count);
        return false;
    }
    *rows = row_count;
    *cols = column_count;
    return true;
}

static bool is_modifier_key(WORD virtual_key) {
    return virtual_key == VK_SHIFT || virtual_key == VK_CONTROL || virtual_key == VK_MENU ||
           virtual_key == VK_CAPITAL || virtual_key == VK_NUMLOCK || virtual_key == VK_SCROLL ||
           virtual_key == VK_LWIN || virtual_key == VK_RWIN;
}

bool tm_terminal_read_key(tm_terminal *terminal, int *key, char *error, size_t error_size) {
    if (terminal == NULL || key == NULL) {
        set_error(error, error_size, "internal error: terminal and key must not be NULL");
        return false;
    }
    *key = -1;
    if (!terminal->interactive) {
        return true;
    }
    for (;;) {
        DWORD event_count = 0;
        INPUT_RECORD record;
        DWORD records_read = 0;
        KEY_EVENT_RECORD *key_event;

        if (!GetNumberOfConsoleInputEvents(terminal->input, &event_count)) {
            set_error(error, error_size, "failed to poll console input (Windows error %lu)",
                      (unsigned long)GetLastError());
            return false;
        }
        if (event_count == 0U) {
            return true;
        }
        if (!ReadConsoleInputW(terminal->input, &record, 1U, &records_read)) {
            set_error(error, error_size, "failed to read console input (Windows error %lu)",
                      (unsigned long)GetLastError());
            return false;
        }
        if (records_read == 0U || record.EventType != KEY_EVENT) {
            continue;
        }
        key_event = &record.Event.KeyEvent;
        if (!key_event->bKeyDown) {
            continue;
        }
        if (key_event->wVirtualKeyCode == VK_ESCAPE) {
            *key = 27;
            return true;
        }
        if (key_event->wVirtualKeyCode == 'C' &&
            (key_event->dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) != 0U) {
            *key = 3;
            return true;
        }
        if (key_event->uChar.UnicodeChar != 0) {
            *key = (int)key_event->uChar.UnicodeChar;
            if (*key > 127) {
                *key = 127;
            }
            return true;
        }
        if (!is_modifier_key(key_event->wVirtualKeyCode)) {
            *key = 0;
            return true;
        }
    }
}

bool tm_terminal_write(tm_terminal *terminal, const char *data, size_t length, char *error,
                       size_t error_size) {
    size_t offset = 0U;

    if (terminal == NULL || (data == NULL && length > 0U)) {
        set_error(error, error_size, "internal error: terminal and data must not be NULL");
        return false;
    }
    if (length == 0U) {
        return true;
    }
    while (offset < length) {
        size_t remaining = length - offset;
        DWORD chunk = remaining > (size_t)TM_WRITE_CHUNK ? (DWORD)TM_WRITE_CHUNK : (DWORD)remaining;
        DWORD written = 0U;

        if (!WriteFile(terminal->output, data + offset, chunk, &written, NULL)) {
            set_error(error, error_size, "failed to write to the terminal (Windows error %lu)",
                      (unsigned long)GetLastError());
            return false;
        }
        if (written == 0U) {
            set_error(error, error_size, "failed to write to the terminal: zero bytes written");
            return false;
        }
        offset += (size_t)written;
    }
    return true;
}
