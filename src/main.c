#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "termatrix/options.h"
#include "termatrix/rain.h"
#include "termatrix/render.h"
#include "termatrix/terminal.h"

#define EXIT_OK 0
#define EXIT_RUNTIME 1
#define EXIT_USAGE 2

#define KEY_ESCAPE 27
#define KEY_CTRL_C 3
#define PAUSE_SLEEP_NS UINT64_C(20000000)
#define MAX_FRAME_SECONDS 0.25
#define NANOSECONDS_PER_SECOND 1000000000.0

static const char ENTER_INTERACTIVE[] = "\x1b[?1049h\x1b[?25l\x1b[2J\x1b[H";
static const char ENTER_REDIRECTED[] = "\x1b[2J\x1b[H";
static const char LEAVE_INTERACTIVE[] = "\x1b[0m\x1b[?25h\x1b[?1049l";
static const char LEAVE_REDIRECTED[] = "\x1b[0m\n";

static void set_error(char *error, size_t error_size, const char *message) {
    if (error == NULL || error_size == 0U) {
        return;
    }
    (void)snprintf(error, error_size, "%s", message);
}

static void report_error(const char *message) {
    fprintf(stderr, "termatrix: error: %s\n",
            (message != NULL && message[0] != '\0') ? message : "unknown failure");
}

static int run_finite(tm_terminal *terminal, const tm_options *options, tm_rain *rain,
                      tm_renderer *renderer, char *error, size_t error_size) {
    double frame_seconds = 1.0 / (double)options->fps;
    unsigned long frame;

    for (frame = 0UL; frame < options->frames; frame += 1UL) {
        if (tm_platform_stop_requested()) {
            return EXIT_OK;
        }
        tm_rain_update(rain, frame_seconds);
        if (!tm_render_frame(renderer, rain, options->bold, error, error_size)) {
            return EXIT_RUNTIME;
        }
        if (!tm_terminal_write(terminal, renderer->buffer.data, renderer->buffer.length, error,
                               error_size)) {
            return EXIT_RUNTIME;
        }
    }
    return EXIT_OK;
}

static bool is_quit_key(int key) {
    return key == 'q' || key == 'Q' || key == KEY_ESCAPE || key == KEY_CTRL_C;
}

static bool is_pause_key(int key) {
    return key == 'p' || key == 'P' || key == ' ';
}

/* Returns false when a key could not be read; *quit is set when the loop should stop. */
static bool handle_keys(tm_terminal *terminal, const tm_options *options, bool *paused, bool *quit,
                        char *error, size_t error_size) {
    for (;;) {
        int key = -1;

        if (!tm_terminal_read_key(terminal, &key, error, error_size)) {
            return false;
        }
        if (key < 0) {
            return true;
        }
        if (is_quit_key(key)) {
            *quit = true;
            return true;
        }
        if (options->screensaver) {
            *quit = true;
            return true;
        }
        if (is_pause_key(key)) {
            *paused = !*paused;
        }
    }
}

static int run_interactive(tm_terminal *terminal, const tm_options *options, tm_rain *rain,
                           tm_renderer *renderer, char *error, size_t error_size) {
    uint64_t period_ns = (uint64_t)(NANOSECONDS_PER_SECOND / (double)options->fps + 0.5);
    uint64_t next_frame = tm_platform_ticks_ns();
    uint64_t last_tick = next_frame;
    unsigned long frames_rendered = 0UL;
    bool paused = false;

    for (;;) {
        bool quit = false;
        int rows = 0;
        int cols = 0;
        uint64_t now;
        uint64_t after_frame;
        double elapsed;

        if (tm_platform_stop_requested()) {
            return EXIT_OK;
        }
        if (!handle_keys(terminal, options, &paused, &quit, error, error_size)) {
            return EXIT_RUNTIME;
        }
        if (quit || tm_platform_stop_requested()) {
            return EXIT_OK;
        }
        if (paused) {
            tm_platform_sleep_ns(PAUSE_SLEEP_NS);
            last_tick = tm_platform_ticks_ns();
            next_frame = last_tick;
            continue;
        }
        if (!tm_terminal_size(terminal, &rows, &cols, error, error_size)) {
            return EXIT_RUNTIME;
        }
        if (rows != rain->rows || cols != rain->cols) {
            if (!tm_rain_resize(rain, rows, cols, error, error_size)) {
                return EXIT_RUNTIME;
            }
            if (!tm_terminal_write(terminal, "\x1b[2J", 4U, error, error_size)) {
                return EXIT_RUNTIME;
            }
        }
        now = tm_platform_ticks_ns();
        elapsed = now > last_tick ? (double)(now - last_tick) / NANOSECONDS_PER_SECOND : 0.0;
        last_tick = now;
        if (elapsed > MAX_FRAME_SECONDS) {
            elapsed = MAX_FRAME_SECONDS;
        }
        tm_rain_update(rain, elapsed);
        if (!tm_render_frame(renderer, rain, options->bold, error, error_size)) {
            return EXIT_RUNTIME;
        }
        if (!tm_terminal_write(terminal, renderer->buffer.data, renderer->buffer.length, error,
                               error_size)) {
            return EXIT_RUNTIME;
        }
        frames_rendered += 1UL;
        if (options->frames > 0UL && frames_rendered >= options->frames) {
            return EXIT_OK;
        }
        next_frame += period_ns;
        after_frame = tm_platform_ticks_ns();
        if (next_frame > after_frame) {
            tm_platform_sleep_ns(next_frame - after_frame);
        } else {
            next_frame = after_frame;
        }
    }
}

