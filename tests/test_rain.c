#include "cmatrix/rain.h"

#include <math.h>
#include <string.h>

#include "cmatrix/palette.h"
#include "test_support.h"

static void make_config(cm_rain_config *config, int rows, int cols, uint64_t seed) {
    char error[128] = "";

    memset(config, 0, sizeof(*config));
    config->rows = rows;
    config->cols = cols;
    config->color = CM_COLOR_GREEN;
    config->rainbow = false;
    config->speed = 1.0;
    config->density = 100;
    config->trail_min = 0;
    config->trail_max = 0;
    config->seed = seed;
    REQUIRE(cm_glyphset_from_spec("01", &config->glyphs, error, sizeof(error)));
}

static bool set_contains(const cm_glyphset *set, uint32_t glyph) {
    size_t index;

    for (index = 0U; index < set->count; index += 1U) {
        if (set->items[index] == glyph) {
            return true;
        }
    }
    return false;
}

static bool cells_are_valid(const cm_rain *rain) {
    int row;
    int col;

    for (row = 0; row < rain->rows; row += 1) {
        for (col = 0; col < rain->cols; col += 1) {
            cm_rain_cell cell;
            bool visible = cm_rain_cell_at(rain, col, row, &cell);

            if (!visible) {
                continue;
            }
            if (!set_contains(&rain->config.glyphs, cell.glyph)) {
                return false;
            }
            if (cell.age < 0 || cell.age >= cell.length || cell.length < 1 ||
                cell.length > rain->rows) {
                return false;
            }
            if (cell.palette < 0 || cell.palette >= CM_PALETTE_COUNT) {
                return false;
            }
        }
    }
    return true;
}

static int count_visible(const cm_rain *rain) {
    int row;
    int col;
    int visible_count = 0;

    for (row = 0; row < rain->rows; row += 1) {
        for (col = 0; col < rain->cols; col += 1) {
            cm_rain_cell cell;

            if (cm_rain_cell_at(rain, col, row, &cell)) {
                visible_count += 1;
            }
        }
    }
    return visible_count;
}

static void visible_cell_stats(const cm_rain *rain, int *heads, int *trail_cells,
                               bool seen_palette[7]) {
    int row;
    int col;
    size_t index;

    *heads = 0;
    *trail_cells = 0;
    for (index = 0U; index < 7U; index += 1U) {
        seen_palette[index] = false;
    }
    for (row = 0; row < rain->rows; row += 1) {
        for (col = 0; col < rain->cols; col += 1) {
            cm_rain_cell cell;

            if (!cm_rain_cell_at(rain, col, row, &cell)) {
                continue;
            }
            seen_palette[cell.palette] = true;
            if (cell.age == 0) {
                *heads += 1;
            } else {
                *trail_cells += 1;
            }
        }
    }
}

static bool states_equal(const cm_rain *left, const cm_rain *right) {
    int col;

    if (left->rows != right->rows || left->cols != right->cols ||
        left->rng.state != right->rng.state) {
        return false;
    }
    for (col = 0; col < left->cols; col += 1) {
        const cm_rain_column *a = &left->columns[col];
        const cm_rain_column *b = &right->columns[col];
        int glyph_index;

        if (a->head != b->head || a->length != b->length || a->gap != b->gap ||
            a->progress != b->progress || a->velocity != b->velocity || a->palette != b->palette ||
            a->enabled != b->enabled) {
            return false;
        }
        for (glyph_index = 0; glyph_index < a->length; glyph_index += 1) {
            if (left->glyph_pool[(size_t)col * (size_t)left->rows + (size_t)glyph_index] !=
                right->glyph_pool[(size_t)col * (size_t)right->rows + (size_t)glyph_index]) {
                return false;
            }
        }
    }
    return true;
}

static void expect_invalid_config(cm_rain_config *config, const char *needle) {
    cm_rain rain;
    char error[256] = "";

    CHECK(!cm_rain_init(&rain, config, error, sizeof(error)));
    CHECK(strstr(error, needle) != NULL);
    CHECK(rain.columns == NULL);
    CHECK(rain.glyph_pool == NULL);
    cm_rain_destroy(&rain);
}

