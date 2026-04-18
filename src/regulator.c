#include <math.h>
#include "regulator.h"
#include "detecteur.h"
#include "motors.h"

#define GOAL_DISTANCE_MM        100.0f
#define ERROR_THRESHOLD_MM      5.0f
#define KP                      2.0f
#define MAX_MOTOR_SPEED         300

static bool enabled_regulator = false;

static int16_t p_regulator(float distance_mm, float goal_mm) {
    float error = distance_mm - goal_mm;
    float speed = 0.0f;

    // zone morte pour éviter de bouger tout le temps
    if (fabsf(error) < ERROR_THRESHOLD_MM) {
        return 0;
    }

    speed = KP * error;

    // saturation
    if (speed > MAX_MOTOR_SPEED) {
        speed = MAX_MOTOR_SPEED;
    } else if (speed < -MAX_MOTOR_SPEED) {
        speed = -MAX_MOTOR_SPEED;
    }

    return (int16_t)speed;
}


static THD_WORKING_AREA(waRegulatorThd, 256);
static THD_FUNCTION(RegulatorThd, arg) {
    (void)arg;
    chRegSetThreadName("Regulator");

    systime_t time;
    int16_t speed = 0;
    uint16_t dist = 0;

    while (true) {
        time = chVTGetSystemTime();

        dist = detecteur_get_distance_mm();

        if (enabled_regulator && dist > 0) {
            speed = p_regulator((float)dist, GOAL_DISTANCE_MM);

            right_motor_set_speed(speed);
            left_motor_set_speed(speed);

            chprintf((BaseSequentialStream*)&SD3, "dist=%d mm, speed=%d\r\n",dist);
            chprintf((BaseSequentialStream*)&SD3, "dist=%d mm, speed=%d\r\n",speed);
        } else {
            right_motor_set_speed(0);
            left_motor_set_speed(0);
        }

        chThdSleepUntilWindowed(time, time + MS2ST(100));
    }
}

void regulator_start(void){ 
    chThdCreateStatic(waRegulatorThd, sizeof(waRegulatorThd), NORMALPRIO, RegulatorThd, NULL);
}

void set_enabled_regulator(bool enable) {
    enabled_regulator = enable;
}

void toggle_enabled_regulator(void) {
    enabled_regulator = !enabled_regulator;
}



