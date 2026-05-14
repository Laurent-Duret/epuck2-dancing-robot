#ifndef COMMANDE_MOTEUR_H
#define COMMANDE_MOTEUR_H

#include <stdbool.h>
#include <stdint.h>

// Paramètres du régulateur PI de distance.
// Le robot cherche à maintenir GOAL_DISTANCE_MM face à l'obstacle/source sonore.

#define MAX_SUM_ERROR (MOTOR_SPEED_LIMIT / KI)
#define GOAL_DISTANCE_MM        100.0f
#define ERROR_THRESHOLD_MM      5.0f
#define KP                      40.0f
#define KI                      0.1f
#define KD                      2.0f 

// Paramètres liés aux rotations et au suivi angulaire (régulateur PI également mais pour suivi fluide)
// STEPS_PER_DEG convertit un angle demandé en nombre de pas moteur

#define ROTATION_SPEED      800
#define STEPS_PER_DEG       3.59f // Déterminé par un calcul précis (voir rapport)
#define KP_ANGLE            20.0f
#define KI_ANGLE            0.1f
#define KD_ANGLE            2.0f 
#define ANGLE_DIFF_LIMIT    2.0f
#define MAX_TURN_SPEED      800
#define MAX_SUM_ANGLE_ERROR (MAX_TURN_SPEED / KI_ANGLE)


#define DANCE_DISTANCE_MARGIN_MM    5  // Marge autour de la distance cible dans laquelle le robot peut danser.
                                       // GOAL_DISTANCE_MM + ou - DANCE_DISTANCE_MARGIN_MM.

// Séquence de la danse (liste d'angles qu'on peut changer librement)
#define DANCE_ANGLES_SEQUENCE {25, -50, 50, -50, 50, -50, 50, -25, -360}


#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0])) // Calcule le nombre d'éléments du tableau statique (suite d'angles).
                                                         // (donne une suite de mouvement de rotation bien précise)



/*********FUNCTIONS DECLARATION*********/

// Suivi fluide de la source sonore :
// le robot avance avec une vitesse de base et corrige sa direction selon l'erreur angulaire.

void rotation_and_tracking(int16_t base_speed, int16_t angle_error_deg); 

// Régulation de distance :
// applique une même vitesse aux deux roues pour se rapprocher ou reculer
// jusqu'à atteindre la distance cible.

void distance_regulation(uint16_t dist_mm);

// Exécute une étape de la danse.
// Retourne true uniquement lorsque toute la séquence est terminée.
bool dance_step(void);

// Réinitialise la danse et arrête les moteurs.
void dance_reset(void);

// Vérifie si la distance est dans la fenêtre autorisant l'état danse.
bool distance_is_in_dance_window(uint16_t dist_mm);





#endif /* COMMANDE_MOTEUR_H */



