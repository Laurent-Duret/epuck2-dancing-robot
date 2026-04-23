#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <audio/microphone.h>
#include <arm_math.h>

#include "main.h"
#include "audio_processing.h"
#include "fft.h"
#include "communications.h"


static void serial_start(void){
	static SerialConfig ser_cfg = {
	    115200,
	    0,
	    0,
	    0,
	};

	sdStart(&SD3, &ser_cfg); // UART3.
} 
//vérifie si l'angle recalculé est similaire à l'ancien angle, avec une intervalle [-1,1] deg
bool similar_angle(int16_t new_angle, int16_t old_angle){
    bool 
    return()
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
    
    while(true){
    switch (current_state) {
        case SLEEP:
            // code état idle
            if (audio_amplitude() > TRESHOLD) {
                current_state = SEARCH_DIRECTION;
            }
            break;
        case SEARCH_DIRECTION:
            if (audio_amplitude() < TRESHOLD) {
                current_state = SLEEP;
            } 
            // chercher cible
            if (has_turned()) {
                current_state = MOVE;
            }
            
            break;
        case MOVE:
            // avancer
            if (audio_amplitude() < TRESHOLD) {
                current_state = SLEEP;
            } 
            chThdSleepMilliseconds(100);
            if(similar_angle(rotation_get_target_angle(), rotation_get_target_angle_old())){
                 current_state = SEARCH_DIRECTION;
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


