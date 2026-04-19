#include <ch.h>
#include <hal.h>
#include "Semaphore_and_mutex.h"



//semaphore
BSEMAPHORE_DECL(rotation_sem, TRUE);

//mutex
MUTEX_DECL(motors_mutex);



