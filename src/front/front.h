#ifndef FRONT_H
#define FRONT_H

#include <stdint.h>

/* Bank front. The calls come from main memory, with interrupts on. */
void *front_init(void);                 /* the best scores of the original */
void *front_menu(void);                 /* the title, the controls and the stage: front_choice */
void *front_over(void);                 /* the end of a game: the words, and three letters */
void *front_end(void);                  /* the end of the last round */

/* Main memory. */
extern uint8_t front_choice;            /* 0 to 11 */
extern uint8_t control_set;             /* 0 keyboard, 1 Kempston, 2 and 3 the +3's joysticks */
extern uint8_t control_turned;          /* up and down change places */

uint8_t controls_read(void);            /* KEY_*, of the set that is chosen */
uint8_t key_pressed(uint8_t row, uint8_t bit);
void frame_wait(void);
void scene_look(uint8_t stage);         /* the colours and the horizon of a stage */
void scene_start(void);
void scene_pass(void);
void scene_draw(void);                  /* the picture of `world`, all of it, on `back` */
void scene_show(void);

/* Inside the bank. */
void room_draw(void);                   /* the room of the choice, over the scene on `back` */

#endif
