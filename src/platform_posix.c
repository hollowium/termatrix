/* NOLINTNEXTLINE(bugprone-reserved-identifier): feature-test macro required for POSIX APIs. */
#define _POSIX_C_SOURCE 200809L

#include "termatrix/terminal.h"

#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define TM_NANOSECONDS_PER_SECOND UINT64_C(1000000000)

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

static void stop_handler(int signal_number) {
    (void)signal_number;
    g_stop_requested = 1;
}

bool tm_platform_install_signal_handlers(char *error, size_t error_size) {
    static const int SIGNALS[] = {SIGINT, SIGTERM, SIGHUP};
    struct sigaction action;
    size_t index;

    memset(&action, 0, sizeof(action));
    action.sa_handler = stop_handler;
    (void)sigemptyset(&action.sa_mask);
    action.sa_flags = 0;
    for (index = 0U; index < sizeof(SIGNALS) / sizeof(SIGNALS[0]); index += 1U) {
        if (sigaction(SIGNALS[index], &action, NULL) != 0) {
            set_error(error, error_size, "failed to install termination handler: %s",
                      strerror(errno));
            return false;
        }
    }
    return true;
}

bool tm_platform_stop_requested(void) {
    return g_stop_requested != 0;
}

uint64_t tm_platform_random_seed(void) {
    struct timespec now;
    uint64_t seed = (uint64_t)(uintptr_t)&now;
    time_t seconds = time(NULL);

    if (clock_gettime(CLOCK_REALTIME, &now) == 0) {
        seed ^= (uint64_t)now.tv_sec * TM_NANOSECONDS_PER_SECOND + (uint64_t)now.tv_nsec;
    } else if (seconds != (time_t)-1) {
        seed ^= (uint64_t)seconds;
    } else {
        seed ^= UINT64_C(0x9E3779B97F4A7C15);
    }
    seed ^= (uint64_t)(unsigned long)getpid() << 32;
    return seed;
}

uint64_t tm_platform_ticks_ns(void) {
    struct timespec now;

    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        return 0U;
    }
    return (uint64_t)now.tv_sec * TM_NANOSECONDS_PER_SECOND + (uint64_t)now.tv_nsec;
}

void tm_platform_sleep_ns(uint64_t nanoseconds) {
    struct timespec request;

    if (nanoseconds == 0U) {
        return;
    }
    request.tv_sec = (time_t)(nanoseconds / TM_NANOSECONDS_PER_SECOND);
    request.tv_nsec = (long)(nanoseconds % TM_NANOSECONDS_PER_SECOND);
    while (nanosleep(&request, &request) != 0 && errno == EINTR) {
        /* Resume after a signal unless the caller stops on the next loop check. */
    }
}

