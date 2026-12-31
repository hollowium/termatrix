#include "termatrix/options.h"

#include <stdint.h>
#include <string.h>

#include "termatrix/palette.h"
#include "termatrix/version.h"
#include "test_support.h"

#define ARRAY_LENGTH(array) (sizeof(array) / sizeof((array)[0]))

static int argument_count(char *const argv[]) {
    int count = 0;

    while (argv[count] != NULL) {
        count += 1;
    }
    return count;
}

static void expect_ok(tm_options *options, char *const argv[]) {
    char error[256] = "";

    tm_options_init(options);
    CHECK(tm_options_parse(options, argument_count(argv), argv, error, sizeof(error)));
    CHECK(error[0] == '\0');
}

static void expect_error(char *const argv[], const char *needle) {
    tm_options options;
    char error[256] = "";

    tm_options_init(&options);
    CHECK(!tm_options_parse(&options, argument_count(argv), argv, error, sizeof(error)));
    CHECK(strstr(error, needle) != NULL);
}

static void test_defaults(void) {
    tm_options options;
    char error[256] = "";

    tm_options_init(&options);
    CHECK(options.color == TM_COLOR_GREEN);
    CHECK(strcmp(tm_color_name(options.color), "green") == 0);
    CHECK(!options.rainbow);
    CHECK(options.bold);
    CHECK(!options.screensaver);
    CHECK(options.speed == TM_DEFAULT_SPEED);
    CHECK(options.density == TM_DEFAULT_DENSITY);
    CHECK(options.trail_min == 0);
    CHECK(options.trail_max == 0);
    CHECK(options.fps == TM_DEFAULT_FPS);
    CHECK(!options.has_seed);
    CHECK(options.seed == UINT64_C(0));
    CHECK(options.frames == 0UL);
    CHECK(options.glyphs.count > 62U);
    CHECK(!options.help);
    CHECK(!options.version);
    CHECK(tm_options_parse(&options, 0, NULL, error, sizeof(error)) == false);
    CHECK(strstr(error, "internal error") != NULL);
    tm_options_init(NULL);
}

static void test_color_names(void) {
    static const struct {
        const char *name;
        tm_color color;
    } CASES[] = {
        {"green", TM_COLOR_GREEN}, {"red", TM_COLOR_RED},         {"blue", TM_COLOR_BLUE},
        {"cyan", TM_COLOR_CYAN},   {"magenta", TM_COLOR_MAGENTA}, {"yellow", TM_COLOR_YELLOW},
        {"white", TM_COLOR_WHITE}, {"GREEN", TM_COLOR_GREEN},     {"YeLlOw", TM_COLOR_YELLOW},
    };
    size_t index;
    tm_color color = TM_COLOR_GREEN;

    for (index = 0U; index < ARRAY_LENGTH(CASES); index += 1U) {
        color = TM_COLOR_RED;
        CHECK(tm_color_from_name(CASES[index].name, &color));
        CHECK(color == CASES[index].color);
    }
    for (index = 0U; index < TM_PALETTE_COUNT; index += 1U) {
        CHECK(strcmp(tm_color_name(CASES[index].color), CASES[index].name) == 0);
    }
    color = TM_COLOR_RED;
    CHECK(!tm_color_from_name("purple", &color));
    CHECK(!tm_color_from_name("", &color));
    CHECK(!tm_color_from_name(NULL, &color));
    CHECK(!tm_color_from_name("red", NULL));
    CHECK(color == TM_COLOR_RED);
    CHECK(strcmp(tm_color_name(TM_COLOR_RED), "red") == 0);
    CHECK(strcmp(tm_color_name((tm_color)99), "green") == 0);
    CHECK(strcmp(tm_color_name((tm_color)-1), "green") == 0);
}

