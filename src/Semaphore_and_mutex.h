#ifndef SEMAPHORE_AND_MUTEX_H
#define SEMAPHORE_AND_MUTEX_H

#include <ch.h>


extern mutex_t motors_mutex;
extern binary_semaphore_t rotation_sem;
extern binary_semaphore_t angle_update_sem;


#endif

