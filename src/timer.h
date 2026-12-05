/* timer.h - Programmable interval timer (PIT) driving the scheduler */
#ifndef TIMER_H
#define TIMER_H

void timer_init(int hz);          /* Start the timer interrupt at hz ticks per second */
unsigned int timer_ticks(void);   /* Ticks since timer_init() */

#endif
