#ifndef MAIN_H
#define MAIN_H
#define TRESHOLD 1000 //AMPLITUDE à DETERMINER !

typedef enum {
    SLEEP,
    SEARCH_DIRECTION,
    MOVE,
    //DANCE
} State;
bool similar_angle(int16_t new_angle, int16_t old_angle);
State current_state;
#endif