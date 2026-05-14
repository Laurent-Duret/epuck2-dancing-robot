#include <hal.h>
#include "bus_and_mutex.h"

/*initialisation du bus et déclaration des mutex*/
messagebus_t bus;
static MUTEX_DECL(bus_lock);
static CONDVAR_DECL(bus_condvar);

void bus_init(void) {
    messagebus_init(&bus, &bus_lock, &bus_condvar);
}

