#ifndef TERMATRIX_TERMINAL_H
#define TERMATRIX_TERMINAL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define TM_TERMINAL_FALLBACK_ROWS 24
#define TM_TERMINAL_FALLBACK_COLS 80

/** Whether a non-terminal stdout/stdin pair is an error or a finite demo is allowed. */
typedef enum {
    TM_TERMINAL_INTERACTIVE_ONLY,
    TM_TERMINAL_ALLOW_REDIRECTED
} tm_terminal_redirect_policy;

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

/** Win32 console state. Zero-initialise, then use tm_terminal_open/close only. */
typedef struct {
    HANDLE input;
    HANDLE output;
    DWORD saved_input_mode;
    DWORD saved_output_mode;
    UINT saved_output_code_page;
    bool input_mode_changed;
    bool output_mode_changed;
    bool output_code_page_changed;
    bool interactive;
} tm_terminal;
#else
#include <termios.h>

/** POSIX terminal state. Zero-initialise, then use tm_terminal_open/close only. */
typedef struct {
    int input_fd;
    int output_fd;
    struct termios saved_termios;
    bool termios_changed;
    bool interactive;
} tm_terminal;
#endif

/**
 * Prepare the terminal. Interactive mode enables UTF-8/VT output and raw keyboard input
 * (Win32) or raw termios input (POSIX). With TM_TERMINAL_ALLOW_REDIRECTED, a redirected
 * stdin/stdout succeeds with interactive=false and the fallback 24x80 size. On failure,
 * returns false, writes a reason to error, and restores anything already changed.
 */
bool tm_terminal_open(tm_terminal *terminal, tm_terminal_redirect_policy redirect_policy,
                      char *error, size_t error_size);

/** Restore terminal modes changed by tm_terminal_open. Safe to call twice or after a failed open.
 */
void tm_terminal_close(tm_terminal *terminal);

/** Read the current terminal size in rows and columns. */
bool tm_terminal_size(tm_terminal *terminal, int *rows, int *cols, char *error, size_t error_size);

/**
 * Poll for one key without blocking. Sets *key to -1 when no key is pending, otherwise to a
 * small key code (ASCII for letters/digits/controls, 0 for an unknown non-modifier key).
 * Returns false and writes a reason to error on an I/O failure.
 */
bool tm_terminal_read_key(tm_terminal *terminal, int *key, char *error, size_t error_size);

/** Write exactly length bytes of output. Returns false and writes a reason to error on failure. */
bool tm_terminal_write(tm_terminal *terminal, const char *data, size_t length, char *error,
                       size_t error_size);

/** Monotonic clock in nanoseconds. */
uint64_t tm_platform_ticks_ns(void);

/** Sleep for at least nanoseconds. */
void tm_platform_sleep_ns(uint64_t nanoseconds);

/** Install handlers that make tm_platform_stop_requested() true on Ctrl-C/termination signals. */
bool tm_platform_install_signal_handlers(char *error, size_t error_size);

/** True after a termination signal or console control event was received. */
bool tm_platform_stop_requested(void);

/** Return a seed derived from platform varying values (time, process id, performance counter). */
uint64_t tm_platform_random_seed(void);

#endif
