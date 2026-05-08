#include <hal.h>
#include "bus_and_mutex.h"

messagebus_t bus;

// Mutex et condition variable associés au bus.

static MUTEX_DECL(bus_lock);
static CONDVAR_DECL(bus_condvar);


//mutex
MUTEX_DECL(motors_mutex);

// Initialise le message bus.

void bus_init(void) {
    messagebus_init(&bus, &bus_lock, &bus_condvar);
}

