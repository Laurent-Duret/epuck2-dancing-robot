#include <ch.h>
#include <hal.h>
#include <motors.h>

#include "fsm.h"
#include "detecteur.h"
#include "Semaphore_and_mutex.h"
#include "topics.h"
#include "bus.h"
#include "commande_moteur.h"
#include <chprintf.h>
#include <usbcfg.h>



static robot_state current_state = STATE_SLEEP;


#define BASE_SPEED              900   // Vitesse de base utilisée lorsque le robot avance vers la source sonore.

static THD_WORKING_AREA(waFSMThd, 256);
// Thread principal de comportement du robot.
// La FSM lit les données publiées sur le message bus :
// direction sonore - distance obstacle/source
// Elle choisit ensuite l'état du robot :
// sleep, suivi de source, régulation distance ou danse.

static THD_FUNCTION(FSMThd, arg) {
    (void)arg;
    chRegSetThreadName("FSM");
    
    // Les topics sont recherchés une seule fois, puis réutilisés.
    // Tant que les topics ne sont pas disponibles, la FSM continue de s'exécuter
    // avec les valeurs par défaut (dist = 0, sound_detected = false),
    // ce qui maintient le robot en état STATE_SLEEP de manière sûre.
    systime_t time;

    messagebus_topic_t *audio_topic = NULL;
    messagebus_topic_t *distance_topic = NULL;
    

    audio_direction_msg_t audio_msg = {
        .sound_detected = false,
        .angle_deg = 0,
    };

    distance_msg_t distance_msg = {
        .dist_mm = 0,
    };

    while (true) {
        time = chVTGetSystemTime();

        if (distance_topic == NULL) {
             distance_topic = messagebus_find_topic(&bus, "/distance");
             chprintf((BaseSequentialStream*)&SD3,
             "FSM FIND distance: %s\r\n",
             distance_topic ? "FOUND" : "NULL");
        }

        if (distance_topic != NULL) {
            //messagebus_topic_read(distance_topic, &distance_msg, sizeof(distance_msg));
            bool dist_ok = messagebus_topic_read(distance_topic,
                                         &distance_msg,
                                         sizeof(distance_msg));
            chprintf((BaseSequentialStream*)&SD3,
             "FSM READ distance: ok=%d dist=%d\r\n",
             dist_ok,
             distance_msg.dist_mm);
        }

        uint16_t dist = distance_msg.dist_mm;

        
        //TEMPORAIRE 
        //Pour l'instant, on simule "son détecté" depuis terminal
        // Mais plus tard, ça viendra du thread audio.
        if (audio_topic == NULL) {
            audio_topic = messagebus_find_topic(&bus, "/audio_direction");  
            chprintf((BaseSequentialStream*)&SD3,
             "FSM FIND audio: %s\r\n",
             audio_topic ? "FOUND" : "NULL");
        }

        if (audio_topic != NULL) {
            //messagebus_topic_read(audio_topic, &audio_msg, sizeof(audio_msg));    
            bool audio_ok = messagebus_topic_read(audio_topic,
                                          &audio_msg,
                                          sizeof(audio_msg));
            chprintf((BaseSequentialStream*)&SD3,
             "FSM READ audio: ok=%d sound=%d angle=%d state=%d\r\n",
             audio_ok,
             audio_msg.sound_detected,
             audio_msg.angle_deg,
             current_state);
        }
       

        bool sound_detected = audio_msg.sound_detected;
        int16_t angle_deg = audio_msg.angle_deg;
        

        switch (current_state) {

            case STATE_SLEEP:    // État repos : moteurs arrêtés en attendant un son ou un obstacle proche.
                chMtxLock(&motors_mutex);
                left_motor_set_speed(0);
                right_motor_set_speed(0);
                chMtxUnlock(&motors_mutex);



                if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                    current_state = STATE_DISTANCE_REGULATION;
                } else if (sound_detected) {
                    current_state = STATE_TRACK_SOURCE;
                }
                break;

            case STATE_TRACK_SOURCE: //Suivi de source sonore. La distance est prioritaire : 
                                     //si le robot devient trop proche de la source sonore on passe en régulation (distance)
                if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                    current_state = STATE_DISTANCE_REGULATION;
                    break;
                }

                if (!sound_detected) {
                    current_state = STATE_SLEEP;
                    break;
                }

                chMtxLock(&motors_mutex);
                rotation_and_tracking(BASE_SPEED, angle_deg);
                chMtxUnlock(&motors_mutex);

                break;

            case STATE_DISTANCE_REGULATION: // Régulation de distance.
                                            // Si le robot est à la bonne distance (intervalle autour de distance de sécurité 
                                            //souhaitée) et que le son est encore présent, il peut passer en état danse.
                if (sound_detected && distance_is_in_dance_window(dist)) {
                    current_state = STATE_DANCE;
                    break;
                }
                
                if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                    chMtxLock(&motors_mutex);
                    distance_regulation(dist);
                    chMtxUnlock(&motors_mutex);
                } else {
                    if (sound_detected) {
                        current_state = STATE_TRACK_SOURCE;
                    } else {
                        current_state = STATE_SLEEP;
                    }
                }
                break;

            case STATE_DANCE:
                
                // Si le son disparaît, on interrompt la danse.
                // Mais si le robot est encore trop proche, on retourne en régulation distance,
                // pas directement en sleep.
                if (!sound_detected) {
                    chMtxLock(&motors_mutex);
                    dance_reset();
                    chMtxUnlock(&motors_mutex);
                    
                    if (dist > 0 && dist < REGULATOR_ACTIVATION_DISTANCE_MM) {
                        current_state = STATE_DISTANCE_REGULATION;
                    } else {
                        current_state = STATE_SLEEP;
                    }
                    
                    break;
                }

                
                chMtxLock(&motors_mutex);
                // À chaque cycle FSM, dance_step() fait progresser la rotation actuellement en cours dans la chorégraphie.
                // Elle retourne true uniquement quand toute la liste d'angles
                // a été exécutée une fois.
                bool dance_finished = dance_step();
                chMtxUnlock(&motors_mutex);
                
                // Lorsque la séquence complète est terminée, la FSM décide
                // si le robot recommence à danser ou revient vers un autre état.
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
        //important ici de faire un sleep_windowed parce que FSM doit être périodique
        //on veut une période stable
        //La période de la FSM a été fixée à 100 ms, soit une fréquence d’exécution de 10 Hz. 
        //Cette valeur est un bon compromis entre réactivité et stabilité du comportement (tatonnement) 
        //Avec une période de 200 ms, le robot réagit trop lentement aux changements de distance ou de direction sonore
        //ce qui rend le suivi moins précis. À l’inverse, avec une période de 50 ms, les commandes moteurs 
        //sont mises à jour trop fréquemment par rapport à la dynamique mécanique du robot et au temps de réponse des capteurs
        //ce qui rend le comportement plus brusque et moins stable. Cette fréquence est donc aussi celle des deux régulateurs PI
        //son choix importe également (freq d'échantillonnage change efficacité du régulateur)
        chThdSleepUntilWindowed(time, time + MS2ST(100));
    }
}


// Lance la thread de la machine à états.
void fsm_start(void) {
    chThdCreateStatic(waFSMThd, sizeof(waFSMThd), NORMALPRIO, FSMThd, NULL);
}


