#ifndef FSM_H
#define FSM_H


#define REGULATOR_ACTIVATION_DISTANCE_MM 200.0

typedef enum {
    STATE_SLEEP,
    STATE_TRACK_SOURCE
} robot_state;


void fsm_start(void);




#endif