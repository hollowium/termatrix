#include "termatrix/render.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "termatrix/glyphs.h"
#include "termatrix/palette.h"

static void set_error(char *error, size_t error_size, const char *format, ...) {
    va_list args;

    if (error == NULL || error_size == 0U) {
        return;
    }
    va_start(args, format);
    (void)vsnprintf(error, error_size, format, args);
    va_end(args);
}

static bool buffer_reserve(tm_buffer *buffer, size_t extra, char *error, size_t error_size) {
    size_t needed;
    size_t new_capacity;
    char *new_data;

    if (extra > SIZE_MAX - buffer->length) {
        set_error(error, error_size, "out of memory: frame would exceed the addressable size");
        return false;
    }
    needed = buffer->length + extra;
    if (needed <= buffer->capacity) {
        return true;
    }
    new_capacity = buffer->capacity > 0U ? buffer->capacity : 4096U;
    while (new_capacity < needed) {
        if (new_capacity > SIZE_MAX / 2U) {
            new_capacity = needed;
            break;
        }
        new_capacity *= 2U;
    }
    new_data = realloc(buffer->data, new_capacity);
    if (new_data == NULL) {
        set_error(error, error_size, "out of memory: failed to grow frame buffer to %zu bytes",
                  new_capacity);
        return false;
    }
    buffer->data = new_data;
    buffer->capacity = new_capacity;
    return true;
}

static bool buffer_append(tm_buffer *buffer, const char *data, size_t length, char *error,
                          size_t error_size) {
    if (!buffer_reserve(buffer, length, error, error_size)) {
        return false;
    }
    if (length > 0U) {
        memcpy(buffer->data + buffer->length, data, length);
        buffer->length += length;
    }
    return true;
}

static bool buffer_append_text(tm_buffer *buffer, const char *text, char *error,
                               size_t error_size) {
    return buffer_append(buffer, text, strlen(text), error, error_size);
}

static bool append_style(tm_buffer *buffer, bool bold, int color, char *error, size_t error_size) {
    char sequence[32];
    int written;

    if (bold) {
        written = snprintf(sequence, sizeof(sequence), "\x1b[0;1;38;5;%dm", color);
    } else {
        written = snprintf(sequence, sizeof(sequence), "\x1b[0;38;5;%dm", color);
    }
    if (written < 0 || (size_t)written >= sizeof(sequence)) {
        set_error(error, error_size, "internal error: failed to format a color sequence");
        return false;
    }
    return buffer_append(buffer, sequence, (size_t)written, error, error_size);
}

void tm_renderer_init(tm_renderer *renderer) {
    if (renderer == NULL) {
        return;
    }
    renderer->buffer.data = NULL;
    renderer->buffer.length = 0U;
    renderer->buffer.capacity = 0U;
}

void tm_renderer_destroy(tm_renderer *renderer) {
    if (renderer == NULL) {
        return;
    }
    free(renderer->buffer.data);
    renderer->buffer.data = NULL;
    renderer->buffer.length = 0U;
    renderer->buffer.capacity = 0U;
}

static bool append_glyph(tm_buffer *buffer, uint32_t codepoint, char *error, size_t error_size) {
    char encoded[5];
    size_t length = tm_utf8_encode(codepoint, encoded);

    if (length == 0U) {
        encoded[0] = '?';
        length = 1U;
    }
    return buffer_append(buffer, encoded, length, error, error_size);
}

static int trail_level(int age, int length) {
    int level;

    if (length <= 1) {
        return 0;
    }
    level = (age - 1) * TM_PALETTE_LEVELS / (length - 1);
    if (level < 0) {
        return 0;
    }
    if (level >= TM_PALETTE_LEVELS) {
        return TM_PALETTE_LEVELS - 1;
    }
    return level;
}

bool tm_render_frame(tm_renderer *renderer, const tm_rain *rain, bool bold, char *error,
                     size_t error_size) {
    int row;
    int col;
    int previous_color = -1;
    bool previous_bold = false;

    if (renderer == NULL || rain == NULL) {
        set_error(error, error_size, "internal error: renderer and rain must not be NULL");
        return false;
    }
    if (rain->rows < 1 || rain->cols < 1 || rain->columns == NULL) {
        set_error(error, error_size, "internal error: cannot render an empty rain state");
        return false;
    }
    renderer->buffer.length = 0U;
    if (!buffer_append_text(&renderer->buffer, "\x1b[H", error, error_size)) {
        return false;
    }
    for (row = 0; row < rain->rows; row += 1) {
        if (row > 0 && !buffer_append(&renderer->buffer, "\r\n", 2U, error, error_size)) {
            return false;
        }
        for (col = 0; col < rain->cols; col += 1) {
            tm_rain_cell cell;
            bool cell_bold = false;
            int color;
            const unsigned char *palette;

            if (!tm_rain_cell_at(rain, col, row, &cell)) {
                if (!buffer_append(&renderer->buffer, " ", 1U, error, error_size)) {
                    return false;
                }
                continue;
            }
            palette = tm_palette_levels(cell.palette);
            if (cell.age == 0) {
                cell_bold = bold;
                color = bold ? TM_PALETTE_HEAD_COLOR : (int)palette[0];
            } else {
                color = (int)palette[trail_level(cell.age, cell.length)];
            }
            if (color != previous_color || cell_bold != previous_bold) {
                if (!append_style(&renderer->buffer, cell_bold, color, error, error_size)) {
                    return false;
                }
                previous_color = color;
                previous_bold = cell_bold;
            }
            if (!append_glyph(&renderer->buffer, cell.glyph, error, error_size)) {
                return false;
            }
        }
    }
    return buffer_append_text(&renderer->buffer, "\x1b[0m", error, error_size);
}
