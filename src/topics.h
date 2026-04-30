#ifndef TOPICS_H
#define TOPICS_H

#include <stdint.h>
#include <stdbool.h>
#include <msgbus/messagebus.h>

typedef struct {
    bool sound_detected;
    int16_t angle_deg;
} audio_direction_msg_t;

typedef struct {
    uint16_t dist_mm;
} distance_msg_t;

/*********INCLUDE TOPICS*********/
extern messagebus_topic_t audio_direction_topic;
extern messagebus_topic_t distance_topic;



/*********FUNCTIONS DECLARATION*********/
void topics_init(void);
#endif

