#ifndef TERMATRIX_RAIN_H
#define TERMATRIX_RAIN_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "termatrix/glyphs.h"
#include "termatrix/options.h"
#include "termatrix/rng.h"

#define TM_RAIN_MAX_ROWS 1000
#define TM_RAIN_MAX_COLS 1000

/** Settings for a rain simulation. Rows and columns must be set by the caller. */
typedef struct {
    int rows;
    int cols;
    tm_color color;
    bool rainbow;
    double speed;
    int density;
    int trail_min;
    int trail_max;
    uint64_t seed;
    tm_glyphset glyphs;
} tm_rain_config;

/** Internal per-column state. Owned by tm_rain; callers should use tm_rain_cell_at(). */
typedef struct {
    int head;        /**< Row of the stream head; may be negative or below the screen. */
    int length;      /**< Trail length in rows, 1..rows. */
    int gap;         /**< Extra off-screen rows to travel before respawning. */
    double progress; /**< Fraction of the next row already travelled. */
    double velocity; /**< Rows per second. */
    int palette;     /**< Palette index used for this stream. */
    bool enabled;    /**< False for columns excluded by the density option. */
} tm_rain_column;

/**
 * Rain simulation state. columns and glyph_pool are allocated by tm_rain_init()
 * (or tm_rain_resize()) and freed by tm_rain_destroy(); do not free them directly.
 */
typedef struct {
    tm_rain_config config;
    tm_rng rng;
    int rows;
    int cols;
    tm_rain_column *columns;
    uint32_t *glyph_pool;
} tm_rain;

/** One visible glyph. age is 0 for the head; palette is 0..6. */
typedef struct {
    uint32_t glyph;
    int age;
    int length;
    int palette;
} tm_rain_cell;

/**
 * Validate config and build a rain state. On failure returns false, writes a
 * reason to error, and leaves rain safe to pass to tm_rain_destroy().
 */
bool tm_rain_init(tm_rain *rain, const tm_rain_config *config, char *error, size_t error_size);

/** Free all memory owned by rain and reset its pointers. Safe on zeroed/partial state. */
void tm_rain_destroy(tm_rain *rain);

/**
 * Change the screen dimensions, keeping the RNG stream and restarting streams at
 * the new size. On failure returns false, writes a reason to error, and keeps the
 * previous state intact.
 */
bool tm_rain_resize(tm_rain *rain, int rows, int cols, char *error, size_t error_size);

/**
 * Advance the simulation by seconds (values above 1 second are clamped to 1 second
 * and non-positive or NaN values are ignored) and shimmer a few trail glyphs.
 */
void tm_rain_update(tm_rain *rain, double seconds);

/** Read the glyph at (col, row). Returns false when that cell is empty or out of bounds. */
bool tm_rain_cell_at(const tm_rain *rain, int col, int row, tm_rain_cell *out);

#endif
