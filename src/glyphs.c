#include "termatrix/glyphs.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const char ASCII_GLYPHS[] = "abcdefghijklmnopqrstuvwxyz"
                                   "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                                   "0123456789"
                                   "@#$%^&*()-_=+[]{};:'\",.<>/?\\|~`!";

static const char DIGIT_GLYPHS[] = "0123456789";
static const char BINARY_GLYPHS[] = "01";

static void set_error(char *error, size_t error_size, const char *format, ...) {
    va_list args;

    if (error == NULL || error_size == 0U) {
        return;
    }
    va_start(args, format);
    (void)vsnprintf(error, error_size, format, args);
    va_end(args);
}

static bool is_continuation(unsigned char byte) {
    return (byte & 0xC0U) == 0x80U;
}

/* Strict UTF-8 decoder: rejects overlong forms, surrogates and values above U+10FFFF. */
static bool decode_utf8(const unsigned char *text, size_t length, size_t *index,
                        uint32_t *codepoint) {
    unsigned char first = text[*index];
    size_t needed;
    uint32_t value;
    uint32_t minimum;
    size_t offset;

    if (first < 0x80U) {
        *codepoint = first;
        *index += 1U;
        return true;
    }
    if (first >= 0xC2U && first <= 0xDFU) {
        needed = 1U;
        value = first & 0x1FU;
        minimum = 0x80U;
    } else if (first >= 0xE0U && first <= 0xEFU) {
        needed = 2U;
        value = first & 0x0FU;
        minimum = 0x800U;
    } else if (first >= 0xF0U && first <= 0xF4U) {
        needed = 3U;
        value = first & 0x07U;
        minimum = 0x10000U;
    } else {
        return false;
    }

    if (length - *index <= needed) {
        return false;
    }
    for (offset = 1U; offset <= needed; offset += 1U) {
        unsigned char continuation = text[*index + offset];

        if (!is_continuation(continuation)) {
            return false;
        }
        value = (value << 6) | (uint32_t)(continuation & 0x3FU);
    }
    if (value < minimum || value > 0x10FFFFU || (value >= 0xD800U && value <= 0xDFFFU)) {
        return false;
    }
    *codepoint = value;
    *index += needed + 1U;
    return true;
}

static bool is_combining_or_format(uint32_t codepoint) {
    return (codepoint >= 0x0300U && codepoint <= 0x036FU) || codepoint == 0x061CU ||
           codepoint == 0x00ADU || codepoint == 0x180EU ||
           (codepoint >= 0x1AB0U && codepoint <= 0x1AFFU) ||
           (codepoint >= 0x1DC0U && codepoint <= 0x1DFFU) ||
           (codepoint >= 0x200BU && codepoint <= 0x200FU) ||
           (codepoint >= 0x202AU && codepoint <= 0x202EU) ||
           (codepoint >= 0x2060U && codepoint <= 0x206FU) ||
           (codepoint >= 0x20D0U && codepoint <= 0x20FFU) ||
           (codepoint >= 0xFE00U && codepoint <= 0xFE0FU) ||
           (codepoint >= 0xFE20U && codepoint <= 0xFE2FU) || codepoint == 0xFEFFU ||
           (codepoint >= 0xE0100U && codepoint <= 0xE01EFU);
}

static bool is_wide(uint32_t codepoint) {
    return (codepoint >= 0x1100U && codepoint <= 0x115FU) ||
           (codepoint >= 0x2329U && codepoint <= 0x232AU) ||
           (codepoint >= 0x2E80U && codepoint <= 0x303EU) ||
           (codepoint >= 0x3040U && codepoint <= 0xA4CFU) ||
           (codepoint >= 0xAC00U && codepoint <= 0xD7A3U) ||
           (codepoint >= 0xF900U && codepoint <= 0xFAFFU) ||
           (codepoint >= 0xFE10U && codepoint <= 0xFE19U) ||
           (codepoint >= 0xFE30U && codepoint <= 0xFE6FU) ||
           (codepoint >= 0xFF00U && codepoint <= 0xFF60U) ||
           (codepoint >= 0xFFE0U && codepoint <= 0xFFE6U) ||
           (codepoint >= 0x1F300U && codepoint <= 0x1FAFFU) ||
           (codepoint >= 0x20000U && codepoint <= 0x3FFFDU);
}

static bool is_whitespace(uint32_t codepoint) {
    return codepoint == 0x20U || (codepoint >= 0x09U && codepoint <= 0x0DU) || codepoint == 0x85U ||
           codepoint == 0xA0U || codepoint == 0x1680U ||
           (codepoint >= 0x2000U && codepoint <= 0x200AU) || codepoint == 0x2028U ||
           codepoint == 0x2029U || codepoint == 0x202FU || codepoint == 0x205FU ||
           codepoint == 0x3000U;
}

