#include <math.h>
#include <motors.h>
#include <stdlib.h>

#include "leds.h"
#include "commande_moteur.h"

/* Variables internes utilisées pour gérer la dance*/
static uint8_t dance_angle_index = 0;
static bool dance_led_state = false;
static bool rotation_started = false;
static int32_t rotation_left_start = 0;
static int32_t rotation_right_start = 0;
static int32_t rotation_target_steps = 0;

/**************************** RÉGULATION DISTANCE ******************************/

static int16_t pid_distance_regulator(float distance_mm, float goal_mm) {
    float error = distance_mm - goal_mm;
    static float old_error = 0.0f;
    float speed = 0.0f;
    static float sum_error = 0.0f;

    if (fabsf(error) < ERROR_THRESHOLD_MM) {
        return 0;
    }

    sum_error += error;

    //anti-windup
    if (sum_error > MAX_SUM_ERROR) {
        sum_error = MAX_SUM_ERROR;
    } else if (sum_error < -MAX_SUM_ERROR) {
        sum_error = -MAX_SUM_ERROR;
    }

    speed = KP * error + KI * sum_error + KD * (error - old_error);
    
    //saturation
    uint16_t limit_speed = 1000;
    if (speed > limit_speed) {
        speed = limit_speed;
    } else if (speed < -limit_speed) {
        speed = -limit_speed;
    }

    old_error = error;
    return (int16_t)speed;
}

/* Applique la régulation de distance aux deux moteurs*/
void distance_regulation(uint16_t dist_mm) {
    int16_t speed = pid_distance_regulator((float)dist_mm, GOAL_DISTANCE_MM);

    left_motor_set_speed(speed);
    right_motor_set_speed(speed);
}

/**************************** RÉGULATION TRACKING******************************/

static int16_t pid_angle_regulator(float angle_error_deg){
    static float sum_error = 0.0f;
    static float old_angle_error = 0.0f;
    float turn = 0.0f;
    
    if (fabsf(angle_error_deg) < ANGLE_DIFF_LIMIT) {
         sum_error = 0.0f;
         return 0;
    }

    sum_error += angle_error_deg;

    // anti-windup
    if (sum_error > MAX_SUM_ANGLE_ERROR) {
        sum_error = MAX_SUM_ANGLE_ERROR;
    } else if (sum_error < -MAX_SUM_ANGLE_ERROR) {
        sum_error = -MAX_SUM_ANGLE_ERROR;
    }

    turn = KP_ANGLE * angle_error_deg + KI_ANGLE * sum_error + KD_ANGLE * (angle_error_deg - old_angle_error);

     // saturation
    if (turn > MAX_TURN_SPEED) {
        turn = MAX_TURN_SPEED;
    } else if (turn < -MAX_TURN_SPEED) {
        turn = -MAX_TURN_SPEED;
    }

    old_angle_error = angle_error_deg;

    return (int16_t)turn;
}


/* Limitation de la consigne moteur */
static int16_t clamp_motor_speed(int16_t speed) {
    if (speed > MOTOR_SPEED_LIMIT) {
        return MOTOR_SPEED_LIMIT;
    } else if (speed < -MOTOR_SPEED_LIMIT) {
        return -MOTOR_SPEED_LIMIT;
    }
    return speed;
}

/* fonction principale de tracking*/
void rotation_and_tracking(int16_t base_speed, int16_t angle_error_deg) {
    int16_t turn = pid_angle_regulator((float)angle_error_deg);

    int16_t left_speed  = clamp_motor_speed(base_speed - turn);
    int16_t right_speed = clamp_motor_speed(base_speed + turn);

    left_motor_set_speed(left_speed);
    right_motor_set_speed(right_speed);
}

/**************************** DANCE ******************************/

static bool rotate_robot_step(int16_t angle_deg){

    if(angle_deg == 0){
        return true;
    }

    if (!rotation_started) {
        rotation_left_start  = left_motor_get_pos();
        rotation_right_start = right_motor_get_pos();

        rotation_target_steps = (int32_t)(fabsf((float)angle_deg) * STEPS_PER_DEG);
        /* Convention choisie :
        * angle positif -> rotation à gauche
        * angle négatif -> rotation à droite
        */ 

        if (angle_deg > 0) {
            left_motor_set_speed(-ROTATION_SPEED);
            right_motor_set_speed(ROTATION_SPEED);
        } else {
            left_motor_set_speed(ROTATION_SPEED);
            right_motor_set_speed(-ROTATION_SPEED);
        }

        rotation_started = true;
    }
    // Distance parcourue par chaque roue depuis le début de la rotation.
    int32_t dl = abs(left_motor_get_pos() - rotation_left_start);
    int32_t dr = abs(right_motor_get_pos() - rotation_right_start);
    int32_t avg = (dl + dr) / 2;
    
    if (avg >= rotation_target_steps) {
        left_motor_set_speed(0);
        right_motor_set_speed(0);

        rotation_started = false;
        return true;
    }

    return false;
}

/* Selection du prochain angle à effectuer de la dance en cours */
bool dance_step(void) {

    static const int16_t dance_angles[] = DANCE_ANGLES_SEQUENCE;
    bool rotation_done = rotate_robot_step(dance_angles[dance_angle_index]);
    
    // Clignotement de la body LED pendant la danse.
    dance_led_state = !dance_led_state;
    set_body_led(dance_led_state);

    if (rotation_done) {
        dance_angle_index++;

        if (dance_angle_index >= ARRAY_SIZE(dance_angles)) {
            dance_angle_index = 0;
            set_body_led(0);
            return true;    // danse complète terminée
        }
    }

    return false;           // danse encore en cours
}

/* Rénitialisation de la dance et arrêt des moteurs*/
void dance_reset(void) {
    dance_angle_index = 0;
    dance_led_state = false;
    rotation_started = false;
    rotation_left_start = 0;
    rotation_right_start = 0;
    rotation_target_steps = 0;
    left_motor_set_speed(0);
    right_motor_set_speed(0);
    set_body_led(0);
}

bool distance_is_in_dance_window(uint16_t dist_mm) {
    if (dist_mm == 0) {
        return false;
    }

    return ((dist_mm > (GOAL_DISTANCE_MM - DANCE_DISTANCE_MARGIN_MM)) &&
           (dist_mm < (GOAL_DISTANCE_MM + DANCE_DISTANCE_MARGIN_MM)));
}
