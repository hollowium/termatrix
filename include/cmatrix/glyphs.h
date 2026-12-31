#ifndef CMATRIX_GLYPHS_H
#define CMATRIX_GLYPHS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CM_GLYPHS_MAX 256

/** A fixed-size set of Unicode code points rendered as single-column glyphs. */
typedef struct {
    uint32_t items[CM_GLYPHS_MAX];
    size_t count;
} cm_glyphset;

/**
 * Build a glyph set from a built-in name (ascii, digits, binary, katakana) or
 * from a literal UTF-8 string. Every code point must be printable and occupy
 * one terminal column. On failure returns false and writes a reason to error.
 */
bool cm_glyphset_from_spec(const char *spec, cm_glyphset *out, char *error, size_t error_size);

/** Encode a Unicode scalar value as UTF-8. out must hold 5 bytes. Returns byte count, or 0 if
 * invalid. */
size_t cm_utf8_encode(uint32_t codepoint, char out[5]);

#endif
