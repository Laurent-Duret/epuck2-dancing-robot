#include <ch.h>
#include <hal.h>
#include "bus.h"

messagebus_t bus;

// Mutex et condition variable associés au bus.

static MUTEX_DECL(bus_lock);
static CONDVAR_DECL(bus_condvar);

// Initialise le message bus.

void bus_init(void) {
    messagebus_init(&bus, &bus_lock, &bus_condvar);
}

