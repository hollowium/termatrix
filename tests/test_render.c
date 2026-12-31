#include "cmatrix/render.h"

#include <stdio.h>
#include <string.h>

#include "cmatrix/glyphs.h"
#include "cmatrix/palette.h"
#include "test_support.h"

typedef struct {
    int heads;
    int trail_cells;
    int level_hits[CM_PALETTE_LEVELS];
    bool palettes_seen[CM_PALETTE_COUNT];
} frame_stats;

static bool init_rain(cm_rain *rain, int rows, int cols, uint64_t seed, const char *spec,
                      cm_color color, bool rainbow) {
    cm_rain_config config;
    char error[160] = "";

    memset(&config, 0, sizeof(config));
    config.rows = rows;
    config.cols = cols;
    config.color = color;
    config.rainbow = rainbow;
    config.speed = 1.0;
    config.density = 100;
    config.seed = seed;
    if (!cm_glyphset_from_spec(spec, &config.glyphs, error, sizeof(error))) {
        return false;
    }
    return cm_rain_init(rain, &config, error, sizeof(error));
}

static size_t count_occurrences(const char *data, size_t length, const char *needle) {
    size_t needle_length = strlen(needle);
    size_t count = 0U;
    size_t index;

    for (index = 0U; index + needle_length <= length; index += 1U) {
        if (memcmp(data + index, needle, needle_length) == 0) {
            count += 1U;
        }
    }
    return count;
}

static bool parse_sgr(const char *data, size_t length, size_t *index, bool *bold, int *color) {
    int values[8];
    int count = 0;
    int value = 0;
    bool have_digit = false;
    size_t position = *index;

    if (position + 2U > length || data[position] != '\x1b' || data[position + 1U] != '[') {
        return false;
    }
    position += 2U;
    while (position < length && data[position] != 'm') {
        char character = data[position];

        if (character >= '0' && character <= '9') {
            if (!have_digit) {
                value = 0;
                have_digit = true;
            }
            value = value * 10 + (character - '0');
            if (value > 9999) {
                return false;
            }
        } else if (character == ';') {
            if (!have_digit || count >= 8) {
                return false;
            }
            values[count] = value;
            count += 1;
            have_digit = false;
        } else {
            return false;
        }
        position += 1U;
    }
    if (position >= length || !have_digit || count >= 8) {
        return false;
    }
    values[count] = value;
    count += 1;
    position += 1U;

    if (count == 5 && values[0] == 0 && values[1] == 1 && values[2] == 38 && values[3] == 5) {
        *bold = true;
        *color = values[4];
    } else if (count == 4 && values[0] == 0 && values[1] == 38 && values[2] == 5) {
        *bold = false;
        *color = values[3];
    } else {
        return false;
    }
    *index = position;
    return true;
}

static int expected_level(int age, int length) {
    return (age - 1) * CM_PALETTE_LEVELS / (length - 1);
}

/* Parse a rendered frame cell by cell and compare it with the rain state. */
static void check_frame(const cm_renderer *renderer, const cm_rain *rain, bool bold,
                        frame_stats *stats) {
    const char *data = renderer->buffer.data;
    size_t length = renderer->buffer.length;
    size_t position = 0U;
    int current_color = -1;
    bool current_bold = false;
    int row;
    int col;

    memset(stats, 0, sizeof(*stats));
    REQUIRE(length >= 7U);
    CHECK(memcmp(data, "\x1b[H", 3U) == 0);
    position = 3U;
    for (row = 0; row < rain->rows; row += 1) {
        if (row > 0) {
            REQUIRE(position + 2U <= length);
            CHECK(memcmp(data + position, "\r\n", 2U) == 0);
            position += 2U;
        }
        for (col = 0; col < rain->cols; col += 1) {
            cm_rain_cell cell;
            bool visible = cm_rain_cell_at(rain, col, row, &cell);
            char rendered;

            REQUIRE(position < length);
            if (visible) {
                const unsigned char *palette = cm_palette_levels(cell.palette);
                int expected_color;
                bool expected_bold;

                if (data[position] == '\x1b') {
                    REQUIRE(parse_sgr(data, length, &position, &current_bold, &current_color));
                }
                REQUIRE(position < length);
                rendered = data[position];
                position += 1U;
                CHECK(rendered == (char)cell.glyph);
                stats->palettes_seen[cell.palette] = true;
                if (cell.age == 0) {
                    expected_bold = bold;
                    expected_color = bold ? CM_PALETTE_HEAD_COLOR : (int)palette[0];
                    stats->heads += 1;
                } else {
                    int level = expected_level(cell.age, cell.length);

                    expected_bold = false;
                    expected_color = (int)palette[level];
                    stats->trail_cells += 1;
                    if (level >= 0 && level < CM_PALETTE_LEVELS) {
                        stats->level_hits[level] += 1;
                    }
                }
                CHECK(current_color == expected_color);
                CHECK(current_bold == expected_bold);
            } else {
                rendered = data[position];
                position += 1U;
                CHECK(rendered == ' ');
            }
        }
    }
    CHECK(position + 4U == length);
    if (position + 4U <= length) {
        CHECK(memcmp(data + position, "\x1b[0m", 4U) == 0);
    }
    CHECK(count_occurrences(data, length, "\r\n") == (size_t)(rain->rows - 1));
}

