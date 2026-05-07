#include <ch.h>
#include <hal.h>
#include <chprintf.h>

#include "detecteur.h"
#include <sensors/VL53L0X/VL53L0X.h>
#include "leds.h"
#include "topics.h"

#define DIST_THRESHOLD_MM 100 // seuil choisi pour allumer une LED si un obstacle est proche (robot ne doit pas être plus proche)


static uint16_t dist = 0;
static THD_WORKING_AREA(waDetecteurThd, 256);


// Thread de mesure de distance.
// Il lit périodiquement le capteur VL53L0X et publie la distance
// sur le message bus pour qu'elle soit utilisée par la FSM.

static THD_FUNCTION(DetecteurThd, arg) {
    (void)arg;
    chRegSetThreadName("Detecteur");

    while (true) {

        // Lecture de la distance en mm via le capteur TOF
        dist = VL53L0X_get_dist_mm();

        distance_msg_t msg;
        msg.dist_mm = dist;

        //Publication de la distance sur le topic "/distance".
        //Permet aux autres threads (FSM) d'accéder à cette information.

        messagebus_topic_publish(&distance_topic, &msg, sizeof(msg));

        // LED allumée si un objet est détecté à proximité (front_led)
        if ((dist > 0) && (dist < DIST_THRESHOLD_MM)) {
            set_led(LED1, 1);
        } else {
            set_led(LED1, 0);
        }

        // Période de mesure : 100 ms (10 Hz)
        chThdSleepMilliseconds(100);
    }
}




// Démarre la thread détecteur
// Initialise également le capteur de distance.

void detecteur_start(void) {

    VL53L0X_start();

    chThdCreateStatic(waDetecteurThd, sizeof(waDetecteurThd), NORMALPRIO, DetecteurThd, NULL);
}