static void test_long_options(void) {
    char *argv[] = {"termatrix",
                    "--color",
                    "blue",
                    "--rainbow",
                    "--chars",
                    "digits",
                    "--screensaver",
                    "--speed",
                    "2.5",
                    "--density",
                    "40",
                    "--trail",
                    "3",
                    "12",
                    "--fps",
                    "60",
                    "--seed",
                    "18446744073709551615",
                    "--frames",
                    "25",
                    "--no-bold",
                    NULL};
    tm_options options;

    expect_ok(&options, argv);
    CHECK(options.color == TM_COLOR_BLUE);
    CHECK(options.rainbow);
    CHECK(options.screensaver);
    CHECK(options.speed > 2.499999 && options.speed < 2.500001);
    CHECK(options.density == 40);
    CHECK(options.trail_min == 3);
    CHECK(options.trail_max == 12);
    CHECK(options.fps == 60);
    CHECK(options.has_seed);
    CHECK(options.seed == UINT64_MAX);
    CHECK(options.frames == 25UL);
    CHECK(!options.bold);
    CHECK(options.glyphs.count == 10U);
    CHECK(options.glyphs.items[0] == (uint32_t)'0');
}

static void test_long_equals_forms(void) {
    char *argv[] = {"termatrix", "--color=red", "--speed=0.1", "--density=1",
                    "--fps=120", "--seed=0",    "--frames=1",  "--chars=01",
                    "--trail=5", "10",          NULL};
    tm_options options;

    expect_ok(&options, argv);
    CHECK(options.color == TM_COLOR_RED);
    CHECK(options.speed == TM_MIN_SPEED);
    CHECK(options.density == 1);
    CHECK(options.fps == 120);
    CHECK(options.has_seed);
    CHECK(options.seed == 0U);
    CHECK(options.frames == 1UL);
    CHECK(options.glyphs.count == 2U);
    CHECK(options.glyphs.items[0] == (uint32_t)'0');
    CHECK(options.glyphs.items[1] == (uint32_t)'1');
    CHECK(options.trail_min == 5);
    CHECK(options.trail_max == 10);
}

static void test_short_options(void) {
    char *argv[] = {"termatrix", "-rsn", "-c", "magenta", "-Cbinary", "-u0.5", "-d50",
                    "-f15",      "-t3",  "9",  "--seed",  "7",        NULL};
    char *help_argv[] = {"termatrix", "-h", "--version", NULL};
    tm_options options;

    expect_ok(&options, argv);
    CHECK(options.rainbow);
    CHECK(options.screensaver);
    CHECK(!options.bold);
    CHECK(options.color == TM_COLOR_MAGENTA);
    CHECK(options.glyphs.count == 2U);
    CHECK(options.glyphs.items[0] == (uint32_t)'0');
    CHECK(options.speed > 0.499999 && options.speed < 0.500001);
    CHECK(options.density == 50);
    CHECK(options.fps == 15);
    CHECK(options.trail_min == 3);
    CHECK(options.trail_max == 9);
    CHECK(options.has_seed);
    CHECK(options.seed == UINT64_C(7));

    expect_ok(&options, help_argv);
    CHECK(options.help);
    CHECK(options.version);
}

static void test_boundaries(void) {
    char *speed_min[] = {"termatrix", "--speed", "0.1", NULL};
    char *speed_max[] = {"termatrix", "--speed=10", NULL};
    char *density_min[] = {"termatrix", "--density", "1", NULL};
    char *density_max[] = {"termatrix", "--density=100", NULL};
    char *fps_min[] = {"termatrix", "--fps", "1", NULL};
    char *fps_max[] = {"termatrix", "--fps=120", NULL};
    char *trail_min[] = {"termatrix", "--trail", "1", "1000", NULL};
    char *trail_max[] = {"termatrix", "--trail=1000", "1000", NULL};
    char *frames_min[] = {"termatrix", "--frames", "1", NULL};
    char *frames_max[] = {"termatrix", "--frames=1000000000", NULL};
    char *no_arguments[] = {"termatrix", "--", NULL};
    char *one_character[] = {"termatrix", "--chars", "@", NULL};
    tm_options options;

    expect_ok(&options, speed_min);
    CHECK(options.speed == TM_MIN_SPEED);
    expect_ok(&options, speed_max);
    CHECK(options.speed == TM_MAX_SPEED);
    expect_ok(&options, density_min);
    CHECK(options.density == 1);
    expect_ok(&options, density_max);
    CHECK(options.density == 100);
    expect_ok(&options, fps_min);
    CHECK(options.fps == 1);
    expect_ok(&options, fps_max);
    CHECK(options.fps == 120);
    expect_ok(&options, trail_min);
    CHECK(options.trail_min == 1 && options.trail_max == 1000);
    expect_ok(&options, trail_max);
    CHECK(options.trail_min == 1000 && options.trail_max == 1000);
    expect_ok(&options, frames_min);
    CHECK(options.frames == 1UL);
    expect_ok(&options, frames_max);
    CHECK(options.frames == (unsigned long)TM_MAX_FRAMES);
    expect_ok(&options, no_arguments);
    expect_ok(&options, one_character);
    CHECK(options.glyphs.count == 1U);
}

