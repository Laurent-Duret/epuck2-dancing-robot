#ifndef REGULATOR_H
#define REGULATOR_H

#include <stdbool.h>


#define MAX_SUM_ERROR (MOTOR_SPEED_LIMIT / KI)
#define START 1
#define STOP 0
#define GOAL_DISTANCE_MM        100.0f
#define ERROR_THRESHOLD_MM      5.0f
#define KP                      40.0f
#define KI                      0.1f


/*********FUNCTIONS DECLARATION*********/
void regulator_start(void);



#endif /* REGULATOR_H */

