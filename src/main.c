#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <arm_math.h>

#include "main.h"

#include "detecteur.h"
#include "regulator.h"
#include "rotation.h"
#include "Semaphore_and_mutex.h"
#include "fsm.h"
#include "topics.h"
#include "bus.h"


static void serial_start(void){
    static SerialConfig ser_cfg = {
        115200,
        0,
        0,
        0,
    };

    sdStart(&SD3, &ser_cfg);
}


int main(void){

    halInit();
    chSysInit();
    mpu_init();



    //starts the serial communication
    serial_start();
    //starts the USB communication
    usb_start();
    
    //inits the motors
    motors_init();

    bus_init();
    topics_init();  

    detecteur_start();
    regulator_start();
    rotation_start();
    fsm_start();

    while(true){
    switch (current_state) {
        case SLEEP:
            // robot immobile en attente d'une détection de son
            enable_regulator(STOP); //met le régulateur en sleep
            enable_TOF(STOP); //met le TOF en sleep
            left_motor_set_speed(STOP);
            right_motor_set_speed(STOP);
            enable_rotation(STOP);

            break;
        case SEARCH_DIRECTION:
            if (audio_amplitude() < TRESHOLD) {
                current_state = SLEEP;
                break;
            }           
            enable_rotation(START);
            if (has_turned()) {
                current_state = MOVE;
            }
            
            break;
        case MOVE:
            // avancer
            if (audio_amplitude() < TRESHOLD) {
                current_state = SLEEP;
                break;
            }
            enable_regulator(START); //sortir la tâche du régulateur du sleep
            enable_TOF(START); // sortir la tâche du TOF de sleep
            
            chThdSleepMilliseconds(100); //avance pendant au moins 100ms. Évite de changer constamment d'angle
            if(!similar_angle(rotation_get_target_angle(), rotation_get_target_angle_old())){
                current_state = SEARCH_DIRECTION;
                enable_regulator(STOP); //met le régulateur en sleep
                enable_TOF(STOP); //met le TOF en sleep
            }

            break;
    }    
        chThdSleepMilliseconds(1000);
    }

}

#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;

void __stack_chk_fail(void){
    chSysHalt("Stack smashing detected");
}