static void test_invalid_values(void) {
    static const char *const BAD_SPEEDS[] = {"0",  "0.09", "10.01", "-1",  "abc",
                                             "1x", "",     " 1",    "nan", "inf"};
    static const char *const BAD_DENSITIES[] = {"0", "101", "-1", "1.5", "abc", ""};
    static const char *const BAD_FPS[] = {"0", "121", "-1", "30.5", "abc", ""};
    static const char *const BAD_FRAMES[] = {"0", "1000000001", "-1", "1.5", "abc", ""};
    static const char *const BAD_SEEDS[] = {"-1", "18446744073709551616", "12x", "", " 5"};
    size_t index;

    for (index = 0U; index < ARRAY_LENGTH(BAD_SPEEDS); index += 1U) {
        char *argv[] = {"termatrix", "--speed", (char *)BAD_SPEEDS[index], NULL};

        expect_error(argv, "invalid speed");
    }
    for (index = 0U; index < ARRAY_LENGTH(BAD_DENSITIES); index += 1U) {
        char *argv[] = {"termatrix", "--density", (char *)BAD_DENSITIES[index], NULL};

        expect_error(argv, "invalid density");
    }
    for (index = 0U; index < ARRAY_LENGTH(BAD_FPS); index += 1U) {
        char *argv[] = {"termatrix", "--fps", (char *)BAD_FPS[index], NULL};

        expect_error(argv, "invalid fps");
    }
    for (index = 0U; index < ARRAY_LENGTH(BAD_FRAMES); index += 1U) {
        char *argv[] = {"termatrix", "--frames", (char *)BAD_FRAMES[index], NULL};

        expect_error(argv, "invalid frame count");
    }
    for (index = 0U; index < ARRAY_LENGTH(BAD_SEEDS); index += 1U) {
        char *argv[] = {"termatrix", "--seed", (char *)BAD_SEEDS[index], NULL};

        expect_error(argv, "invalid seed");
    }
}

static void test_invalid_trails(void) {
    char *missing_second[] = {"termatrix", "--trail", "5", NULL};
    char *missing_equals_second[] = {"termatrix", "--trail=5", NULL};
    char *missing_short[] = {"termatrix", "-t", "5", NULL};
    char *missing_short_attached[] = {"termatrix", "-t5", NULL};
    char *zero_min[] = {"termatrix", "--trail", "0", "5", NULL};
    char *zero_max[] = {"termatrix", "--trail", "5", "0", NULL};
    char *negative[] = {"termatrix", "--trail", "-1", "5", NULL};
    char *too_large[] = {"termatrix", "--trail", "5", "1001", NULL};
    char *too_large_min[] = {"termatrix", "--trail", "1001", "1001", NULL};
    char *reversed[] = {"termatrix", "--trail", "9", "5", NULL};
    char *bad_text[] = {"termatrix", "--trail", "abc", "5", NULL};
    char *empty[] = {"termatrix", "--trail=", "5", NULL};

    expect_error(missing_second, "requires two values");
    expect_error(missing_equals_second, "requires two values");
    expect_error(missing_short, "requires two values");
    expect_error(missing_short_attached, "requires two values");
    expect_error(zero_min, "invalid minimum trail length");
    expect_error(zero_max, "invalid maximum trail length");
    expect_error(negative, "invalid minimum trail length");
    expect_error(too_large, "invalid maximum trail length");
    expect_error(too_large_min, "invalid minimum trail length");
    expect_error(reversed, "maximum must be at least the minimum");
    expect_error(bad_text, "invalid minimum trail length");
    expect_error(empty, "invalid minimum trail length");
}

