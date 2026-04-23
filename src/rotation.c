#include <ch.h>
#include <hal.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <motors.h>
#include "rotation.h"
#include "regulator.h"
#include "Semaphore_and_mutex.h"



static volatile int16_t target_angle_deg = 0;
static bool enabled_rotation = false;
static THD_WORKING_AREA(waRotationThd, 256);
static THD_WORKING_AREA(waRotationRxThd, 256);

static void rotate_robot(int16_t angle_deg){
    if(angle_deg == 0){
        return;
    }


    int32_t left_start  = left_motor_get_pos();
    int32_t right_start = right_motor_get_pos();

    int32_t target_steps = (int32_t)(fabsf((float)angle_deg) * STEPS_PER_DEG);

    // Convention choisie :
    // angle positif -> rotation à gauche
    // angle négatif -> rotation à droite
    if(angle_deg > 0){
        left_motor_set_speed(-ROTATION_SPEED);
        right_motor_set_speed(ROTATION_SPEED);
    } else {
        left_motor_set_speed(ROTATION_SPEED);
        right_motor_set_speed(-ROTATION_SPEED);
    }

    while(true){
        int32_t dl = abs(left_motor_get_pos() - left_start);
        int32_t dr = abs(right_motor_get_pos() - right_start);
        int32_t avg = (dl + dr) / 2;

        if(avg >= target_steps){
            break;
        }

        chThdSleepMilliseconds(10);
    }

    left_motor_set_speed(0);
    right_motor_set_speed(0);

    // petite pause pour stabiliser
    chThdSleepMilliseconds(200);

    target_angle_deg = 0;
}

static THD_FUNCTION(RotationThd, arg){
    (void)arg;
    chRegSetThreadName("Rotation");

    while(true){
        chBSemWait(&rotation_sem);
        int16_t angle = target_angle_deg;

        if((angle != 0.) && (enabled_rotation)  ){
            chMtxLock(&motors_mutex);
            rotate_robot(angle);
            chMtxUnlock(&motors_mutex);
        }

        
    }
}



static THD_FUNCTION(RotationRxThd, arg){
    (void)arg;
    chRegSetThreadName("RotationRX");

    char rx_buf[RX_BUFFER_SIZE];
    uint8_t idx = 0;

    while(true){
        char c = (char)chSequentialStreamGet((BaseSequentialStream*)&SD3);

        if(c == '\r' || c == '\n'){
            if(idx > 0){
                rx_buf[idx] = '\0';
                int angle = atoi(rx_buf);
                rotation_set_target_angle_deg((int16_t)angle);
                idx = 0;
                chBSemSignal(&rotation_sem);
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
    chThdCreateStatic(waRotationThd, sizeof(waRotationThd), NORMALPRIO+1, RotationThd, NULL);

    chThdCreateStatic(waRotationRxThd, sizeof(waRotationRxThd), NORMALPRIO, RotationRxThd, NULL);
}



void rotation_set_target_angle_deg(int16_t angle_deg){
    target_angle_deg = angle_deg;
}


int16_t rotation_get_target_angle_deg(void){
    return target_angle_deg;
}



void enable_rotation(bool enable){
    if(enable){
        enabled_rotation = true;
    }
    else{
        enabled_rotation = false;
    }
}










