static void test_config_validation(void) {
    cm_rain_config config;
    cm_rain rain;
    char error[256] = "";

    memset(&config, 0, sizeof(config));
    CHECK(!cm_rain_init(NULL, &config, error, sizeof(error)));
    CHECK(strstr(error, "must not be NULL") != NULL);
    error[0] = '\0';
    CHECK(!cm_rain_init(&rain, NULL, error, sizeof(error)));
    CHECK(strstr(error, "must not be NULL") != NULL);

    make_config(&config, 0, 80, 1U);
    expect_invalid_config(&config, "row count");
    make_config(&config, -1, 80, 1U);
    expect_invalid_config(&config, "row count");
    make_config(&config, 1001, 80, 1U);
    expect_invalid_config(&config, "row count");
    make_config(&config, 24, 0, 1U);
    expect_invalid_config(&config, "column count");
    make_config(&config, 24, 1001, 1U);
    expect_invalid_config(&config, "column count");
    make_config(&config, 24, 80, 1U);
    config.density = 0;
    expect_invalid_config(&config, "density");
    make_config(&config, 24, 80, 1U);
    config.density = 101;
    expect_invalid_config(&config, "density");
    make_config(&config, 24, 80, 1U);
    config.speed = 0.0;
    expect_invalid_config(&config, "speed");
    make_config(&config, 24, 80, 1U);
    config.speed = 10.01;
    expect_invalid_config(&config, "speed");
    make_config(&config, 24, 80, 1U);
    config.speed = NAN;
    expect_invalid_config(&config, "speed");
    make_config(&config, 24, 80, 1U);
    config.speed = INFINITY;
    expect_invalid_config(&config, "speed");
    make_config(&config, 24, 80, 1U);
    config.color = (cm_color)99;
    expect_invalid_config(&config, "color index");
    make_config(&config, 24, 80, 1U);
    config.glyphs.count = 0U;
    expect_invalid_config(&config, "glyph count");
    make_config(&config, 24, 80, 1U);
    config.glyphs.count = CM_GLYPHS_MAX + 1U;
    expect_invalid_config(&config, "glyph count");
    make_config(&config, 24, 80, 1U);
    config.trail_min = 0;
    config.trail_max = 5;
    expect_invalid_config(&config, "trail range");
    make_config(&config, 24, 80, 1U);
    config.trail_min = 5;
    config.trail_max = 0;
    expect_invalid_config(&config, "trail range");
    make_config(&config, 24, 80, 1U);
    config.trail_min = 6;
    config.trail_max = 5;
    expect_invalid_config(&config, "trail range");
    make_config(&config, 24, 80, 1U);
    config.trail_min = 1;
    config.trail_max = 1001;
    expect_invalid_config(&config, "trail range");
}

static void test_init_and_access(void) {
    cm_rain_config config;
    cm_rain rain;
    cm_rain_cell cell;
    char error[256] = "";
    bool seen_palette[7];
    int heads = 0;
    int trail_cells = 0;
    int col;

    make_config(&config, 24, 80, 42U);
    REQUIRE(cm_rain_init(&rain, &config, error, sizeof(error)));
    CHECK(error[0] == '\0');
    CHECK(rain.rows == 24);
    CHECK(rain.cols == 80);
    CHECK(cells_are_valid(&rain));

    visible_cell_stats(&rain, &heads, &trail_cells, seen_palette);
    CHECK(heads == 80);
    CHECK(trail_cells > 0);
    CHECK(seen_palette[CM_COLOR_GREEN]);
    for (col = 0; col < 80; col += 1) {
        const cm_rain_column *column = &rain.columns[col];

        CHECK(column->enabled);
        CHECK(column->head >= 0 && column->head < 24);
        CHECK(column->length >= 6 && column->length <= 24);
        CHECK(column->velocity >= 6.0 && column->velocity <= 14.0);
        CHECK(column->palette == (int)CM_COLOR_GREEN);
        CHECK(cm_rain_cell_at(&rain, col, column->head, &cell));
        CHECK(cell.age == 0);
        CHECK(cell.length == column->length);
    }
    CHECK(!cm_rain_cell_at(&rain, 0, 0, NULL));
    CHECK(!cm_rain_cell_at(NULL, 0, 0, &cell));
    CHECK(!cm_rain_cell_at(&rain, -1, 0, &cell));
    CHECK(!cm_rain_cell_at(&rain, 80, 0, &cell));
    CHECK(!cm_rain_cell_at(&rain, 0, -1, &cell));
    CHECK(!cm_rain_cell_at(&rain, 0, 24, &cell));

    cm_rain_update(&rain, 0.5);
    CHECK(cells_are_valid(&rain));
    CHECK(count_visible(&rain) > 0);
    cm_rain_destroy(&rain);
    CHECK(rain.columns == NULL);
    CHECK(rain.glyph_pool == NULL);
    cm_rain_destroy(&rain);
    cm_rain_destroy(NULL);
}

