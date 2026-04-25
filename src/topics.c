#include <ch.h>
#include <hal.h>

#include "bus.h"
#include "topics.h"

messagebus_topic_t audio_direction_topic;
messagebus_topic_t distance_topic;


static MUTEX_DECL(audio_direction_topic_lock);
static CONDVAR_DECL(audio_direction_topic_condvar);


static MUTEX_DECL(distance_topic_lock);
static CONDVAR_DECL(distance_topic_condvar);

static audio_direction_msg_t audio_direction_buffer;
static distance_msg_t distance_buffer;

void topics_init(void) {

    messagebus_topic_init(&audio_direction_topic, &audio_direction_topic_lock, &audio_direction_topic_condvar,  &audio_direction_buffer,
                          sizeof(audio_direction_msg_t));

    messagebus_advertise_topic(&bus, &audio_direction_topic, "/audio_direction");

    messagebus_topic_init(&distance_topic, &distance_topic_lock, &distance_topic_condvar, &distance_buffer, sizeof(distance_msg_t));

    messagebus_advertise_topic(&bus, &distance_topic, "/distance");
}


