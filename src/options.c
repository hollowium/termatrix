#include "termatrix/options.h"

#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "termatrix/palette.h"
#include "termatrix/version.h"

typedef enum {
    OPT_HELP,
    OPT_VERSION,
    OPT_COLOR,
    OPT_RAINBOW,
    OPT_CHARS,
    OPT_SCREENSAVER,
    OPT_SPEED,
    OPT_DENSITY,
    OPT_TRAIL,
    OPT_FPS,
    OPT_SEED,
    OPT_FRAMES,
    OPT_NO_BOLD
} option_id;

typedef struct {
    const char *name;
    option_id id;
    int value_count;
} long_option;

static const long_option LONG_OPTIONS[] = {
    {"help", OPT_HELP, 0},       {"version", OPT_VERSION, 0}, {"color", OPT_COLOR, 1},
    {"rainbow", OPT_RAINBOW, 0}, {"chars", OPT_CHARS, 1},     {"screensaver", OPT_SCREENSAVER, 0},
    {"speed", OPT_SPEED, 1},     {"density", OPT_DENSITY, 1}, {"trail", OPT_TRAIL, 2},
    {"fps", OPT_FPS, 1},         {"seed", OPT_SEED, 1},       {"frames", OPT_FRAMES, 1},
    {"no-bold", OPT_NO_BOLD, 0},
};

static const char *const COLOR_NAMES[TM_PALETTE_COUNT] = {
    "green", "red", "blue", "cyan", "magenta", "yellow", "white",
};

static void set_error(char *error, size_t error_size, const char *format, ...) {
    va_list args;

    if (error == NULL || error_size == 0U) {
        return;
    }
    va_start(args, format);
    (void)vsnprintf(error, error_size, format, args);
    va_end(args);
}

static bool is_ascii_space(char character) {
    return character == ' ' || character == '\t' || character == '\n' || character == '\r' ||
           character == '\f' || character == '\v';
}

static bool parse_double_in_range(const char *text, double minimum, double maximum, double *out) {
    char *end = NULL;
    double value;

    if (text == NULL || text[0] == '\0' || is_ascii_space(text[0])) {
        return false;
    }
    errno = 0;
    value = strtod(text, &end);
    if (errno == ERANGE || end == text || *end != '\0' || !isfinite(value) || value < minimum ||
        value > maximum) {
        return false;
    }
    *out = value;
    return true;
}

static bool parse_long_in_range(const char *text, long minimum, long maximum, long *out) {
    char *end = NULL;
    long value;

    if (text == NULL || text[0] == '\0' || is_ascii_space(text[0])) {
        return false;
    }
    errno = 0;
    value = strtol(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || value < minimum || value > maximum) {
        return false;
    }
    *out = value;
    return true;
}

static bool parse_uint64(const char *text, uint64_t *out) {
    char *end = NULL;
    unsigned long long value;

    if (text == NULL || text[0] == '\0' || text[0] == '-' || is_ascii_space(text[0])) {
        return false;
    }
    errno = 0;
    value = strtoull(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0') {
        return false;
    }
    *out = (uint64_t)value;
    return true;
}

static char lower_ascii(char character) {
    if (character >= 'A' && character <= 'Z') {
        return (char)(character - 'A' + 'a');
    }
    return character;
}

static bool equals_ignore_case(const char *left, const char *right) {
    while (*left != '\0' && *right != '\0') {
        if (lower_ascii(*left) != lower_ascii(*right)) {
            return false;
        }
        left += 1;
        right += 1;
    }
    return *left == '\0' && *right == '\0';
}

const char *tm_color_name(tm_color color) {
    int index = (int)color;

    if (index < 0 || index >= TM_PALETTE_COUNT) {
        return COLOR_NAMES[TM_COLOR_GREEN];
    }
    return COLOR_NAMES[index];
}

bool tm_color_from_name(const char *name, tm_color *color) {
    int index;

    if (name == NULL || color == NULL) {
        return false;
    }
    for (index = 0; index < TM_PALETTE_COUNT; index += 1) {
        if (equals_ignore_case(name, COLOR_NAMES[index])) {
            *color = (tm_color)index;
            return true;
        }
    }
    return false;
}

void tm_options_init(tm_options *options) {
    if (options == NULL) {
        return;
    }
    memset(options, 0, sizeof(*options));
    options->color = TM_COLOR_GREEN;
    options->bold = true;
    options->speed = TM_DEFAULT_SPEED;
    options->density = TM_DEFAULT_DENSITY;
    options->fps = TM_DEFAULT_FPS;
    (void)tm_glyphset_from_spec("ascii", &options->glyphs, NULL, 0U);
}

