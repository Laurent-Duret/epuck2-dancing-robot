#ifndef ROTATION_H
#define ROTATION_H

#include <stdint.h>
#include <stdbool.h>


#define ROTATION_SPEED      200
#define STEPS_PER_DEG       3.59f
#define RX_BUFFER_SIZE      16

#define KP_ANGLE            8.0f
#define KI_ANGLE            0.02f
#define ANGLE_DIFF_LIMIT    2.0f
#define MAX_TURN_SPEED      100
#define MAX_SUM_ANGLE_ERROR (MAX_TURN_SPEED / KI_ANGLE)

void rotation_start(void);
void rotation_set_target_angle_deg(int16_t angle_deg);
int16_t rotation_get_target_angle_deg(void);
void rotation_set_sound_detected(bool detected);
bool rotation_get_sound_detected(void);


// tracking fluide : avance + corrige angle
void rotation_and_tracking(int16_t base_speed);

#endif






