#ifndef MAIN_H
#define MAIN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ch.h>
#include <hal.h>
#include <memory_protection.h>
#include <arm_math.h>
#include <motors.h>

#define TRESHOLD 1000 //AMPLITUDE à DETERMINER !!!
typedef enum {
    SLEEP,
    SEARCH_DIRECTION,
    MOVE,
    //DANCE
} State;

bool similar_angle(int16_t new_angle, int16_t old_angle);
State current_state = SLEEP;
#endif