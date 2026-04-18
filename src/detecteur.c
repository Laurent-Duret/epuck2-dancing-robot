#include <ch.h>
#include <hal.h>
#include <chprintf.h>

#include "detecteur.h"
#include "motors.h"
#include <sensors/VL53L0X/VL53L0X.h>
#include "leds.h"


#define DIST_THRESHOLD_MM 100
#define MOTOR_SPEED 200


static thread_t *detecteurThd = NULL;
static THD_WORKING_AREA(waDetecteurThd, 256);

static THD_FUNCTION(DetecteurThd, arg) {
    (void)arg;
    chRegSetThreadName("Detecteur");

    while (chThdShouldTerminateX() == false) {
        uint16_t dist = VL53L0X_get_dist_mm();
        chprintf((BaseSequentialStream*)&SD3, "dist = %d mm\r\n", dist);

        if ((dist > 0) && (dist < DIST_THRESHOLD_MM)) {
            set_led(LED1, 1);
            left_motor_set_speed(0);
            right_motor_set_speed(0);
        } else {
            set_led(LED1, 0);
            left_motor_set_speed(MOTOR_SPEED);
            right_motor_set_speed(MOTOR_SPEED);
        }

        chThdSleepMilliseconds(100);
    }

    set_led(LED1, 0);
    left_motor_set_speed(0);
    right_motor_set_speed(0);
}

void detecteur_start(void) {
    if (detecteurThd != NULL) {
        return;
    }

    VL53L0X_start();

    detecteurThd = chThdCreateStatic(waDetecteurThd, sizeof(waDetecteurThd), NORMALPRIO, DetecteurThd, NULL);
}

void detecteur_stop(void) {
    if (detecteurThd == NULL) {
        return;
    }

    chThdTerminate(detecteurThd);
    chThdWait(detecteurThd);
    detecteurThd = NULL;

    set_led(LED1, 0);
    left_motor_set_speed(0);
    right_motor_set_speed(0);
    VL53L0X_stop();
}

