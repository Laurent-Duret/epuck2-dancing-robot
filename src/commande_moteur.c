#include <ch.h>
#include <hal.h>
#include <math.h>
#include <chprintf.h>
#include <motors.h>
#include "leds.h"
#include "detecteur.h"
#include "commande_moteur.h"
#include "mutex.h"
#include "fsm.h"
#include "bus.h"
#include "topics.h"


// Variables internes utilisées pour gérer la danse
// Elles gardent l'état courant de la chorégraphie entre deux appels de dance_step().

static uint8_t dance_angle_index = 0;
static bool dance_led_state = false;
static bool rotation_started = false;
static int32_t rotation_left_start = 0;
static int32_t rotation_right_start = 0;
static int32_t rotation_target_steps = 0;


// Régulateur PI de distance.
// L'erreur est positive si le robot est trop loin, négative s'il est trop proche.

static int16_t pi_distance_regulator(float distance_mm, float goal_mm) {
    float error = distance_mm - goal_mm;
    static float old_error = 0.0f;
    float speed = 0.0f;
    static float sum_error = 0.0f;

    if (fabsf(error) < ERROR_THRESHOLD_MM) {
        return 0;
    }

    sum_error += error;

    // anti-windup
    if (sum_error > MAX_SUM_ERROR) {
        sum_error = MAX_SUM_ERROR;
    } else if (sum_error < -MAX_SUM_ERROR) {
        sum_error = -MAX_SUM_ERROR;
    }

    speed = KP * error + KI * sum_error + KD * (error - old_error);
    
    // saturation
    uint16_t limit_speed = 1000;
    if (speed > limit_speed) {
        speed = limit_speed;
    } else if (speed < -limit_speed) {
        speed = -limit_speed;
    }

    old_error = error;

    return (int16_t)speed;
}

// Applique la régulation de distance aux deux moteurs.
// Même vitesse sur les deux roues : le robot avance ou recule en ligne droite.

void distance_regulation(uint16_t dist_mm) {
    int16_t speed = pi_distance_regulator((float)dist_mm, GOAL_DISTANCE_MM);

    left_motor_set_speed(speed);
    right_motor_set_speed(speed);
}




// Régulateur PI angulaire.
// Calcule une vitesse différentielle pour corriger l'orientation du robot.

static int16_t pi_angle_regulator(float angle_error_deg){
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


// Limite une consigne moteur dans les bornes autorisées.

static int16_t clamp_motor_speed(int16_t speed) {
    if (speed > MOTOR_SPEED_LIMIT) {
        return MOTOR_SPEED_LIMIT;
    } else if (speed < -MOTOR_SPEED_LIMIT) {
        return -MOTOR_SPEED_LIMIT;
    }
    return speed;
}


// Suivi de source sonore.
// Le robot avance avec une vitesse de base et corrige sa trajectoire
// selon l'erreur angulaire estimée par les microphones.

void rotation_and_tracking(int16_t base_speed, int16_t angle_error_deg) {
    int16_t turn = pi_angle_regulator((float)angle_error_deg);

    int16_t left_speed  = clamp_motor_speed(base_speed - turn);
    int16_t right_speed = clamp_motor_speed(base_speed + turn);

    left_motor_set_speed(left_speed);
    right_motor_set_speed(right_speed);
}





/******************* PARTIE CONCERNANT L'ETAT "DANSER"***********************/





// Effectue progressivement UNE rotation vers un angle donné.
// Cette fonction ne bloque pas : elle ne fait pas toute la rotation d'un coup.
// Elle est appelée périodiquement par la FSM.
// Au premier appel pour un angle donné, elle mémorise la position de départ
// des moteurs, calcule le nombre de steps à parcourir et lance les moteurs.
// Aux appels suivants, elle regarde si les moteurs ont parcouru assez de steps.
// Quand l'angle demandé est atteint, elle arrête les moteurs et retourne true.
// Donc : true = cet angle est terminé, false = cet angle est encore en cours.

static bool rotate_robot_step(int16_t angle_deg){

    if(angle_deg == 0){
        return true;
    }

    if (!rotation_started) {
        rotation_left_start  = left_motor_get_pos();
        rotation_right_start = right_motor_get_pos();

        rotation_target_steps = (int32_t)(fabsf((float)angle_deg) * STEPS_PER_DEG);
        // Convention choisie :
        // angle positif -> rotation à gauche
        // angle négatif -> rotation à droite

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



// Effectue progressivement UNE étape de la chorégraphie.
// La chorégraphie est une liste d'angles à faire dans l'ordre.
// À chaque appel, la fonction avance l'angle courant (via rotate_robot_step),
// puis elle rend immédiatement la main à la FSM (non bloquant)
// Quand cet angle est terminé, elle passe à l'angle suivant de la liste.
// Elle retourne true seulement quand TOUS les angles de la liste ont été faits,
// c'est-à-dire quand un cycle complet de danse est terminé.

bool dance_step(void) {
    static const int16_t dance_angles[] = {25, -50, 50, -50, 50, -50, 50, -25, 0, -360};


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
   

// Réinitialise complètement l'état interne de la danse.
// Utilisé si la danse est interrompue ou lorsqu'on veut repartir du début.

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



// Vérifie si la distance est dans la fenêtre autorisant la danse.

bool distance_is_in_dance_window(uint16_t dist_mm) {
    if (dist_mm == 0) {
        return false;
    }

    return ((dist_mm > (GOAL_DISTANCE_MM - DANCE_DISTANCE_MARGIN_MM)) &&
           (dist_mm < (GOAL_DISTANCE_MM + DANCE_DISTANCE_MARGIN_MM)));
}






















