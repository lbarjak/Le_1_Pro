#include "colour.h"

#include <stddef.h>

void colour_state_init(ColourState *state) {
    if (state != NULL) {
        state->index = COLOUR_RED;
        state->taps = 0u;
    }
}

void colour_state_advance(ColourState *state) {
    if (state != NULL) {
        state->index = (state->index + 1) % COLOUR_COUNT;
        state->taps += 1u;
    }
}

void colour_rgb(int index, uint8_t *r, uint8_t *g, uint8_t *b) {
    uint8_t rr = 0, gg = 0, bb = 0;
    switch (index) {
        case COLOUR_RED:
            rr = 255;
            break;
        case COLOUR_YELLOW:
            rr = 255;
            gg = 255;
            break;
        case COLOUR_GREEN:
            gg = 255;
            break;
        default:
            break;
    }
    if (r != NULL) *r = rr;
    if (g != NULL) *g = gg;
    if (b != NULL) *b = bb;
}

const char *colour_name(int index) {
    switch (index) {
        case COLOUR_RED:
            return "red";
        case COLOUR_YELLOW:
            return "yellow";
        case COLOUR_GREEN:
            return "green";
        default:
            return "unknown";
    }
}