static bool apply_flag(tm_options *options, option_id id) {
    switch (id) {
    case OPT_HELP:
        options->help = true;
        return true;
    case OPT_VERSION:
        options->version = true;
        return true;
    case OPT_RAINBOW:
        options->rainbow = true;
        return true;
    case OPT_SCREENSAVER:
        options->screensaver = true;
        return true;
    case OPT_NO_BOLD:
        options->bold = false;
        return true;
    default:
        return false;
    }
}

static bool apply_value(tm_options *options, option_id id, const char *first, const char *second,
                        const char *label, char *error, size_t error_size) {
    long integer = 0;
    double number = 0.0;
    uint64_t big = 0U;

    switch (id) {
    case OPT_COLOR: {
        tm_color color = TM_COLOR_GREEN;

        if (!tm_color_from_name(first, &color)) {
            set_error(error, error_size,
                      "invalid color '%s': expected green, red, blue, cyan, magenta, yellow, or "
                      "white",
                      first);
            return false;
        }
        options->color = color;
        return true;
    }
    case OPT_CHARS: {
        tm_glyphset glyphs;
        char glyph_error[160];

        if (!tm_glyphset_from_spec(first, &glyphs, glyph_error, sizeof(glyph_error))) {
            set_error(error, error_size, "invalid value for %s: %s", label, glyph_error);
            return false;
        }
        options->glyphs = glyphs;
        return true;
    }
    case OPT_SPEED:
        if (!parse_double_in_range(first, TM_MIN_SPEED, TM_MAX_SPEED, &number)) {
            set_error(error, error_size, "invalid speed '%s': expected a number from %.1f to %.0f",
                      first, TM_MIN_SPEED, TM_MAX_SPEED);
            return false;
        }
        options->speed = number;
        return true;
    case OPT_DENSITY:
        if (!parse_long_in_range(first, 1L, 100L, &integer)) {
            set_error(error, error_size,
                      "invalid density '%s': expected a whole number from 1 to 100", first);
            return false;
        }
        options->density = (int)integer;
        return true;
    case OPT_FPS:
        if (!parse_long_in_range(first, (long)TM_MIN_FPS, (long)TM_MAX_FPS, &integer)) {
            set_error(error, error_size, "invalid fps '%s': expected a whole number from %d to %d",
                      first, TM_MIN_FPS, TM_MAX_FPS);
            return false;
        }
        options->fps = (int)integer;
        return true;
    case OPT_TRAIL: {
        long minimum = 0;
        long maximum = 0;

        if (!parse_long_in_range(first, 1L, (long)TM_MAX_TRAIL, &minimum)) {
            set_error(error, error_size,
                      "invalid minimum trail length '%s': expected a whole number from 1 to %d",
                      first, TM_MAX_TRAIL);
            return false;
        }
        if (!parse_long_in_range(second, 1L, (long)TM_MAX_TRAIL, &maximum)) {
            set_error(error, error_size,
                      "invalid maximum trail length '%s': expected a whole number from 1 to %d",
                      second, TM_MAX_TRAIL);
            return false;
        }
        if (maximum < minimum) {
            set_error(error, error_size,
                      "invalid trail range %ld %ld: maximum must be at least the minimum", minimum,
                      maximum);
            return false;
        }
        options->trail_min = (int)minimum;
        options->trail_max = (int)maximum;
        return true;
    }
    case OPT_FRAMES:
        if (!parse_uint64(first, &big) || big < 1U || big > TM_MAX_FRAMES) {
            set_error(error, error_size,
                      "invalid frame count '%s': expected a whole number from 1 to 1000000000",
                      first);
            return false;
        }
        options->frames = (unsigned long)big;
        return true;
    case OPT_SEED:
        if (!parse_uint64(first, &big)) {
            set_error(error, error_size,
                      "invalid seed '%s': expected a whole number from 0 to 18446744073709551615",
                      first);
            return false;
        }
        options->seed = big;
        options->has_seed = true;
        return true;
    default:
        return false;
    }
}

static bool lookup_long(const char *name, size_t name_length, const long_option **out) {
    size_t index;

    for (index = 0U; index < sizeof(LONG_OPTIONS) / sizeof(LONG_OPTIONS[0]); index += 1U) {
        if (strlen(LONG_OPTIONS[index].name) == name_length &&
            strncmp(LONG_OPTIONS[index].name, name, name_length) == 0) {
            *out = &LONG_OPTIONS[index];
            return true;
        }
    }
    return false;
}

