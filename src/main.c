#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <audio/microphone.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <arm_math.h>

#include "main.h"

#include "detecteur.h"
#include "commande_moteur.h"
#include "micro_processing.h"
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
    
    //Initialisation bas niveau de ChibiOS et du hardware.
    halInit();
    chSysInit();
    mpu_init();



    //starts the serial communication
    serial_start();
    //starts the USB communication
    usb_start();
    
    //inits the motors
    motors_init(); 
    //Initialisation du message bus et des topics utilisés pour échanger
    //les données entre threads
    bus_init();
    topics_init();  

    //starts all mics, micro_data is the callback function when 10ms of data is captured.
    mic_start(&micro_data);

    //Démarrage des threads principaux
    detecteur_start();
    fsm_start();

    while(true){
    
        chThdSleepMilliseconds(1000);
    }
}

#define STACK_CHK_GUARD 0xe2dee396
uintptr_t __stack_chk_guard = STACK_CHK_GUARD;

void __stack_chk_fail(void){
    chSysHalt("Stack smashing detected");
}





