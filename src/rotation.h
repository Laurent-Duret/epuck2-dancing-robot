#ifndef ROTATION_H
#define ROTATION_H

#include <stdint.h>

#define ROTATION_SPEED      200
#define STEPS_PER_DEG       3.59f
#define RX_BUFFER_SIZE      16

void rotation_start(void);
void rotation_set_target_angle_deg(int16_t angle_deg);
int16_t rotation_get_target_angle_deg(void);
void enable_rotation(bool enable);

#endif






