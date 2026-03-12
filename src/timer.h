#ifndef TIMER_H
#define TIMER_H

void timer7_start(void);
void timer4_PWM_start(uint16_t value_comp);
void timer4_set_duty_cycle(float percentage);
#endif /* TIMER_H */
