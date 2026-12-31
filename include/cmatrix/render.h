#ifndef CMATRIX_RENDER_H
#define CMATRIX_RENDER_H

#include <stdbool.h>
#include <stddef.h>

#include "cmatrix/rain.h"

/** Growable byte buffer owned by cm_renderer; freed by cm_renderer_destroy(). */
typedef struct {
    char *data;
    size_t length;
    size_t capacity;
} cm_buffer;

/** Frame renderer. Call cm_renderer_init() before use; borrowed buffer lives until destroy. */
typedef struct {
    cm_buffer buffer;
} cm_renderer;

/** Initialise an empty renderer. */
void cm_renderer_init(cm_renderer *renderer);

/** Free the frame buffer. Safe to call more than once. */
void cm_renderer_destroy(cm_renderer *renderer);

/**
 * Render one complete ANSI frame for rain into renderer->buffer, replacing the previous
 * frame. The frame starts with cursor-home, uses 256-color SGR sequences and "\r\n"
 * between rows, does not write a newline after the last row, and ends with SGR reset.
 * Returns false and writes a reason to error on allocation failure.
 */
bool cm_render_frame(cm_renderer *renderer, const cm_rain *rain, bool bold, char *error,
                     size_t error_size);

#endif