static void test_density_and_rainbow(void) {
    cm_rain_config config;
    cm_rain rain;
    char error[256] = "";
    int enabled = 0;
    int col;
    bool seen_palette[7];
    int heads = 0;
    int trail_cells = 0;

    make_config(&config, 30, 200, 7U);
    config.density = 10;
    REQUIRE(cm_rain_init(&rain, &config, error, sizeof(error)));
    for (col = 0; col < rain.cols; col += 1) {
        if (rain.columns[col].enabled) {
            enabled += 1;
        }
    }
    CHECK(enabled > 0);
    CHECK(enabled < 100);
    CHECK(cells_are_valid(&rain));
    cm_rain_destroy(&rain);

    make_config(&config, 30, 200, 99U);
    config.rainbow = true;
    REQUIRE(cm_rain_init(&rain, &config, error, sizeof(error)));
    visible_cell_stats(&rain, &heads, &trail_cells, seen_palette);
    {
        int palette_count = 0;
        size_t index;

        for (index = 0U; index < 6U; index += 1U) {
            if (seen_palette[index]) {
                palette_count += 1;
            }
        }
        CHECK(palette_count >= 2);
    }
    for (col = 0; col < rain.cols; col += 1) {
        CHECK(rain.columns[col].palette >= 0);
        CHECK(rain.columns[col].palette < CM_PALETTE_RAINBOW_COUNT);
    }
    CHECK(cells_are_valid(&rain));
    cm_rain_destroy(&rain);

    make_config(&config, 30, 50, 5U);
    config.color = CM_COLOR_BLUE;
    REQUIRE(cm_rain_init(&rain, &config, error, sizeof(error)));
    visible_cell_stats(&rain, &heads, &trail_cells, seen_palette);
    CHECK(seen_palette[CM_COLOR_BLUE]);
    CHECK(!seen_palette[CM_COLOR_GREEN]);
    cm_rain_destroy(&rain);
}

static void test_determinism_and_update(void) {
    cm_rain_config config;
    cm_rain first;
    cm_rain second;
    cm_rain different;
    char error[256] = "";
    int frame;

    make_config(&config, 30, 60, 123U);
    config.trail_min = 4;
    config.trail_max = 20;
    REQUIRE(cm_rain_init(&first, &config, error, sizeof(error)));
    REQUIRE(cm_rain_init(&second, &config, error, sizeof(error)));
    CHECK(states_equal(&first, &second));

    config.seed = 124U;
    REQUIRE(cm_rain_init(&different, &config, error, sizeof(error)));
    CHECK(!states_equal(&first, &different));

    for (frame = 0; frame < 120; frame += 1) {
        cm_rain_update(&first, 1.0 / 30.0);
        cm_rain_update(&second, 1.0 / 30.0);
        cm_rain_update(&different, 1.0 / 30.0);
        CHECK(states_equal(&first, &second));
    }
    CHECK(!states_equal(&first, &different));
    CHECK(cells_are_valid(&first));
    CHECK(count_visible(&first) > 0);

    {
        double before_progress = first.columns[0].progress;

        cm_rain_update(&first, 0.0);
        cm_rain_update(&first, -1.0);
        cm_rain_update(&first, NAN);
        CHECK(first.columns[0].progress == before_progress);
    }

    cm_rain_update(&first, 1.0e9);
    CHECK(cells_are_valid(&first));

    cm_rain_destroy(&first);
    cm_rain_destroy(&second);
    cm_rain_destroy(&different);
}

static void test_head_moves_one_row(void) {
    cm_rain_config config;
    cm_rain rain;
    char error[256] = "";
    cm_rain_column *column;
    int old_head;
    int old_length;
    double seconds;

    make_config(&config, 20, 1, 5U);
    REQUIRE(cm_rain_init(&rain, &config, error, sizeof(error)));
    column = &rain.columns[0];
    old_head = column->head;
    old_length = column->length;
    REQUIRE(old_head < rain.rows);
    seconds = (1.0 - column->progress + 0.25) / column->velocity;
    REQUIRE(seconds > 0.0 && seconds <= 1.0);
    cm_rain_update(&rain, seconds);
    CHECK(column->head == old_head + 1);
    CHECK(column->progress > 0.24 && column->progress < 0.26);
    CHECK(column->length == old_length);
    if (old_head + 1 < rain.rows) {
        cm_rain_cell cell;

        CHECK(cm_rain_cell_at(&rain, 0, old_head + 1, &cell));
        CHECK(cell.age == 0);
    }
    cm_rain_destroy(&rain);
}

