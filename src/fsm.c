#include <ch.h>
#include <hal.h>
#include <motors.h>

#include "fsm.h"
#include "detecteur.h"
#include "Semaphore_and_mutex.h"



static robot_state current_state = STATE_SLEEP;

#define BASE_SPEED              500

static THD_WORKING_AREA(waFSMThd, 256);

static THD_FUNCTION(FSMThd, arg) {
    (void)arg;
    chRegSetThreadName("FSM");

    systime_t time;

    while (true) {
        time = chVTGetSystemTime();

        uint16_t dist = detecteur_get_distance_mm();

        
        //TEMPORAIRE 
        //Pour l'instant, on simule "son détecté" depuis terminal
        // Mais plus tard, ça viendra du thread audio.
        bool sound_detected = rotation_get_sound_detected();

        switch (current_state) {

            case STATE_SLEEP:
                chMtxLock(&motors_mutex);
                left_motor_set_speed(0);
                right_motor_set_speed(0);
                chMtxUnlock(&motors_mutex);

                if (sound_detected) {
                    current_state = STATE_TRACK_SOURCE;
                }
                break;

            case STATE_TRACK_SOURCE:
                if (!sound_detected) {
                    current_state = STATE_SLEEP;
                    break;
                }

                
                //Si on est proche de la source/obstacle,
                //on laisse le régulateur distance prendre la main.
                // Donc ici la FSM ne commande PAS les moteurs.
                if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                    break;
                }

                
                //Sinon, on avance.
                // left = base + angle
                // right = base - angle
                //et angle proviendra du calcul fait après FFT
                chMtxLock(&motors_mutex);
                rotation_and_tracking(BASE_SPEED);
                chMtxUnlock(&motors_mutex);

                break;

            default:
                current_state = STATE_SLEEP;
                break;
        }
        //important ici de faire un sleep_windowed parce que FSM doit être périodique
        //on veut une période stable
        chThdSleepUntilWindowed(time, time + MS2ST(100));
    }
}

void fsm_start(void) {
    chThdCreateStatic(waFSMThd, sizeof(waFSMThd), NORMALPRIO, FSMThd, NULL);
}