static void test_syntax_errors(void) {
    char *unknown_long[] = {"termatrix", "--bogus", NULL};
    char *unknown_long_value[] = {"termatrix", "--bogus=1", NULL};
    char *unknown_short[] = {"termatrix", "-z", NULL};
    char *unknown_grouped[] = {"termatrix", "-rz", NULL};
    char *missing_color_long[] = {"termatrix", "--color", NULL};
    char *missing_color_short[] = {"termatrix", "-c", NULL};
    char *missing_speed[] = {"termatrix", "--speed", NULL};
    char *flag_value[] = {"termatrix", "--rainbow=yes", NULL};
    char *help_value[] = {"termatrix", "--help=1", NULL};
    char *bad_color[] = {"termatrix", "--color", "purple", NULL};
    char *empty_color[] = {"termatrix", "--color=", NULL};
    char *bad_chars[] = {"termatrix", "--chars=", NULL};
    char *bad_chars_space[] = {"termatrix", "-C", "a b", NULL};
    char *bad_chars_wide[] = {"termatrix", "-C", "\xE4\xB8\xAD", NULL};
    char *positional[] = {"termatrix", "hello", NULL};
    char *dash[] = {"termatrix", "-", NULL};
    char *after_separator[] = {"termatrix", "--", "extra", NULL};
    char *null_argument[] = {"termatrix", "--color", NULL};
    tm_options options;
    char error[256] = "";

    expect_error(unknown_long, "unknown option '--bogus'");
    expect_error(unknown_long_value, "unknown option '--bogus'");
    expect_error(unknown_short, "unknown option '-z'");
    expect_error(unknown_grouped, "unknown option '-z'");
    expect_error(missing_color_long, "option '--color' requires a value");
    expect_error(missing_color_short, "option '-c' requires a value");
    expect_error(missing_speed, "option '--speed' requires a value");
    expect_error(flag_value, "option '--rainbow' does not take a value");
    expect_error(help_value, "option '--help' does not take a value");
    expect_error(bad_color, "invalid color 'purple'");
    expect_error(empty_color, "invalid color ''");
    expect_error(bad_chars, "glyph set must not be empty");
    expect_error(bad_chars_space, "single-column");
    expect_error(bad_chars_wide, "single-column");
    expect_error(positional, "unexpected argument 'hello'");
    expect_error(dash, "unexpected argument '-'");
    expect_error(after_separator, "unexpected argument 'extra'");

    tm_options_init(&options);
    CHECK(!tm_options_parse(&options, 3, null_argument, error, sizeof(error)));
    CHECK(strstr(error, "missing argument") != NULL);
    error[0] = '\0';
    CHECK(!tm_options_parse(NULL, 1, null_argument, error, sizeof(error)));
    CHECK(strstr(error, "internal error") != NULL);
    error[0] = '\0';
    CHECK(!tm_options_parse(&options, -1, null_argument, error, sizeof(error)));
    CHECK(strstr(error, "internal error") != NULL);
}

static void test_help_and_version(void) {
    FILE *file = tmpfile();
    char text[4096];
    size_t length;

    REQUIRE(file != NULL);
    tm_options_print_help(file, "matrix-test");
    rewind(file);
    length = fread(text, 1U, sizeof(text) - 1U, file);
    text[length] = '\0';
    CHECK(strstr(text, "Usage: matrix-test [options]") != NULL);
    CHECK(strstr(text, "--rainbow") != NULL);
    CHECK(strstr(text, "--frames N") != NULL);
    CHECK(strstr(text, "p or Space") != NULL);
    CHECK(fclose(file) == 0);

    file = tmpfile();
    REQUIRE(file != NULL);
    tm_options_print_version(file);
    rewind(file);
    length = fread(text, 1U, sizeof(text) - 1U, file);
    text[length] = '\0';
    CHECK(strstr(text, "termatrix ") != NULL);
    CHECK(strstr(text, TERMATRIX_VERSION) != NULL);
    CHECK(fclose(file) == 0);

    tm_options_print_help(NULL, "termatrix");
    tm_options_print_version(NULL);

    file = tmpfile();
    REQUIRE(file != NULL);
    tm_options_print_help(file, NULL);
    rewind(file);
    length = fread(text, 1U, sizeof(text) - 1U, file);
    text[length] = '\0';
    CHECK(strstr(text, "Usage: termatrix [options]") != NULL);
    CHECK(fclose(file) == 0);
}

int main(void) {
    test_defaults();
    test_color_names();
    test_long_options();
    test_long_equals_forms();
    test_short_options();
    test_boundaries();
    test_invalid_values();
    test_invalid_trails();
    test_syntax_errors();
    test_help_and_version();
    return test_summary("options");
}
