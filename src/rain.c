#include "cmatrix/rain.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cmatrix/palette.h"

#define CM_BASE_VELOCITY_MIN 6.0
#define CM_BASE_VELOCITY_MAX 14.0
#define CM_MAX_UPDATE_SECONDS 1.0
#define CM_SHIMMER_PERCENT 10U

static void set_error(char *error, size_t error_size, const char *format, ...) {
    va_list args;

    if (error == NULL || error_size == 0U) {
        return;
    }
    va_start(args, format);
    (void)vsnprintf(error, error_size, format, args);
    va_end(args);
}

static int positive_mod(int value, int modulus) {
    int result = value % modulus;

    return result < 0 ? result + modulus : result;
}

static void effective_trail_range(const cm_rain_config *config, int rows, int *minimum,
                                  int *maximum) {
    if (config->trail_min == 0) {
        int auto_minimum = rows / 4;

        if (auto_minimum < 4) {
            auto_minimum = 4;
        }
        if (auto_minimum > rows) {
            auto_minimum = rows;
        }
        *minimum = auto_minimum;
        *maximum = rows;
        return;
    }
    *minimum = config->trail_min;
    if (*minimum > rows) {
        *minimum = rows;
    }
    *maximum = config->trail_max;
    if (*maximum > rows) {
        *maximum = rows;
    }
    if (*maximum < *minimum) {
        *maximum = *minimum;
    }
}

static uint32_t random_glyph(cm_rain *rain) {
    uint32_t bound = (uint32_t)rain->config.glyphs.count;

    return rain->config.glyphs.items[cm_rng_range(&rain->rng, bound)];
}

static int column_gap_range(int rows) {
    int maximum_gap = rows / 3;

    return maximum_gap < 1 ? 1 : maximum_gap;
}

static void configure_column(cm_rain *rain, int column_index, bool initial) {
    cm_rain_column *column = &rain->columns[column_index];
    int minimum = 1;
    int maximum = 1;
    int glyph_index;
    int gap_maximum = column_gap_range(rain->rows);

    effective_trail_range(&rain->config, rain->rows, &minimum, &maximum);
    column->length = minimum + (int)cm_rng_range(&rain->rng, (uint32_t)(maximum - minimum + 1));
    for (glyph_index = 0; glyph_index < column->length; glyph_index += 1) {
        size_t pool_index = (size_t)column_index * (size_t)rain->rows + (size_t)glyph_index;

        rain->glyph_pool[pool_index] = random_glyph(rain);
    }
    column->gap = (int)cm_rng_range(&rain->rng, (uint32_t)(gap_maximum + 1));
    column->velocity = (CM_BASE_VELOCITY_MIN +
                        cm_rng_unit(&rain->rng) * (CM_BASE_VELOCITY_MAX - CM_BASE_VELOCITY_MIN)) *
                       rain->config.speed;
    column->palette = rain->config.rainbow
                          ? (int)cm_rng_range(&rain->rng, (uint32_t)CM_PALETTE_RAINBOW_COUNT)
                          : (int)rain->config.color;
    column->progress = 0.0;
    if (initial) {
        column->head = (int)cm_rng_range(&rain->rng, (uint32_t)rain->rows);
    } else {
        column->head = -column->length;
    }
}

static void disable_column(cm_rain_column *column) {
    memset(column, 0, sizeof(*column));
    column->length = 1;
    column->palette = (int)CM_COLOR_GREEN;
    column->enabled = false;
}

/* Allocate and initialise new state, then swap it in. On failure the old state is untouched. */
static bool build_state(cm_rain *rain, int rows, int cols, char *error, size_t error_size) {
    size_t column_count = (size_t)cols;
    size_t cell_count = (size_t)rows * (size_t)cols;
    cm_rain_column *columns = calloc(column_count, sizeof(*columns));
    uint32_t *glyph_pool;
    cm_rain next;
    cm_rain_column *old_columns = rain->columns;
    uint32_t *old_pool = rain->glyph_pool;
    int column_index;

    if (columns == NULL) {
        set_error(error, error_size, "out of memory: failed to allocate %zu rain columns",
                  column_count);
        return false;
    }
    glyph_pool = malloc(cell_count * sizeof(*glyph_pool));
    if (glyph_pool == NULL) {
        free(columns);
        set_error(error, error_size, "out of memory: failed to allocate %zu rain cells",
                  cell_count);
        return false;
    }

    next = *rain;
    next.rows = rows;
    next.cols = cols;
    next.columns = columns;
    next.glyph_pool = glyph_pool;
    for (column_index = 0; column_index < cols; column_index += 1) {
        bool enabled = cm_rng_range(&next.rng, 100U) < (uint32_t)next.config.density;

        if (enabled) {
            next.columns[column_index].enabled = true;
            configure_column(&next, column_index, true);
        } else {
            disable_column(&next.columns[column_index]);
        }
    }

    *rain = next;
    free(old_columns);
    free(old_pool);
    return true;
}

