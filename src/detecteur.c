#include <ch.h>

#include "detecteur.h"
#include <sensors/VL53L0X/VL53L0X.h>
#include "leds.h"
#include "topics.h"

static uint16_t dist = 0;

static THD_WORKING_AREA(waDetecteurThd, 256);

/* Lecture de distance */
static THD_FUNCTION(DetecteurThd, arg) {
    (void)arg;
    chRegSetThreadName("Detecteur");

    while (true) {

        //Lecture de la distance en mm via le capteur TOF
        dist = VL53L0X_get_dist_mm();

        uint16_t dist_mm = dist;

        //Publication de la distance sur le topic
        messagebus_topic_publish(&distance_topic, &dist_mm, sizeof(dist_mm));

        //LED ON/OFF
        if ((dist > 0) && (dist < DIST_THRESHOLD_MM)) {
            set_led(LED1, 1);
        } else {
            set_led(LED1, 0);
        }
        //Période de mesure : 100 ms (10 Hz)
        chThdSleepMilliseconds(100);
    }
}

//Initialise le TOF et démarre la thread détecteur
void detecteur_start(void) {
    VL53L0X_start();
    chThdCreateStatic(waDetecteurThd, sizeof(waDetecteurThd), NORMALPRIO, DetecteurThd, NULL);
}