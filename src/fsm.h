#ifndef FSM_H
#define FSM_H

#define REGULATOR_ACTIVATION_DISTANCE_MM 100.0

/* États FSM */
typedef enum {
    STATE_SLEEP,
    STATE_TRACK_SOURCE,
    STATE_DISTANCE_REGULATION,
    STATE_DANCE
} robot_state;

/********* DÉCLARATION DES FONCTIONS *********/

void fsm_start(void);

#endif /* FSM_H */

