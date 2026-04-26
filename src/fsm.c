#include <ch.h>
#include <hal.h>
#include <motors.h>

#include "fsm.h"
#include "detecteur.h"
#include "Semaphore_and_mutex.h"
#include "topics.h"
#include "bus.h"
#include "rotation.h"
#include <chprintf.h>
#include <usbcfg.h>



static robot_state current_state = STATE_SLEEP;

#define BASE_SPEED              500

static THD_WORKING_AREA(waFSMThd, 256);

static THD_FUNCTION(FSMThd, arg) {
    (void)arg;
    chRegSetThreadName("FSM");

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
                rotation_and_tracking(BASE_SPEED, angle_deg);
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


