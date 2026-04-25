#include <ch.h>
#include <hal.h>
#include <math.h>
#include <chprintf.h>
#include <motors.h>
#include "detecteur.h"
#include "regulator.h"
#include "Semaphore_and_mutex.h"
#include "fsm.h"
#include "bus.h"
#include "topics.h"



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
    if (speed > MOTOR_SPEED_LIMIT) {
        speed = MOTOR_SPEED_LIMIT;
    } else if (speed < -MOTOR_SPEED_LIMIT) {
        speed = -MOTOR_SPEED_LIMIT;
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
    
    messagebus_topic_t *distance_topic = NULL;
    distance_msg_t distance_msg = {
        .dist_mm = 0,
    };

    while (true) {
        time = chVTGetSystemTime();

        if (distance_topic == NULL) {
            distance_topic = messagebus_find_topic(&bus, "/distance");
        }

        if (distance_topic != NULL) {
            messagebus_topic_read(distance_topic, &distance_msg, sizeof(distance_msg));
        }

        dist = distance_msg.dist_mm;

        if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
            speed = pi_regulator((float)dist, GOAL_DISTANCE_MM);
            chMtxLock(&motors_mutex);
            right_motor_set_speed(speed);
            left_motor_set_speed(speed);
            chMtxUnlock(&motors_mutex);
        }

        chThdSleepUntilWindowed(time, time + MS2ST(100));
        
    }
}

void regulator_start(void){ 
    chThdCreateStatic(waRegulatorThd, sizeof(waRegulatorThd), NORMALPRIO, RegulatorThd, NULL);
}












