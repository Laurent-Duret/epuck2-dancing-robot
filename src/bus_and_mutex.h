#ifndef BUS_AND_MUTEX_H
#define BUS_AND_MUTEX_H

#include <msgbus/messagebus.h>
#include <ch.h>

/*initialisation du bus*/
extern messagebus_t bus;
void bus_init(void);

#endif /* BUS_AND_MUTEX_H */

