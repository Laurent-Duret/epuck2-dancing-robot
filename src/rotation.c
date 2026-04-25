#include <ch.h>
#include <hal.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <motors.h>
#include "rotation.h"
#include "regulator.h"
#include "Semaphore_and_mutex.h"
#include "topics.h"
#include <chprintf.h>
#include <usbcfg.h>



static THD_WORKING_AREA(waRotationThd, 256);
static THD_WORKING_AREA(waRotationRxThd, 256);


// static void rotate_robot(int16_t angle_deg){
//     if(angle_deg == 0){
//         return;
//     }


//     int32_t left_start  = left_motor_get_pos();
//     int32_t right_start = right_motor_get_pos();

//     int32_t target_steps = (int32_t)(fabsf((float)angle_deg) * STEPS_PER_DEG);

//     // Convention choisie :
//     // angle positif -> rotation à gauche
//     // angle négatif -> rotation à droite
//     if(angle_deg > 0){
//         left_motor_set_speed(-ROTATION_SPEED);
//         right_motor_set_speed(ROTATION_SPEED);
//     } else {
//         left_motor_set_speed(ROTATION_SPEED);
//         right_motor_set_speed(-ROTATION_SPEED);
//     }

//     while(true){
//         int32_t dl = abs(left_motor_get_pos() - left_start);
//         int32_t dr = abs(right_motor_get_pos() - right_start);
//         int32_t avg = (dl + dr) / 2;

//         if(avg >= target_steps){
//             break;
//         }

//         chThdSleepMilliseconds(10);
//     }

//     left_motor_set_speed(0);
//     right_motor_set_speed(0);

//     // petite pause pour stabiliser
//     chThdSleepMilliseconds(200);

//     target_angle_deg = 0;
// }

static int16_t pi_angle_regulator(float angle_error_deg){
    static float sum_error = 0.0f;
    float turn = 0.0f;
    
    if (fabsf(angle_error_deg) < ANGLE_DIFF_LIMIT) {
         sum_error = 0.0f;
         return 0;
    }

    sum_error += angle_error_deg;

    // anti-windup
    if (sum_error > MAX_SUM_ANGLE_ERROR) {
        sum_error = MAX_SUM_ANGLE_ERROR;
    } else if (sum_error < -MAX_SUM_ANGLE_ERROR) {
        sum_error = -MAX_SUM_ANGLE_ERROR;
    }

    turn = KP_ANGLE * angle_error_deg + KI_ANGLE * sum_error;

     // saturation
    if (turn > MAX_TURN_SPEED) {
        turn = MAX_TURN_SPEED;
    } else if (turn < -MAX_TURN_SPEED) {
        turn = -MAX_TURN_SPEED;
    }

    return (int16_t)turn;
}


static int16_t clamp_motor_speed(int16_t speed) {
    if (speed > MOTOR_SPEED_LIMIT) {
        return MOTOR_SPEED_LIMIT;
    } else if (speed < -MOTOR_SPEED_LIMIT) {
        return -MOTOR_SPEED_LIMIT;
    }
    return speed;
}

// fonction appelée dans FSM qui fait suivi optimal avec regulateur PI (je tourne et avance)
void rotation_and_tracking(int16_t base_speed, int16_t angle_error_deg) {
    int16_t turn = pi_angle_regulator((float)angle_error_deg);

    int16_t left_speed  = clamp_motor_speed(base_speed - turn);
    int16_t right_speed = clamp_motor_speed(base_speed + turn);

    left_motor_set_speed(left_speed);
    right_motor_set_speed(right_speed);
}

// fonction appelé dans le cas je tourne mais n'avance pas pendant en même temps (première version avec calcul exact de nombre_step)
// qu'on va finalement abandonner, RIP


// static THD_FUNCTION(RotationThd, arg){
//     (void)arg;
//     chRegSetThreadName("Rotation");

//     while(true){
//         chBSemWait(&rotation_sem);
//         int16_t angle = target_angle_deg;

//         if(angle != 0. ){
//             chMtxLock(&motors_mutex);
//             rotate_robot(angle);
//             chMtxUnlock(&motors_mutex);
//         }

        
//     }
// }



//  fonction simulation dans terminal, après viendra directement du son (audio_process), on la supprimera, juste pour moi
// pour vérifier
static THD_FUNCTION(RotationRxThd, arg){
    (void)arg;
    chRegSetThreadName("RotationRX");

    char rx_buf[RX_BUFFER_SIZE];
    uint8_t idx = 0;

    static audio_direction_msg_t audio_msg = {
        .sound_detected = false,
        .angle_deg = 0,
    };

    while(true){
        char c = (char)chSequentialStreamGet((BaseSequentialStream*)&SD3);

        if(c == '\r' || c == '\n'){
            if(idx > 0){
                rx_buf[idx] = '\0';

                if(rx_buf[0] == 'A'){
                    int angle = atoi(&rx_buf[1]);

                    audio_msg.angle_deg = (int16_t)angle;

                   
                }
                else if(rx_buf[0] == 'S'){
                    int sound = atoi(&rx_buf[1]);

                    audio_msg.sound_detected = (sound != 0);

                }

                messagebus_topic_publish(&audio_direction_topic, &audio_msg, sizeof(audio_msg));
                chprintf((BaseSequentialStream*)&SD3, "PUBLISH sound=%d angle=%d\r\n", audio_msg.sound_detected,
                audio_msg.angle_deg);

                idx = 0;
            }
        }
        else{
            if(idx < (RX_BUFFER_SIZE - 1)){
                rx_buf[idx++] = c;
            }
        }
    }
}


void rotation_start(void){
    //chThdCreateStatic(waRotationThd, sizeof(waRotationThd), NORMALPRIO+1, RotationThd, NULL);

    chThdCreateStatic(waRotationRxThd, sizeof(waRotationRxThd), NORMALPRIO, RotationRxThd, NULL);
}














































