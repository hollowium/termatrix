#ifndef TERMATRIX_RENDER_H
#define TERMATRIX_RENDER_H

#include <stdbool.h>
#include <stddef.h>

#include "termatrix/rain.h"

/** Growable byte buffer owned by tm_renderer; freed by tm_renderer_destroy(). */
typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} tm_buffer;

/** Frame renderer. Call tm_renderer_init() before use; borrowed buffer lives until destroy. */
typedef struct {
    tm_buffer buffer;
} tm_renderer;

/** Initialise an empty renderer. */
void tm_renderer_init(tm_renderer *renderer);

/** Free the frame buffer. Safe to call more than once. */
void tm_renderer_destroy(tm_renderer *renderer);

/**
 * Render one complete ANSI frame for rain into renderer->buffer, replacing the previous
 * frame. The frame starts with cursor-home, uses 256-color SGR sequences and "\r\n"
 * between rows, does not write a newline after the last row, and ends with SGR reset.
 * Returns false and writes a reason to error on allocation failure.
 */
bool tm_render_frame(tm_renderer *renderer, const tm_rain *rain, bool bold, char *error,
                     size_t error_size);

#endif
