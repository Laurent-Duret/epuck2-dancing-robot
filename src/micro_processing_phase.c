#include <ch.h>
#include <hal.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <audio/microphone.h>
#include <arm_math.h>

#include "main.h"
#include "micro_processing_phase.h"

//tout les buffers pour stocker les données des micros
static float micLeft_cmplx_input[2 * FFT_SIZE];
static float micRight_cmplx_input[2 * FFT_SIZE];
static float micFront_cmplx_input[2 * FFT_SIZE];
static float micBack_cmplx_input[2 * FFT_SIZE];

//Partie réelle et imaginaire des signaux transormés dans le domaine de Fourrier
static float sig_re = 0.;
static float sig_im = 0.;
static float magnitude = 0.;
static float phase = 0.;
/*
static float micRight_re = 0.;
static float micRight_im = 0.;
static float micFront_re = 0.;
static float micFront_im = 0.;
static float micBack_re = 0.;
static float micBack_im = 0.;
*/

static float angle_source = 0.;
static float phase_diff_LR = 0.;
static float phase_diff_FB = 0.;

static uint16_t nb_samples = 0;

void micro_data(int16_t *data, uint16_t num_samples){

	/*
	*   On récupère 160 data toutes les 10ms (16kHz)
	*	
	*	
	*
	*/

    //loop to fill the buffers
	for(uint16_t i = 0 ; i < num_samples ; i+=4){

		//construct an array of complex numbers. Put 0 to the imaginary part
		micRight_cmplx_input[nb_samples] = (float)data[i + MIC_RIGHT];
		micLeft_cmplx_input[nb_samples] = (float)data[i + MIC_LEFT];
		micBack_cmplx_input[nb_samples] = (float)data[i + MIC_BACK];
		micFront_cmplx_input[nb_samples] = (float)data[i + MIC_FRONT];

		nb_samples++;

		micRight_cmplx_input[nb_samples] = 0;
		micLeft_cmplx_input[nb_samples] = 0;
		micBack_cmplx_input[nb_samples] = 0;
		micFront_cmplx_input[nb_samples] = 0;

		nb_samples++;

		//stop when buffer is full
		if(nb_samples >= (2 * FFT_SIZE)){
			break;
		}
	}

    if(nb_samples >= (2 * FFT_SIZE)){
		/*	
		*	FFT - SRP-PHAT processing
		*	
		*/

		doFFT_optimized(FFT_SIZE, micRight_cmplx_input);
		doFFT_optimized(FFT_SIZE, micLeft_cmplx_input);
		doFFT_optimized(FFT_SIZE, micFront_cmplx_input);
		doFFT_optimized(FFT_SIZE, micBack_cmplx_input);

	}
    //Calcul de la différence de phase entre chaque paire de micro
    phase_diff_LR = phase_diff(micLeft_cmplx_input, micRight_cmplx_input, FFT_SIZE);
    phase_diff_FB = phase_diff(micFront_cmplx_input, micBack_cmplx_input, FFT_SIZE);


}


float phase_diff(float *sig_FFT_a, float *sig_FFT_b, uint16_t nb_sample){
    
    for(u_int16_t k = 0 ; k <= nb_sample ; k++){
        //cross-spectrum conjugué : G = X_a*conj(X_b) :
        sig_re = sig_FFT_a[2*k]*sig_FFT_b[2*k] + sig_FFT_a[2*k+1]*sig_FFT_b[2*k+1];
        sig_im = sig_FFT_a[2*k+1]*sig_FFT_b[2*k] - sig_FFT_a[2*k]*sig_FFT_b[2*k+1];

        //normalisation PHAT : G' = G/|G|
        magnitude = sqrtf(sig_re*sig_re + sig_im*sig_im) + __FLT32_EPSILON__ ;//epsilon pour éviter division par 0
        sig_re /= magnitude;
        sig_im /= magnitude;

         //calcul de la phase :
        phase = atan2f(sig_im, sig_re);

        //conversion en sin(theta)
        float freq_k = (float)k*
    
    }
    
   

   
    return phase;
}
