#include <ch.h>
#include <hal.h>
#include <chprintf.h>

#include "detecteur.h"
#include <sensors/VL53L0X/VL53L0X.h>
#include "leds.h"
#include "topics.h"


#define DIST_THRESHOLD_MM 100


static uint16_t dist = 0;
static thread_t *detecteurThd = NULL;
static THD_WORKING_AREA(waDetecteurThd, 256);

static THD_FUNCTION(DetecteurThd, arg) {
    (void)arg;
    chRegSetThreadName("Detecteur");

    while (chThdShouldTerminateX() == false) {
        dist = VL53L0X_get_dist_mm();
        distance_msg_t msg;
        msg.dist_mm = dist;
        messagebus_topic_publish(&distance_topic, &msg, sizeof(msg));
        chprintf((BaseSequentialStream*)&SD3, "dist = %d mm\r\n", dist);

        if ((dist > 0) && (dist < DIST_THRESHOLD_MM)) {
            set_led(LED1, 1);
        } else {
            set_led(LED1, 0);
        }

        chThdSleepMilliseconds(100);
    }

    set_led(LED1, 0);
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
    VL53L0X_stop();
}