static bool validate_config(const cm_rain_config *config, char *error, size_t error_size) {
    if (config->rows < 1 || config->rows > CM_RAIN_MAX_ROWS) {
        set_error(error, error_size, "row count %d is outside the supported range 1..%d",
                  config->rows, CM_RAIN_MAX_ROWS);
        return false;
    }
    if (config->cols < 1 || config->cols > CM_RAIN_MAX_COLS) {
        set_error(error, error_size, "column count %d is outside the supported range 1..%d",
                  config->cols, CM_RAIN_MAX_COLS);
        return false;
    }
    if ((int)config->color < (int)CM_COLOR_GREEN || (int)config->color > (int)CM_COLOR_WHITE) {
        set_error(error, error_size, "invalid color index %d", (int)config->color);
        return false;
    }
    if (config->density < 1 || config->density > 100) {
        set_error(error, error_size, "density %d is outside the supported range 1..100",
                  config->density);
        return false;
    }
    if (!isfinite(config->speed) || config->speed < CM_MIN_SPEED || config->speed > CM_MAX_SPEED) {
        set_error(error, error_size, "speed is outside the supported range %.1f..%.0f",
                  CM_MIN_SPEED, CM_MAX_SPEED);
        return false;
    }
    if (config->glyphs.count < 1U || config->glyphs.count > CM_GLYPHS_MAX) {
        set_error(error, error_size, "glyph count %zu is outside the supported range 1..%d",
                  config->glyphs.count, CM_GLYPHS_MAX);
        return false;
    }
    if (config->trail_min == 0 && config->trail_max == 0) {
        return true;
    }
    if (config->trail_min == 0 || config->trail_max == 0 || config->trail_min < 1 ||
        config->trail_max > CM_MAX_TRAIL || config->trail_min > config->trail_max) {
        set_error(error, error_size, "invalid trail range %d..%d (expected 1..%d with min <= max)",
                  config->trail_min, config->trail_max, CM_MAX_TRAIL);
        return false;
    }
    return true;
}

bool cm_rain_init(cm_rain *rain, const cm_rain_config *config, char *error, size_t error_size) {
    if (rain == NULL || config == NULL) {
        set_error(error, error_size, "internal error: rain and config must not be NULL");
        return false;
    }
    memset(rain, 0, sizeof(*rain));
    if (!validate_config(config, error, error_size)) {
        return false;
    }
    rain->config = *config;
    cm_rng_seed(&rain->rng, config->seed);
    return build_state(rain, config->rows, config->cols, error, error_size);
}

void cm_rain_destroy(cm_rain *rain) {
    if (rain == NULL) {
        return;
    }
    free(rain->columns);
    free(rain->glyph_pool);
    rain->columns = NULL;
    rain->glyph_pool = NULL;
    rain->rows = 0;
    rain->cols = 0;
}

bool cm_rain_resize(cm_rain *rain, int rows, int cols, char *error, size_t error_size) {
    if (rain == NULL || rain->columns == NULL) {
        set_error(error, error_size, "internal error: rain is not initialised");
        return false;
    }
    if (rows < 1 || rows > CM_RAIN_MAX_ROWS || cols < 1 || cols > CM_RAIN_MAX_COLS) {
        set_error(error, error_size,
                  "terminal size %dx%d is outside the supported range 1x1..%dx%d", cols, rows,
                  CM_RAIN_MAX_COLS, CM_RAIN_MAX_ROWS);
        return false;
    }
    if (rows == rain->rows && cols == rain->cols) {
        return true;
    }
    return build_state(rain, rows, cols, error, error_size);
}

static void respawn_column(cm_rain *rain, int column_index) {
    configure_column(rain, column_index, false);
    rain->columns[column_index].enabled = true;
}

static void advance_column(cm_rain *rain, int column_index) {
    cm_rain_column *column = &rain->columns[column_index];
    int last_visible_head = rain->rows + column->length - 1 + column->gap;

    if (column->head >= last_visible_head) {
        respawn_column(rain, column_index);
        return;
    }
    column->head += 1;
    rain->glyph_pool[(size_t)column_index * (size_t)rain->rows +
                     (size_t)positive_mod(column->head, column->length)] = random_glyph(rain);
}

static void shimmer_column(cm_rain *rain, int column_index) {
    cm_rain_column *column = &rain->columns[column_index];
    int offset;
    int row;

    if (column->length <= 1 || cm_rng_range(&rain->rng, 100U) >= CM_SHIMMER_PERCENT) {
        return;
    }
    offset = 1 + (int)cm_rng_range(&rain->rng, (uint32_t)(column->length - 1));
    row = column->head - offset;
    if (row < 0 || row >= rain->rows) {
        return;
    }
    rain->glyph_pool[(size_t)column_index * (size_t)rain->rows +
                     (size_t)positive_mod(row, column->length)] = random_glyph(rain);
}

void cm_rain_update(cm_rain *rain, double seconds) {
    int column_index;

    if (rain == NULL || rain->columns == NULL || !(seconds > 0.0)) {
        return;
    }
    if (seconds > CM_MAX_UPDATE_SECONDS) {
        seconds = CM_MAX_UPDATE_SECONDS;
    }
    for (column_index = 0; column_index < rain->cols; column_index += 1) {
        cm_rain_column *column = &rain->columns[column_index];

        if (!column->enabled) {
            continue;
        }
        column->progress += column->velocity * seconds;
        while (column->progress >= 1.0) {
            column->progress -= 1.0;
            advance_column(rain, column_index);
        }
        shimmer_column(rain, column_index);
    }
}

bool cm_rain_cell_at(const cm_rain *rain, int col, int row, cm_rain_cell *out) {
    const cm_rain_column *column;
    int age;

    if (rain == NULL || rain->columns == NULL || out == NULL || col < 0 || col >= rain->cols ||
        row < 0 || row >= rain->rows) {
        return false;
    }
    column = &rain->columns[col];
    if (!column->enabled) {
        return false;
    }
    age = column->head - row;
    if (age < 0 || age >= column->length) {
        return false;
    }
    out->glyph = rain->glyph_pool[(size_t)col * (size_t)rain->rows +
                                  (size_t)positive_mod(row, column->length)];
    out->age = age;
    out->length = column->length;
    out->palette = column->palette;
    return true;
}