static bool lookup_short(char character, option_id *id, int *value_count) {
    switch (character) {
    case 'h':
        *id = OPT_HELP;
        *value_count = 0;
        return true;
    case 'v':
        *id = OPT_VERSION;
        *value_count = 0;
        return true;
    case 'c':
        *id = OPT_COLOR;
        *value_count = 1;
        return true;
    case 'r':
        *id = OPT_RAINBOW;
        *value_count = 0;
        return true;
    case 'C':
        *id = OPT_CHARS;
        *value_count = 1;
        return true;
    case 's':
        *id = OPT_SCREENSAVER;
        *value_count = 0;
        return true;
    case 'u':
        *id = OPT_SPEED;
        *value_count = 1;
        return true;
    case 'd':
        *id = OPT_DENSITY;
        *value_count = 1;
        return true;
    case 't':
        *id = OPT_TRAIL;
        *value_count = 2;
        return true;
    case 'f':
        *id = OPT_FPS;
        *value_count = 1;
        return true;
    case 'n':
        *id = OPT_NO_BOLD;
        *value_count = 0;
        return true;
    default:
        return false;
    }
}

static bool parse_long_option(tm_options *options, int argc, char *const argv[], int *index,
                              char *error, size_t error_size) {
    const char *argument = argv[*index];
    const char *name = argument + 2;
    const char *equals = strchr(name, '=');
    size_t name_length = (equals != NULL) ? (size_t)(equals - name) : strlen(name);
    const char *inline_value = (equals != NULL) ? equals + 1 : NULL;
    const long_option *spec = NULL;
    char label[40];

    if (!lookup_long(name, name_length, &spec)) {
        set_error(error, error_size, "unknown option '--%.*s'", (int)name_length, name);
        return false;
    }
    (void)snprintf(label, sizeof(label), "--%s", spec->name);
    if (spec->value_count == 0) {
        if (inline_value != NULL) {
            set_error(error, error_size, "option '%s' does not take a value", label);
            return false;
        }
        return apply_flag(options, spec->id);
    }
    if (spec->value_count == 1) {
        const char *value = inline_value;

        if (value == NULL) {
            if (*index + 1 >= argc) {
                set_error(error, error_size, "option '%s' requires a value", label);
                return false;
            }
            *index += 1;
            value = argv[*index];
            if (value == NULL) {
                set_error(error, error_size, "internal error: missing argument at position %d",
                          *index);
                return false;
            }
        }
        return apply_value(options, spec->id, value, NULL, label, error, error_size);
    }
    {
        const char *first = inline_value;
        const char *second;

        if (first == NULL) {
            if (*index + 2 >= argc) {
                set_error(error, error_size, "option '%s' requires two values (MIN MAX)", label);
                return false;
            }
            *index += 1;
            first = argv[*index];
            if (first == NULL) {
                set_error(error, error_size, "internal error: missing argument at position %d",
                          *index);
                return false;
            }
        } else if (*index + 1 >= argc) {
            set_error(error, error_size, "option '%s' requires two values (MIN MAX)", label);
            return false;
        }
        *index += 1;
        second = argv[*index];
        if (second == NULL) {
            set_error(error, error_size, "internal error: missing argument at position %d", *index);
            return false;
        }
        return apply_value(options, spec->id, first, second, label, error, error_size);
    }
}

