#ifndef LE1PRO_COLOUR_H
#define LE1PRO_COLOUR_H

#include <stdint.h>

#define COLOUR_RED 0
#define COLOUR_YELLOW 1
#define COLOUR_GREEN 2
#define COLOUR_COUNT 3

typedef struct ColourState {
    int index;
    unsigned int taps;
} ColourState;

void colour_state_init(ColourState *state);
/* Advance red -> yellow -> green -> red and increment the tap count. */
void colour_state_advance(ColourState *state);
void colour_rgb(int index, uint8_t *r, uint8_t *g, uint8_t *b);
const char *colour_name(int index);

#endif