bool tm_terminal_open(tm_terminal *terminal, tm_terminal_redirect_policy redirect_policy,
                      char *error, size_t error_size) {
    struct termios saved;
    struct termios raw;

    if (terminal == NULL) {
        set_error(error, error_size, "internal error: terminal must not be NULL");
        return false;
    }
    memset(terminal, 0, sizeof(*terminal));
    terminal->input_fd = STDIN_FILENO;
    terminal->output_fd = STDOUT_FILENO;

    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        if (redirect_policy == TM_TERMINAL_ALLOW_REDIRECTED) {
            return true;
        }
        if (!isatty(STDOUT_FILENO)) {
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
    if (tcgetattr(STDIN_FILENO, &saved) != 0) {
        set_error(error, error_size, "failed to read terminal settings: %s", strerror(errno));
        return false;
    }
    raw = saved;
    raw.c_iflag &= ~(tcflag_t)(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(tcflag_t)OPOST;
    raw.c_cflag |= (tcflag_t)CS8;
    raw.c_lflag &= ~(tcflag_t)(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
        set_error(error, error_size, "failed to switch the terminal to raw mode: %s",
                  strerror(errno));
        return false;
    }
    terminal->saved_termios = saved;
    terminal->termios_changed = true;
    terminal->interactive = true;
    return true;
}

void tm_terminal_close(tm_terminal *terminal) {
    if (terminal == NULL) {
        return;
    }
    if (terminal->termios_changed) {
        (void)tcsetattr(terminal->input_fd, TCSAFLUSH, &terminal->saved_termios);
        terminal->termios_changed = false;
    }
    terminal->interactive = false;
}

bool tm_terminal_size(tm_terminal *terminal, int *rows, int *cols, char *error, size_t error_size) {
    struct winsize window;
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
    memset(&window, 0, sizeof(window));
    if (ioctl(terminal->output_fd, TIOCGWINSZ, &window) != 0) {
        set_error(error, error_size, "failed to read the terminal size: %s", strerror(errno));
        return false;
    }
    row_count = (int)window.ws_row;
    column_count = (int)window.ws_col;
    if (row_count < 1 || column_count < 1) {
        set_error(error, error_size, "terminal reported an empty size (%dx%d)", column_count,
                  row_count);
        return false;
    }
    *rows = row_count;
    *cols = column_count;
    return true;
}

/* Return 1 for a byte, 0 when none is available, and -1 on an I/O error. */
static int read_byte(int file_descriptor, unsigned char *out) {
    for (;;) {
        ssize_t count = read(file_descriptor, out, 1U);

        if (count == 1) {
            return 1;
        }
        if (count == 0) {
            return 0;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return 0;
        }
        return -1;
    }
}

bool tm_terminal_read_key(tm_terminal *terminal, int *key, char *error, size_t error_size) {
    unsigned char byte = 0U;
    int status;

    if (terminal == NULL || key == NULL) {
        set_error(error, error_size, "internal error: terminal and key must not be NULL");
        return false;
    }
    *key = -1;
    if (!terminal->interactive) {
        return true;
    }
    status = read_byte(terminal->input_fd, &byte);
    if (status < 0) {
        set_error(error, error_size, "failed to read a key: %s", strerror(errno));
        return false;
    }
    if (status == 0) {
        return true;
    }
    if (byte == 0x1BU) {
        unsigned char second = 0U;

        status = read_byte(terminal->input_fd, &second);
        if (status < 0) {
            set_error(error, error_size, "failed to read a key: %s", strerror(errno));
            return false;
        }
        if (status > 0 && second == '[') {
            unsigned int count;

            /* Consume a complete CSI sequence (for example ESC [ 1 ; 5 P) and ignore it. */
            for (count = 0U; count < 32U; count += 1U) {
                unsigned char next = 0U;

                status = read_byte(terminal->input_fd, &next);
                if (status < 0) {
                    set_error(error, error_size, "failed to read a key: %s", strerror(errno));
                    return false;
                }
                if (status == 0 || (next >= 0x40U && next <= 0x7EU)) {
                    break;
                }
            }
            return true;
        }
        if (status > 0 && second == 'O') {
            unsigned char third = 0U;

            /* SS3 sequence (for example ESC O P for F1): ignore the final byte. */
            status = read_byte(terminal->input_fd, &third);
            if (status < 0) {
                set_error(error, error_size, "failed to read a key: %s", strerror(errno));
                return false;
            }
            return true;
        }
        *key = 27;
        return true;
    }
    *key = (int)byte;
    return true;
}

bool tm_terminal_write(tm_terminal *terminal, const char *data, size_t length, char *error,
                       size_t error_size) {
    size_t offset = 0U;

    if (terminal == NULL || (data == NULL && length > 0U)) {
        set_error(error, error_size, "internal error: terminal and data must not be NULL");
        return false;
    }
    while (offset < length) {
        ssize_t written = write(terminal->output_fd, data + offset, length - offset);

        if (written < 0) {
            if (errno == EINTR) {
                continue;
            }
            set_error(error, error_size, "failed to write to the terminal: %s", strerror(errno));
            return false;
        }
        if (written == 0) {
            set_error(error, error_size, "failed to write to the terminal: zero bytes written");
            return false;
        }
        offset += (size_t)written;
    }
    return true;
}
