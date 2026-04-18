#include <ch.h>
#include <hal.h>
#include <math.h>
#include <chprintf.h>
#include <motors.h>
#include "detecteur.h"
#include "regulator.h"


#define GOAL_DISTANCE_MM        100.0f
#define ERROR_THRESHOLD_MM      5.0f
#define KP                      2.0f
#define KI                      0.05f
#define MAX_MOTOR_SPEED         300
#define MAX_SUM_ERROR           (MAX_MOTOR_SPEED / KI)

static bool enabled_regulator = false;

static int16_t pi_regulator(float distance_mm, float goal_mm) {
    float error = distance_mm - goal_mm;
    float speed = 0.0f;
    static float sum_error = 0.0f;


    
    if (fabsf(error) < ERROR_THRESHOLD_MM) {
        return 0;
    }


    sum_error += error;

    // anti-windup
    if (sum_error > MAX_SUM_ERROR) {
        sum_error = MAX_SUM_ERROR;
    } else if (sum_error < -MAX_SUM_ERROR) {
        sum_error = -MAX_SUM_ERROR;
    }

    speed = KP * error + KI * sum_error;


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
            speed = pi_regulator((float)dist, GOAL_DISTANCE_MM);

            right_motor_set_speed(speed);
            left_motor_set_speed(speed);

            chprintf((BaseSequentialStream*)&SD3, "dist=%d mm, speed=%d\r\n",dist, speed);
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