static void test_exact_single_cell(void) {
    cm_rain rain;
    cm_renderer renderer;
    frame_stats stats;
    char error[256] = "";
    char expected_prefix[64];
    size_t prefix_length;

    REQUIRE(init_rain(&rain, 1, 1, 1U, "binary", CM_COLOR_GREEN, false));
    cm_renderer_init(&renderer);

    REQUIRE(cm_render_frame(&renderer, &rain, true, error, sizeof(error)));
    CHECK(error[0] == '\0');
    prefix_length = strlen("\x1b[H\x1b[0;1;38;5;15m");
    CHECK(renderer.buffer.length == prefix_length + 1U + 4U);
    REQUIRE(renderer.buffer.length >= prefix_length + 5U);
    CHECK(memcmp(renderer.buffer.data, "\x1b[H\x1b[0;1;38;5;15m", prefix_length) == 0);
    CHECK(renderer.buffer.data[prefix_length] == '0' || renderer.buffer.data[prefix_length] == '1');
    CHECK(memcmp(renderer.buffer.data + prefix_length + 1U, "\x1b[0m", 4U) == 0);
    check_frame(&renderer, &rain, true, &stats);
    CHECK(stats.heads == 1);
    CHECK(stats.trail_cells == 0);

    REQUIRE(cm_render_frame(&renderer, &rain, false, error, sizeof(error)));
    (void)snprintf(expected_prefix, sizeof(expected_prefix), "\x1b[H\x1b[0;38;5;%dm",
                   (int)cm_palette_levels(CM_COLOR_GREEN)[0]);
    prefix_length = strlen(expected_prefix);
    CHECK(renderer.buffer.length == prefix_length + 1U + 4U);
    REQUIRE(renderer.buffer.length >= prefix_length + 5U);
    CHECK(memcmp(renderer.buffer.data, expected_prefix, prefix_length) == 0);
    CHECK(renderer.buffer.data[prefix_length] == '0' || renderer.buffer.data[prefix_length] == '1');
    CHECK(memcmp(renderer.buffer.data + prefix_length + 1U, "\x1b[0m", 4U) == 0);
    check_frame(&renderer, &rain, false, &stats);
    CHECK(stats.heads == 1);

    cm_renderer_destroy(&renderer);
    cm_rain_destroy(&rain);
}

static void test_utf8_glyph(void) {
    cm_rain rain;
    cm_renderer renderer;
    char error[256] = "";

    REQUIRE(init_rain(&rain, 1, 1, 2U, "\xEF\xBD\xA6", CM_COLOR_CYAN, false));
    cm_renderer_init(&renderer);
    REQUIRE(cm_render_frame(&renderer, &rain, true, error, sizeof(error)));
    CHECK(renderer.buffer.length == 3U + 14U + 3U + 4U);
    REQUIRE(renderer.buffer.length == 24U);
    CHECK(memcmp(renderer.buffer.data, "\x1b[H\x1b[0;1;38;5;15m\xEF\xBD\xA6\x1b[0m", 24U) == 0);
    cm_renderer_destroy(&renderer);
    cm_rain_destroy(&rain);
}

static void test_grid_and_updates(void) {
    uint64_t seed;
    int total_trail_cells = 0;

    for (seed = 1U; seed <= 5U; seed += 1U) {
        cm_rain rain;
        cm_renderer renderer;
        frame_stats stats;
        char error[256] = "";

        REQUIRE(init_rain(&rain, 5, 3, seed, "@", CM_COLOR_GREEN, false));
        cm_renderer_init(&renderer);
        REQUIRE(cm_render_frame(&renderer, &rain, true, error, sizeof(error)));
        check_frame(&renderer, &rain, true, &stats);
        CHECK(stats.heads == 3);
        total_trail_cells += stats.trail_cells;

        cm_rain_update(&rain, 0.37);
        REQUIRE(cm_render_frame(&renderer, &rain, true, error, sizeof(error)));
        check_frame(&renderer, &rain, true, &stats);
        CHECK(stats.heads <= 3);
        CHECK(renderer.buffer.length > 0U);
        CHECK(renderer.buffer.capacity >= renderer.buffer.length);

        cm_renderer_destroy(&renderer);
        cm_rain_destroy(&rain);
    }
    CHECK(total_trail_cells > 0);
}

