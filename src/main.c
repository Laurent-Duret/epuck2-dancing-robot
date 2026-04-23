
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
//vérifie si l'angle recalculé est similaire à l'ancien angle, avec une intervalle [-1,1] deg A DIMENSIONNER !!
bool similar_angle(int16_t new_angle, int16_t old_angle){
    bool similar = false;
    if (abs(new_angle - old_angle) < PI/180){
        similar = true;
    }
    return(similar);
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


