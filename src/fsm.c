#include <ch.h>
#include <motors.h>

#include "fsm.h"
#include "topics.h"
#include "bus_and_mutex.h"
#include "commande_moteur.h"

#define BASE_SPEED  900

static robot_state current_state = STATE_SLEEP;

static THD_WORKING_AREA(waFSMThd, 256);

/************** DÉCLARATION THREAD FSM **************/
static THD_FUNCTION(FSMThd, arg) {
    (void)arg;
    chRegSetThreadName("FSM");

    systime_t time;

    /**** Rénitialisation des paramètres ****/
    messagebus_topic_t *audio_topic = NULL;
    messagebus_topic_t *distance_topic = NULL;
    audio_direction_msg_t audio_msg = {
        .sound_detected = false,
        .angle_deg = 0,
    };
    uint16_t dist = 0;

    while (true) {
        time = chVTGetSystemTime();

        if (distance_topic == NULL) {
            distance_topic = messagebus_find_topic(&bus, "/distance");
        }

        if (distance_topic != NULL) {
            messagebus_topic_read(distance_topic, &dist, sizeof(dist));            
        }

        if (audio_topic == NULL) {
            audio_topic = messagebus_find_topic(&bus, "/audio_direction");  
        }

        if (audio_topic != NULL) {
            messagebus_topic_read(audio_topic, &audio_msg, sizeof(audio_msg));            
        }
       

        bool sound_detected = audio_msg.sound_detected;
        int16_t angle_deg = audio_msg.angle_deg;
        

        switch (current_state) {
            /* État repos : moteurs arrêtés en attendant un son ou un obstacle proche */
            case STATE_SLEEP:    
                left_motor_set_speed(0);
                right_motor_set_speed(0);
                
                if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                    current_state = STATE_DISTANCE_REGULATION;
                } else if (sound_detected) {
                    current_state = STATE_TRACK_SOURCE;
                }
                break;
            /* État tracking : Suivi de source sonore*/
            case STATE_TRACK_SOURCE: 
                /*La distance est prioritaire*/
                if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                    current_state = STATE_DISTANCE_REGULATION;
                    break;
                }

                if (!sound_detected) {
                    current_state = STATE_SLEEP;
                    break;
                }

                rotation_and_tracking(BASE_SPEED, angle_deg);
                break;
            /* État régulation de distance */
            case STATE_DISTANCE_REGULATION: 
                if (sound_detected && distance_is_in_dance_window(dist)) {
                    current_state = STATE_DANCE;
                    break;
                }
                
                if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                    distance_regulation(dist);
                } else {
                    if (sound_detected) {
                        current_state = STATE_TRACK_SOURCE;
                    } else {
                        current_state = STATE_SLEEP;
                    }
                }
                break;
            /* État danse */
            case STATE_DANCE:  
                // Si le son disparaît, on interrompt la danse.
                // Mais si le robot est encore trop proche, on retourne en régulation distance,
                if (!sound_detected) {
                    dance_reset();
                    
                    if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                        current_state = STATE_DISTANCE_REGULATION;
                    } else {
                        current_state = STATE_SLEEP;
                    }
                    
                    break;
                }
               
                bool dance_finished = dance_step();
                
                /* 
                * Lorsque la séquence complète est terminée, la FSM décide
                * si le robot recommence à danser ou revient vers un autre état.
                */

                if (dance_finished) {
                    if (sound_detected && distance_is_in_dance_window(dist)) {
                        current_state = STATE_DANCE;
                    } else if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                        current_state = STATE_DISTANCE_REGULATION;
                    } else if (sound_detected) {
                        current_state = STATE_TRACK_SOURCE;
                    } else {
                        current_state = STATE_SLEEP;
                    }
                }

                break;
                
            default:
                current_state = STATE_SLEEP;
                break;
        }

        /*Sleep périodique pour garantir une FSM stable à 10 Hz*/
        chThdSleepUntilWindowed(time, time + MS2ST(100));
    }
}

/*Lancement thread FSM*/
void fsm_start(void) {
    chThdCreateStatic(waFSMThd, sizeof(waFSMThd), NORMALPRIO, FSMThd, NULL);
}


