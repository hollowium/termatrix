#include "cmatrix/palette.h"

static const unsigned char PALETTES[CM_PALETTE_COUNT][CM_PALETTE_LEVELS] = {
    {47, 41, 35, 29, 23, 22},       /* green */
    {196, 160, 124, 88, 52, 52},    /* red */
    {21, 27, 20, 19, 18, 17},       /* blue */
    {51, 45, 39, 33, 26, 25},       /* cyan */
    {201, 165, 129, 93, 56, 53},    /* magenta */
    {226, 220, 184, 142, 100, 58},  /* yellow */
    {231, 255, 254, 250, 245, 240}, /* white */
};

const unsigned char *cm_palette_levels(int palette) {
    if (palette < 0 || palette >= CM_PALETTE_COUNT) {
        return PALETTES[0];
    }
    return PALETTES[palette];
}
