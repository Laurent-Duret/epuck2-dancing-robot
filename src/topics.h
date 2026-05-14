#ifndef TOPICS_H
#define TOPICS_H

#include <stdint.h>
#include <stdbool.h>
#include <msgbus/messagebus.h>

//Message publié suite au traitement audio
typedef struct {
    bool sound_detected;
    int16_t angle_deg;
} audio_direction_msg_t;

/*******DÉCLARATION ET INITIALISATION DES TOPICS*******/
extern messagebus_topic_t audio_direction_topic;
extern messagebus_topic_t distance_topic;
void topics_init(void);

#endif /* TOPICS_H */



