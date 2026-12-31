#ifndef CMATRIX_PALETTE_H
#define CMATRIX_PALETTE_H

/** Number of fade levels in each palette, ordered from brightest trail cell to dimmest. */
#define CM_PALETTE_LEVELS 6
/** Number of selectable palettes (the color enum values index this table). */
#define CM_PALETTE_COUNT 7
/** Number of palettes used by rainbow mode (everything except white). */
#define CM_PALETTE_RAINBOW_COUNT 6
/** 256-color index used for bold stream heads. */
#define CM_PALETTE_HEAD_COLOR 15

/** Return the 6 xterm-256 color codes for a palette. Out-of-range indexes fall back to green. */
const unsigned char *cm_palette_levels(int palette);

#endif
