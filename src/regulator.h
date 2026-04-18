#ifndef REGULATOR_H
#define REGULATOR_H

#include <stdbool.h>

#define GOAL_DISTANCE_MM        100.0f
#define ERROR_THRESHOLD_MM      5.0f
#define KP                      40.0f
#define KI                      0.1f


void regulator_start(void);
void set_enabled_regulator(bool enable);
void toggle_enabled_regulator(void);




#endif /* REGULATOR_H */

