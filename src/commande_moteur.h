#ifndef COMMANDE_MOTEUR_H
#define COMMANDE_MOTEUR_H

#include <stdbool.h>
#include <stdint.h>

/* 
* Paramètres du régulateur PID de distance.
* Le robot cherche à maintenir GOAL_DISTANCE_MM face à l'obstacle/source sonore.
*/ 

#define MAX_SUM_ERROR (MOTOR_SPEED_LIMIT / KI)
#define GOAL_DISTANCE_MM        100.0f
#define ERROR_THRESHOLD_MM      5.0f
#define KP                      40.0f
#define KI                      0.1f
#define KD                      2.0f 
#define DANCE_DISTANCE_MARGIN_MM    5  //Marge de distance cible (GOAL_DISTRANCE_MM) dans laquelle le robot peut danser.

/* Paramètres liés aux rotations et au suivi angulaire*/

#define ROTATION_SPEED      800
#define STEPS_PER_DEG       3.59f //Déterminé calcul (voir rapport)
#define KP_ANGLE            20.0f
#define KI_ANGLE            0.1f
#define KD_ANGLE            2.0f   
#define ANGLE_DIFF_LIMIT    2.0f  //degré
#define MAX_TURN_SPEED      800
#define MAX_SUM_ANGLE_ERROR (MAX_TURN_SPEED / KI_ANGLE)

/*Séquence de la danse (liste d'angles)*/
#define DANCE_ANGLES_SEQUENCE {25, -50, 50, -50, 50, -50, 50, -25, -360}

/*Renvoie la taille d'un tableau*/
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0])) 

/********* DÉCLARATION DES FONCTIONS *********/

void rotation_and_tracking(int16_t base_speed, int16_t angle_error_deg); 
void distance_regulation(uint16_t dist_mm);
bool dance_step(void);
void dance_reset(void);
bool distance_is_in_dance_window(uint16_t dist_mm);

#endif /* COMMANDE_MOTEUR_H */