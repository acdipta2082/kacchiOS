/* timer.h - Timer */
#ifndef TIMER_H
#define TIMER_H

void timer_init(int hz);          /* Start at hz ticks per second */
unsigned int timer_ticks(void);   /* Ticks so far */

#endif