static void test_respawn(void) {
    cm_rain_config config;
    cm_rain rain;
    char error[256] = "";
    bool saw_negative_head = false;
    int step;

    make_config(&config, 5, 1, 11U);
    config.trail_min = 1;
    config.trail_max = 1;
    REQUIRE(cm_rain_init(&rain, &config, error, sizeof(error)));
    for (step = 0; step < 400; step += 1) {
        cm_rain_update(&rain, 0.02);
        CHECK(cells_are_valid(&rain));
        if (rain.columns[0].head < 0) {
            saw_negative_head = true;
        }
    }
    CHECK(saw_negative_head);
    cm_rain_destroy(&rain);
}

static void test_resize(void) {
    cm_rain_config config;
    cm_rain rain;
    char error[256] = "";
    cm_rain_column *columns_before;

    memset(&rain, 0, sizeof(rain));
    CHECK(!cm_rain_resize(&rain, 10, 10, error, sizeof(error)));
    CHECK(strstr(error, "not initialised") != NULL);
    CHECK(!cm_rain_resize(NULL, 10, 10, error, sizeof(error)));

    make_config(&config, 24, 80, 9U);
    REQUIRE(cm_rain_init(&rain, &config, error, sizeof(error)));
    cm_rain_update(&rain, 0.25);
    REQUIRE(cm_rain_resize(&rain, 12, 30, error, sizeof(error)));
    CHECK(rain.rows == 12);
    CHECK(rain.cols == 30);
    CHECK(cells_are_valid(&rain));
    CHECK(count_visible(&rain) > 0);
    columns_before = rain.columns;
    CHECK(cm_rain_resize(&rain, 12, 30, error, sizeof(error)));
    CHECK(rain.columns == columns_before);

    REQUIRE(cm_rain_resize(&rain, 3, 2, error, sizeof(error)));
    CHECK(cells_are_valid(&rain));
    REQUIRE(cm_rain_resize(&rain, 50, 4, error, sizeof(error)));
    CHECK(cells_are_valid(&rain));
    CHECK(count_visible(&rain) > 0);

    error[0] = '\0';
    CHECK(!cm_rain_resize(&rain, 0, 2, error, sizeof(error)));
    CHECK(strstr(error, "outside the supported range") != NULL);
    error[0] = '\0';
    CHECK(!cm_rain_resize(&rain, 50, 1001, error, sizeof(error)));
    CHECK(strstr(error, "outside the supported range") != NULL);
    error[0] = '\0';
    CHECK(!cm_rain_resize(&rain, 1001, 2, error, sizeof(error)));
    CHECK(rain.rows == 50);
    CHECK(rain.cols == 4);
    CHECK(cells_are_valid(&rain));
    cm_rain_destroy(&rain);
}

static void test_extreme_sizes(void) {
    static const int SIZES[][2] = {{1, 1}, {1, 5}, {5, 1}, {1, 1000}, {1000, 1}, {1000, 1000}};
    size_t index;

    for (index = 0U; index < sizeof(SIZES) / sizeof(SIZES[0]); index += 1U) {
        cm_rain_config config;
        cm_rain rain;
        char error[256] = "";

        make_config(&config, SIZES[index][0], SIZES[index][1], 3U + (uint64_t)index);
        REQUIRE(cm_rain_init(&rain, &config, error, sizeof(error)));
        CHECK(cells_are_valid(&rain));
        CHECK(count_visible(&rain) > 0);
        cm_rain_update(&rain, 0.25);
        CHECK(cells_are_valid(&rain));
        cm_rain_destroy(&rain);
    }
}

int main(void) {
    test_config_validation();
    test_init_and_access();
    test_density_and_rainbow();
    test_determinism_and_update();
    test_head_moves_one_row();
    test_respawn();
    test_resize();
    test_extreme_sizes();
    return test_summary("rain");
}