static bool parse_short_options(tm_options *options, int argc, char *const argv[], int *index,
                                char *error, size_t error_size) {
    const char *argument = argv[*index];
    size_t position = 1U;

    while (argument[position] != '\0') {
        char character = argument[position];
        char label[3] = {'-', character, '\0'};
        option_id id = OPT_HELP;
        int value_count = 0;
        const char *value;
        const char *second;

        if (!lookup_short(character, &id, &value_count)) {
            set_error(error, error_size, "unknown option '%s'", label);
            return false;
        }
        if (value_count == 0) {
            if (!apply_flag(options, id)) {
                set_error(error, error_size, "option '%s' cannot be used as a flag", label);
                return false;
            }
            position += 1U;
            continue;
        }
        if (value_count == 1) {
            if (argument[position + 1U] != '\0') {
                value = argument + position + 1U;
            } else {
                if (*index + 1 >= argc) {
                    set_error(error, error_size, "option '%s' requires a value", label);
                    return false;
                }
                *index += 1;
                value = argv[*index];
                if (value == NULL) {
                    set_error(error, error_size, "internal error: missing argument at position %d",
                              *index);
                    return false;
                }
            }
            return apply_value(options, id, value, NULL, label, error, error_size);
        }
        if (argument[position + 1U] != '\0') {
            value = argument + position + 1U;
            if (*index + 1 >= argc) {
                set_error(error, error_size, "option '%s' requires two values (MIN MAX)", label);
                return false;
            }
        } else {
            if (*index + 2 >= argc) {
                set_error(error, error_size, "option '%s' requires two values (MIN MAX)", label);
                return false;
            }
            *index += 1;
            value = argv[*index];
            if (value == NULL) {
                set_error(error, error_size, "internal error: missing argument at position %d",
                          *index);
                return false;
            }
        }
        *index += 1;
        second = argv[*index];
        if (second == NULL) {
            set_error(error, error_size, "internal error: missing argument at position %d", *index);
            return false;
        }
        return apply_value(options, id, value, second, label, error, error_size);
    }
    return true;
}

bool tm_options_parse(tm_options *options, int argc, char *const argv[], char *error,
                      size_t error_size) {
    int index;

    if (options == NULL || argv == NULL || argc < 0) {
        set_error(error, error_size, "internal error: invalid parser arguments");
        return false;
    }
    for (index = 1; index < argc; index += 1) {
        const char *argument = argv[index];

        if (argument == NULL) {
            set_error(error, error_size, "internal error: missing argument at position %d", index);
            return false;
        }
        if (strcmp(argument, "--") == 0) {
            if (index + 1 < argc) {
                set_error(error, error_size, "unexpected argument '%s'", argv[index + 1]);
                return false;
            }
            break;
        }
        if (argument[0] == '-' && argument[1] == '-' && argument[2] != '\0') {
            if (!parse_long_option(options, argc, argv, &index, error, error_size)) {
                return false;
            }
            continue;
        }
        if (argument[0] == '-' && argument[1] != '\0') {
            if (!parse_short_options(options, argc, argv, &index, error, error_size)) {
                return false;
            }
            continue;
        }
        set_error(error, error_size, "unexpected argument '%s'", argument);
        return false;
    }
    return true;
}

void tm_options_print_help(FILE *stream, const char *program_name) {
    const char *name = "termatrix";

    if (stream == NULL) {
        return;
    }
    if (program_name != NULL && program_name[0] != '\0') {
        name = program_name;
    }
    (void)fprintf(
        stream,
        "Usage: %s [options]\n"
        "\n"
        "Falling-character \"digital rain\" for your terminal.\n"
        "\n"
        "Options:\n"
        "  -h, --help              Show this help and exit\n"
        "  -v, --version           Show version and exit\n"
        "  -c, --color COLOR       green (default), red, blue, cyan, magenta, yellow, white\n"
        "  -r, --rainbow           Give each stream a random palette (overrides --color)\n"
        "  -C, --chars SET         ascii (default), digits, binary, katakana, or custom\n"
        "                          single-column glyphs\n"
        "  -s, --screensaver       Exit on any key instead of only q, Esc or Ctrl-C\n"
        "  -u, --speed FACTOR      Speed multiplier from 0.1 to 10 (default 1.0)\n"
        "  -d, --density PERCENT   Percentage of columns used, 1 to 100 (default 100)\n"
        "  -t, --trail MIN MAX     Trail length range in rows (default: fits the screen)\n"
        "  -f, --fps N             Frames per second from 1 to 120 (default 30)\n"
        "  -n, --no-bold           Do not draw stream heads in bold\n"
        "      --seed N            Random seed (decimal; repeatable with --frames)\n"
        "      --frames N          Render N frames, then exit\n"
        "\n"
        "Keys:\n"
        "  q, Esc, Ctrl-C          Quit\n"
        "  p or Space              Pause or resume\n"
        "  any key                 Quit in --screensaver mode\n"
        "\n"
        "Examples:\n"
        "  %s\n"
        "  %s -r -C katakana -u 1.5\n"
        "  %s --frames 3 --seed 42 > frames.txt\n"
        "\n"
        "Exit status: 0 success, 1 runtime error, 2 invalid command line.\n",
        name, name, name, name);
}

void tm_options_print_version(FILE *stream) {
    if (stream == NULL) {
        return;
    }
    (void)fprintf(stream, "termatrix %s\n", TERMATRIX_VERSION);
}
