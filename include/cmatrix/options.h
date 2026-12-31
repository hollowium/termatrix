#ifndef CMATRIX_OPTIONS_H
#define CMATRIX_OPTIONS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "cmatrix/glyphs.h"

#define CM_DEFAULT_FPS 30
#define CM_DEFAULT_DENSITY 100
#define CM_DEFAULT_SPEED 1.0
#define CM_MAX_SPEED 10.0
#define CM_MIN_SPEED 0.1
#define CM_MIN_FPS 1
#define CM_MAX_FPS 120
#define CM_MAX_TRAIL 1000
#define CM_MAX_FRAMES UINT64_C(1000000000)

/** Palette indexes match cm_palette_levels(). */
typedef enum {
    CM_COLOR_GREEN = 0,
    CM_COLOR_RED,
    CM_COLOR_BLUE,
    CM_COLOR_CYAN,
    CM_COLOR_MAGENTA,
    CM_COLOR_YELLOW,
    CM_COLOR_WHITE
} cm_color;

/** Parsed command-line options. Owns no heap memory. */
typedef struct {
    cm_color color;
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
    cm_glyphset glyphs;
    bool help;
    bool version;
} cm_options;

/** Fill options with defaults (green, bold, ascii, 30 fps, speed 1.0, density 100). */
void cm_options_init(cm_options *options);

/**
 * Parse argv into an initialized options struct. Supports --name=value, --name value,
 * attached short values (-u2) and grouped flag-only short options (-rs). Returns false
 * and writes a user-facing reason to error on failure.
 */
bool cm_options_parse(cm_options *options, int argc, char *const argv[], char *error,
                      size_t error_size);

/** Print usage to stream (stdout in the program; any FILE in tests). */
void cm_options_print_help(FILE *stream, const char *program_name);

/** Print the program version to stream. */
void cm_options_print_version(FILE *stream);

/** Return the lowercase name for a color, or "green" for an invalid value. */
const char *cm_color_name(cm_color color);

/** Look up a color name (case-insensitive). */
bool cm_color_from_name(const char *name, cm_color *color);

#endif
