#ifndef TERMATRIX_OPTIONS_H
#define TERMATRIX_OPTIONS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "termatrix/glyphs.h"

#define TM_DEFAULT_FPS 30
#define TM_DEFAULT_DENSITY 100
#define TM_DEFAULT_SPEED 1.0
#define TM_MAX_SPEED 10.0
#define TM_MIN_SPEED 0.1
#define TM_MIN_FPS 1
#define TM_MAX_FPS 120
#define TM_MAX_TRAIL 1000
#define TM_MAX_FRAMES UINT64_C(1000000000)

/** Palette indexes match tm_palette_levels(). */
typedef enum {
    TM_COLOR_GREEN = 0,
    TM_COLOR_RED,
    TM_COLOR_BLUE,
    TM_COLOR_CYAN,
    TM_COLOR_MAGENTA,
    TM_COLOR_YELLOW,
    TM_COLOR_WHITE
} tm_color;

/** Parsed command-line options. Owns no heap memory. */
typedef struct {
    tm_color color;
    bool rainbow;
    bool bold;
    bool screensaver;
    double speed;
    int density;
    int trail_min;
    int trail_max;
    int fps;
    uint64_t seed;
    bool has_seed;
    unsigned long frames;
    tm_glyphset glyphs;
    bool help;
    bool version;
} tm_options;

/** Fill options with defaults (green, bold, ascii, 30 fps, speed 1.0, density 100). */
void tm_options_init(tm_options *options);

/**
 * Parse argv into an initialized options struct. Supports --name=value, --name value,
 * attached short values (-u2) and grouped flag-only short options (-rs). Returns false
 * and writes a user-facing reason to error on failure.
 */
bool tm_options_parse(tm_options *options, int argc, char *const argv[], char *error,
                      size_t error_size);

/** Print usage to stream (stdout in the program; any FILE in tests). */
void tm_options_print_help(FILE *stream, const char *program_name);

/** Print the program version to stream. */
void tm_options_print_version(FILE *stream);

/** Return the lowercase name for a color, or "green" for an invalid value. */
const char *tm_color_name(tm_color color);

/** Look up a color name (case-insensitive). */
bool tm_color_from_name(const char *name, tm_color *color);

#endif