static int run(const tm_options *options) {
    char error[256] = "";
    char leave_error[256] = "";
    tm_terminal terminal;
    tm_rain rain;
    tm_renderer renderer;
    tm_rain_config config;
    tm_terminal_redirect_policy redirect_policy;
    const char *enter_sequence;
    const char *leave_sequence;
    bool rain_ready = false;
    bool leave_pending = false;
    int exit_code = EXIT_OK;
    int rows = 0;
    int cols = 0;

    memset(&terminal, 0, sizeof(terminal));
    memset(&rain, 0, sizeof(rain));
    tm_renderer_init(&renderer);

    if (!tm_platform_install_signal_handlers(error, sizeof(error))) {
        report_error(error);
        return EXIT_RUNTIME;
    }
    redirect_policy =
        options->frames > 0UL ? TM_TERMINAL_ALLOW_REDIRECTED : TM_TERMINAL_INTERACTIVE_ONLY;
    if (!tm_terminal_open(&terminal, redirect_policy, error, sizeof(error))) {
        report_error(error);
        return EXIT_RUNTIME;
    }
    enter_sequence = terminal.interactive ? ENTER_INTERACTIVE : ENTER_REDIRECTED;
    leave_sequence = terminal.interactive ? LEAVE_INTERACTIVE : LEAVE_REDIRECTED;

    if (!tm_terminal_size(&terminal, &rows, &cols, error, sizeof(error))) {
        exit_code = EXIT_RUNTIME;
        goto cleanup;
    }
    memset(&config, 0, sizeof(config));
    config.rows = rows;
    config.cols = cols;
    config.color = options->color;
    config.rainbow = options->rainbow;
    config.speed = options->speed;
    config.density = options->density;
    config.trail_min = options->trail_min;
    config.trail_max = options->trail_max;
    config.seed = options->has_seed ? options->seed : tm_platform_random_seed();
    config.glyphs = options->glyphs;
    if (!tm_rain_init(&rain, &config, error, sizeof(error))) {
        exit_code = EXIT_RUNTIME;
        goto cleanup;
    }
    rain_ready = true;

    leave_pending = true;
    if (!tm_terminal_write(&terminal, enter_sequence, strlen(enter_sequence), error,
                           sizeof(error))) {
        exit_code = EXIT_RUNTIME;
        goto cleanup;
    }
    if (terminal.interactive) {
        exit_code = run_interactive(&terminal, options, &rain, &renderer, error, sizeof(error));
    } else {
        exit_code = run_finite(&terminal, options, &rain, &renderer, error, sizeof(error));
    }

cleanup:
    if (leave_pending) {
        if (!tm_terminal_write(&terminal, leave_sequence, strlen(leave_sequence), leave_error,
                               sizeof(leave_error)) &&
            exit_code == EXIT_OK) {
            exit_code = EXIT_RUNTIME;
            set_error(error, sizeof(error), leave_error);
        }
    }
    tm_terminal_close(&terminal);
    if (rain_ready) {
        tm_rain_destroy(&rain);
    }
    tm_renderer_destroy(&renderer);
    if (exit_code != EXIT_OK) {
        report_error(error);
    }
    return exit_code;
}

int main(int argc, char *argv[]) {
    tm_options options;
    char error[256] = "";
    const char *name = "termatrix";

    if (argc > 0 && argv[0] != NULL && argv[0][0] != '\0') {
        name = argv[0];
    }
    tm_options_init(&options);
    if (!tm_options_parse(&options, argc, argv, error, sizeof(error))) {
        fprintf(stderr, "termatrix: error: %s\nTry '%s --help' for usage.\n", error, name);
        return EXIT_USAGE;
    }
    if (options.help) {
        tm_options_print_help(stdout, name);
        return EXIT_OK;
    }
    if (options.version) {
        tm_options_print_version(stdout);
        return EXIT_OK;
    }
    return run(&options);
}
