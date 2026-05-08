#ifndef BUS_AND_MUTEX_H
#define BUS_AND_MUTEX_H

#include <msgbus/messagebus.h>
#include <ch.h>

// Déclaration globale du message bus.
// Le bus est le "canal de communication" entre les threads.
// Tous les topics y sont enregistrés

extern messagebus_t bus;

// Déclaration globale du mutex des moteurs
extern mutex_t motors_mutex;

/*********FUNCTIONS DECLARATION*********/
void bus_init(void);

#endif

