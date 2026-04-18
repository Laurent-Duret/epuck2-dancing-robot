#include <ch.h>
#include <hal.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <audio/microphone.h>
#include <arm_math.h>

#include "main.h"
#include "micro_processing.h"

//all usefull microphones data buffers
static float micLeft_data[NB_SAMPLES_10MS];
static float micRight_data[NB_SAMPLES_10MS];
static float micFront_data[NB_SAMPLES_10MS];
static float micBack_data[NB_SAMPLES_10MS];

//tout les buffers pour stocker les données des micros pertinents A METTRE EN FLOAT ? COMME TP5 SOLUTION AU DESSUS ?
static int16_t right[NB_SAMPLES_10MS];
static int16_t left[NB_SAMPLES_10MS];
static int16_t back[NB_SAMPLES_10MS];

static float angle_source = 0.;
static int16_t time_delay_RL = 0;
static int16_t time_delay_RB = 0;

void micro_data(int16_t *data, uint16_t num_samples){

	/*
	*
	*	We get 160 samples per mic every 10ms => 16kHz
	*	on récupère les données des micros, on fait la corrélation entre LEFT et RIGHT
	*	puis on compare le micro Back et Left 
	*
	*/

    for (int n = 0; n < NB_SAMPLES_10MS; n++) {
        right[n] = data[4*n + MIC_RIGHT];
        left[n]  = data[4*n + MIC_LEFT];
        back[n] = data[4*n + MIC_BACK];
    }

    time_delay_RL = estimate_delay(right, left, NB_SAMPLES_10MS);
    time_delay_RB = estimate_delay(right, back, NB_SAMPLES_10MS); 

    angle_source = asin((VITESSE_SON_AIR*time_delay_RL)/DISTANCE_MIC_LR); //angle sens ANTI-trigo par rapport à la source. [-pi/2, pi/2]

    if(abs(time_delay_RB) > abs(time_delay_RL)){ //corrige l'angle pour que la source soit vers l'avant du robot
        angle_source += PI;
    }

    //make_a_turn(float angle); à implémenter. Relie un angle à tourner de la bonne valeur.
}

int16_t estimate_delay(int16_t *signal_a, int16_t *signal_b, uint16_t nb_data) {
   // compute cross_correlation between 2 discrete signals containing nb_data data
   // retourne le délai approximatif entre les 2 signaux 

    int max_tau = 5; //à définir !! prendre en compte la différence maximum attendue du son capté entre les 2 micros espacés de 60mm
    int32_t best_score = INT32_MIN;
    int16_t best_tau = 0;

    //calculer le maximum de la corrélation, renvoyer à quel décalage temporel Tau ce maximum est atteint
    for(int tau = -max_tau; tau <= max_tau; tau++) {

        int32_t score = 0; //score est la correlation calculée R(Tau)

        for(int i = 0; i < nb_data; i++) {
            int j = i + tau;

            if(j >= 0 && j < nb_data) { //on ignore les indices invalides à cause du décalage
                score += (int32_t)signal_a[i] *signal_b[j]; // cast pour éviter les dépassements de capacité (multiplication de 2 int16)
            }
        }

        if(score > best_score) {
            best_score = score;
            best_tau = tau;
        }
    }

    return best_tau;
}