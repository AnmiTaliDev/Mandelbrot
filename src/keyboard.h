#ifndef KEYBOARD_H
#define KEYBOARD_H

void keyboard_init(void);
int  keyboard_take_zoom_delta(void);
void keyboard_take_pan(int *steps_x, int *steps_y);
int  keyboard_paused(void);

#endif
