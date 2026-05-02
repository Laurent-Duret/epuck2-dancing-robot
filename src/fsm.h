#ifndef FSM_H
#define FSM_H

// distance seuil (en mm) en dessous de laquelle le robot active la régulation (distance) pour éviter de s'approcher trop près
#define REGULATOR_ACTIVATION_DISTANCE_MM 150.0


// 4 états de notre FSM
typedef enum {
    STATE_SLEEP,
    STATE_TRACK_SOURCE,
    STATE_DISTANCE_REGULATION,
    STATE_DANCE
} robot_state;


/*********FUNCTIONS DECLARATION*********/
void fsm_start(void);

#endif

