#ifndef CMATRIX_RAIN_H
#define CMATRIX_RAIN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "cmatrix/glyphs.h"
#include "cmatrix/options.h"
#include "cmatrix/rng.h"

#define CM_RAIN_MAX_ROWS 1000
#define CM_RAIN_MAX_COLS 1000

/** Settings for a rain simulation. Rows and columns must be set by the caller. */
typedef struct {
    int rows;
    int cols;
    cm_color color;
    bool rainbow;
    double speed;
    int density;
    int trail_min;
    int trail_max;
    uint64_t seed;
    cm_glyphset glyphs;
} cm_rain_config;

/** Internal per-column state. Owned by cm_rain; callers should use cm_rain_cell_at(). */
typedef struct {
    int head;        /**< Row of the stream head; may be negative or below the screen. */
    int length;      /**< Trail length in rows, 1..rows. */
    int gap;         /**< Extra off-screen rows to travel before respawning. */
    double progress; /**< Fraction of the next row already travelled. */
    double velocity; /**< Rows per second. */
    int palette;     /**< Palette index used for this stream. */
    bool enabled;    /**< False for columns excluded by the density option. */
} cm_rain_column;

/**
 * Rain simulation state. columns and glyph_pool are allocated by cm_rain_init()
 * (or cm_rain_resize()) and freed by cm_rain_destroy(); do not free them directly.
 */
typedef struct {
    cm_rain_config config;
    cm_rng rng;
    int rows;
    int cols;
    cm_rain_column *columns;
    uint32_t *glyph_pool;
} cm_rain;

/** One visible glyph. age is 0 for the head; palette is 0..6. */
typedef struct {
    uint32_t glyph;
    int age;
    int length;
    int palette;
} cm_rain_cell;

/**
 * Validate config and build a rain state. On failure returns false, writes a
 * reason to error, and leaves rain safe to pass to cm_rain_destroy().
 */
bool cm_rain_init(cm_rain *rain, const cm_rain_config *config, char *error, size_t error_size);

/** Free all memory owned by rain and reset its pointers. Safe on zeroed/partial state. */
void cm_rain_destroy(cm_rain *rain);

/**
 * Change the screen dimensions, keeping the RNG stream and restarting streams at
 * the new size. On failure returns false, writes a reason to error, and keeps the
 * previous state intact.
 */
bool cm_rain_resize(cm_rain *rain, int rows, int cols, char *error, size_t error_size);

/**
 * Advance the simulation by seconds (values above 1 second are clamped to 1 second
 * and non-positive or NaN values are ignored) and shimmer a few trail glyphs.
 */
void cm_rain_update(cm_rain *rain, double seconds);

/** Read the glyph at (col, row). Returns false when that cell is empty or out of bounds. */
bool cm_rain_cell_at(const cm_rain *rain, int col, int row, cm_rain_cell *out);

#endif