static bool is_printable_single_column(uint32_t codepoint) {
    if (codepoint < 0x21U || codepoint == 0x7FU || (codepoint >= 0x80U && codepoint <= 0x9FU)) {
        return false;
    }
    if (is_whitespace(codepoint) || is_combining_or_format(codepoint)) {
        return false;
    }
    return !is_wide(codepoint);
}

static bool copy_ascii_codepoints(const char *text, tm_glyphset *out) {
    size_t index;

    out->count = 0U;
    for (index = 0U; text[index] != '\0'; index += 1U) {
        if (out->count >= TM_GLYPHS_MAX) {
            return false;
        }
        out->items[out->count] = (uint32_t)(unsigned char)text[index];
        out->count += 1U;
    }
    return true;
}

static bool copy_katakana(tm_glyphset *out) {
    uint32_t codepoint;

    out->count = 0U;
    for (codepoint = 0xFF66U; codepoint <= 0xFF9DU; codepoint += 1U) {
        out->items[out->count] = codepoint;
        out->count += 1U;
    }
    return true;
}

static bool copy_custom(const char *spec, tm_glyphset *out, char *error, size_t error_size) {
    const unsigned char *text = (const unsigned char *)spec;
    size_t length = strlen(spec);
    size_t index = 0U;

    out->count = 0U;
    while (index < length) {
        size_t start = index;
        uint32_t codepoint = 0U;

        if (!decode_utf8(text, length, &index, &codepoint)) {
            set_error(error, error_size, "glyph set is not valid UTF-8 at byte %zu", start);
            return false;
        }
        if (!is_printable_single_column(codepoint)) {
            set_error(error, error_size,
                      "glyph U+%04lX at byte %zu is not a printable single-column character",
                      (unsigned long)codepoint, start);
            return false;
        }
        if (out->count >= TM_GLYPHS_MAX) {
            set_error(error, error_size, "glyph set has more than %d glyphs", TM_GLYPHS_MAX);
            return false;
        }
        out->items[out->count] = codepoint;
        out->count += 1U;
    }
    return true;
}

bool tm_glyphset_from_spec(const char *spec, tm_glyphset *out, char *error, size_t error_size) {
    bool ok;

    if (out == NULL) {
        set_error(error, error_size, "glyph set output must not be NULL");
        return false;
    }
    out->count = 0U;
    if (spec == NULL || spec[0] == '\0') {
        set_error(error, error_size, "glyph set must not be empty");
        return false;
    }
    if (strcmp(spec, "ascii") == 0) {
        ok = copy_ascii_codepoints(ASCII_GLYPHS, out);
    } else if (strcmp(spec, "digits") == 0) {
        ok = copy_ascii_codepoints(DIGIT_GLYPHS, out);
    } else if (strcmp(spec, "binary") == 0) {
        ok = copy_ascii_codepoints(BINARY_GLYPHS, out);
    } else if (strcmp(spec, "katakana") == 0) {
        ok = copy_katakana(out);
    } else {
        return copy_custom(spec, out, error, error_size);
    }
    if (!ok) {
        set_error(error, error_size, "glyph set has more than %d glyphs", TM_GLYPHS_MAX);
    }
    return ok;
}

size_t tm_utf8_encode(uint32_t codepoint, char out[5]) {
    if (codepoint < 0x80U) {
        out[0] = (char)codepoint;
        out[1] = '\0';
        return 1U;
    }
    if (codepoint < 0x800U) {
        out[0] = (char)(0xC0U | (codepoint >> 6));
        out[1] = (char)(0x80U | (codepoint & 0x3FU));
        out[2] = '\0';
        return 2U;
    }
    if (codepoint >= 0xD800U && codepoint <= 0xDFFFU) {
        out[0] = '\0';
        return 0U;
    }
    if (codepoint < 0x10000U) {
        out[0] = (char)(0xE0U | (codepoint >> 12));
        out[1] = (char)(0x80U | ((codepoint >> 6) & 0x3FU));
        out[2] = (char)(0x80U | (codepoint & 0x3FU));
        out[3] = '\0';
        return 3U;
    }
    if (codepoint <= 0x10FFFFU) {
        out[0] = (char)(0xF0U | (codepoint >> 18));
        out[1] = (char)(0x80U | ((codepoint >> 12) & 0x3FU));
        out[2] = (char)(0x80U | ((codepoint >> 6) & 0x3FU));
        out[3] = (char)(0x80U | (codepoint & 0x3FU));
        out[4] = '\0';
        return 4U;
    }
    out[0] = '\0';
    return 0U;
}
