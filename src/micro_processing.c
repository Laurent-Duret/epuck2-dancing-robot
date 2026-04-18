#include <ch.h>
#include <hal.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <audio/microphone.h>
#include <arm_math.h>

#include "audio_processing.h"
#include "main.h"
#include "fft.h"
#include "communications.h"
#include "micro_processing.h"

//all usefull microphones data buffers
static float micLeft_data[FFT_SIZE];
static float micRight_data[FFT_SIZE];
static float micFront_data[FFT_SIZE];
static float micBack_data[FFT_SIZE];

static int16_t time_delay = 0;

void micro_data(int16_t *data, uint16_t num_samples){

	/*
	*
	*	We get 160 samples per mic every 10ms => 16kHz
	*	on récupère les données des micros, on fait la corrélation entre LEFT et RIGHT
	*	puis on compare le micro Back et Left 
	*
	*/
    int16_t right[NB_SAMPLES_10MS], left[NB_SAMPLES_10MS];

    for (int n = 0; n < NB_SAMPLES_10MS; n++) {
        right[n] = data[4*n + 0];
        left[n]  = data[4*n + 1];
    }

    time_delay = estimate_delay(right, left, NB_SAMPLES_10MS);

}

int16_t estimate_delay(int16_t *signal_a, int16_t *signal_b, uint16_t nb_data) {
   // compute cross_correlation between 2 discrete signals containing nb_data data
   // retourne le délai approximatif entre les 2 signaux 

    int max_tau = 5; //à définir !! prendre en compte la différence maximum attendue du son capté entre les 2 micros espacés de 60mm
    int32_t best_score = INT32_MIN;
    int16_t best_tau = 0;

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