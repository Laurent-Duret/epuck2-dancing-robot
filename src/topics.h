#ifndef TOPICS_H
#define TOPICS_H

#include <stdint.h>
#include <stdbool.h>
#include <msgbus/messagebus.h>


// Message publié par le traitement audio.
// sound_detected indique si une source sonore est présente.
// angle_deg donne la direction estimée de cette source par rapport au robot.

typedef struct {
    bool sound_detected;
    int16_t angle_deg;
} audio_direction_msg_t;


// Message publié par le capteur de distance.
// dist_mm correspond à la distance mesurée en millimètres.

typedef struct {
    uint16_t dist_mm;
} distance_msg_t;

// Topics globaux du message bus.
extern messagebus_topic_t audio_direction_topic;
extern messagebus_topic_t distance_topic;


// Initialise les topics et les rend visibles sur le message bus.
void topics_init(void);

#endif