static void test_rainbow_without_bold(void) {
    cm_rain rain;
    cm_renderer renderer;
    frame_stats stats;
    char error[256] = "";
    int palette_count = 0;
    size_t index;

    REQUIRE(init_rain(&rain, 4, 20, 5U, "01", CM_COLOR_GREEN, true));
    cm_renderer_init(&renderer);
    REQUIRE(cm_render_frame(&renderer, &rain, false, error, sizeof(error)));
    check_frame(&renderer, &rain, false, &stats);
    CHECK(stats.heads == 20);
    for (index = 0U; index < CM_PALETTE_COUNT; index += 1U) {
        if (stats.palettes_seen[index]) {
            palette_count += 1;
        }
    }
    CHECK(palette_count >= 2);
    CHECK(!stats.palettes_seen[CM_COLOR_WHITE]);

    cm_rain_update(&rain, 0.2);
    REQUIRE(cm_render_frame(&renderer, &rain, false, error, sizeof(error)));
    check_frame(&renderer, &rain, false, &stats);
    CHECK(stats.heads > 0);
    cm_renderer_destroy(&renderer);
    cm_rain_destroy(&rain);
}

static void test_gradient_levels(void) {
    bool found_all = false;
    uint64_t seed;

    for (seed = 1U; seed <= 200U && !found_all; seed += 1U) {
        cm_rain rain;
        cm_renderer renderer;
        frame_stats stats;
        char error[256] = "";
        cm_rain_config config;
        int level;
        bool all = true;

        memset(&config, 0, sizeof(config));
        config.rows = 60;
        config.cols = 1;
        config.color = CM_COLOR_GREEN;
        config.speed = 1.0;
        config.density = 100;
        config.trail_min = 60;
        config.trail_max = 60;
        config.seed = seed;
        REQUIRE(cm_glyphset_from_spec("0", &config.glyphs, error, sizeof(error)));
        REQUIRE(cm_rain_init(&rain, &config, error, sizeof(error)));
        cm_renderer_init(&renderer);
        REQUIRE(cm_render_frame(&renderer, &rain, true, error, sizeof(error)));
        check_frame(&renderer, &rain, true, &stats);
        for (level = 0; level < CM_PALETTE_LEVELS; level += 1) {
            if (stats.level_hits[level] == 0) {
                all = false;
            }
        }
        found_all = all;
        cm_renderer_destroy(&renderer);
        cm_rain_destroy(&rain);
    }
    CHECK(found_all);
}

static void test_reuse_and_resize(void) {
    cm_rain rain;
    cm_renderer renderer;
    frame_stats stats;
    char error[256] = "";
    size_t previous_length;

    REQUIRE(init_rain(&rain, 8, 4, 6U, "01", CM_COLOR_CYAN, false));
    cm_renderer_init(&renderer);
    REQUIRE(cm_render_frame(&renderer, &rain, true, error, sizeof(error)));
    check_frame(&renderer, &rain, true, &stats);
    CHECK(stats.heads == 4);
    previous_length = renderer.buffer.length;

    cm_rain_update(&rain, 0.2);
    REQUIRE(cm_render_frame(&renderer, &rain, true, error, sizeof(error)));
    check_frame(&renderer, &rain, true, &stats);
    CHECK(previous_length > 0U);
    CHECK(renderer.buffer.data != NULL);

    REQUIRE(cm_rain_resize(&rain, 3, 2, error, sizeof(error)));
    REQUIRE(cm_render_frame(&renderer, &rain, true, error, sizeof(error)));
    check_frame(&renderer, &rain, true, &stats);
    CHECK(stats.heads == 2);
    CHECK(count_occurrences(renderer.buffer.data, renderer.buffer.length, "\r\n") == 2U);

    cm_renderer_destroy(&renderer);
    cm_renderer_destroy(&renderer);
    cm_rain_destroy(&rain);
}

static void test_errors(void) {
    cm_renderer renderer;
    cm_rain empty_rain;
    char error[256] = "";

    memset(&empty_rain, 0, sizeof(empty_rain));
    cm_renderer_init(&renderer);
    CHECK(!cm_render_frame(NULL, &empty_rain, true, error, sizeof(error)));
    CHECK(strstr(error, "must not be NULL") != NULL);
    error[0] = '\0';
    CHECK(!cm_render_frame(&renderer, NULL, true, error, sizeof(error)));
    CHECK(strstr(error, "must not be NULL") != NULL);
    error[0] = '\0';
    CHECK(!cm_render_frame(&renderer, &empty_rain, true, error, sizeof(error)));
    CHECK(strstr(error, "empty rain") != NULL);
    CHECK(renderer.buffer.data == NULL);
    CHECK(!cm_render_frame(&renderer, &empty_rain, true, NULL, 0U));

    cm_renderer_destroy(&renderer);
    cm_renderer_destroy(NULL);
    cm_renderer_init(NULL);
}

int main(void) {
    test_exact_single_cell();
    test_utf8_glyph();
    test_grid_and_updates();
    test_rainbow_without_bold();
    test_gradient_levels();
    test_reuse_and_resize();
    test_errors();
    return test_summary("render");
}
