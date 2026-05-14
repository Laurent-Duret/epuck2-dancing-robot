#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <audio/microphone.h>
#include <usbcfg.h>
#include <motors.h>

#include "main.h"
#include "detecteur.h"
#include "micro_processing.h"
#include "fsm.h"
#include "topics.h"
#include "bus_and_mutex.h"

int main(void){
    
    /*Initialisation de ChibiOS et du hardware*/
    halInit();
    chSysInit();
    mpu_init();

    /*Initialisation périphériques*/
    usb_start();
    motors_init(); 
    mic_start(&micro_data);

    /*Initialisation topic et bus*/
    bus_init();
    topics_init();  

    /*Démarrage des threads*/
    detecteur_start();
    fsm_start();

    while(true){    
        chThdSleepMilliseconds(1000);
    }
}

/*Protection de la pile - anti corruption*/
#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;

void __stack_chk_fail(void){
    chSysHalt("Stack smashing detected");
}





