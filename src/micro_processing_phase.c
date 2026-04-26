#include <ch.h>
#include <hal.h>
#include <usbcfg.h>
#include <chprintf.h>
#include <motors.h>
#include <audio/microphone.h>
#include <arm_math.h>

#include "main.h"
#include "micro_processing_phase.h"
<<<<<<< HEAD
=======
#include "topic.h"
>>>>>>> MicrophonesProcessing

//tout les buffers pour stocker les données des micros
static float micLeft_cmplx_input[2 * FFT_SIZE];
static float micRight_cmplx_input[2 * FFT_SIZE];
static float micFront_cmplx_input[2 * FFT_SIZE];
static float micBack_cmplx_input[2 * FFT_SIZE];

<<<<<<< HEAD
//Partie réelle et imaginaire des signaux transormés dans le domaine de Fourrier
static float sig_re = 0.;
static float sig_im = 0.;
static float magnitude = 0.;
static float phase = 0.;

static float angle = 0.;
static float angle_LR = 0.;
static float angle_FB = 0.;

static uint16_t nb_samples = 0;

=======
static uint16_t nb_samples = 0;

float compute_RMS(float *signal, uint16_t nb_data){
    float sum = 0.;
    for (uint16_t i = 0 ; i < nb_data ; i++){
        sum += signal[i]*signal[i];
    }
    return sqrtf(sum/nb_data);
}

>>>>>>> MicrophonesProcessing
void micro_data(int16_t *data, uint16_t num_samples){

	/*
	*   On récupère 160 data toutes les 10ms (16kHz)
	*	
	*	
<<<<<<< HEAD
	*
	*/

=======
	*/
    audio_direction_msg_t angle_source = {
        .sound_detected = false,
        .angle_deg = 0.,
    };

    float angle = 0.;
    float angle_LR = 0.;
    float angle_FB = 0.;

    //check si l'amplitude du son est suffisante (=/= bruit ambiant)
    float RMS_signal = compute_RMS(data,NB_SAMPLES_10MS);
    if (RMS_signal < SOUND_TRESHOLD){
        angle_source.angle_deg = 0.
        messagebus_topic_publish(&audio_direction_topic, &angle_source, sizeof(angle_source));
        return; 
    }
    
>>>>>>> MicrophonesProcessing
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
    //Calcul de l'angle projeté sur les deux axes :
    angle_LR = estimate_projection_angle(micLeft_cmplx_input, micRight_cmplx_input, FFT_SIZE); //correspond à sin(theta)
    angle_FB = estimate_projection_angle(micFront_cmplx_input, micBack_cmplx_input, FFT_SIZE); //correspond à cos(theta)

<<<<<<< HEAD
    angle = atan2f(angle_LR, angle_FB); //angle en radian entre -pi et

=======
    angle = atan2f(angle_LR, angle_FB); //angle en radian entre -pi et pi
    float angle_deg_360 = fmodf(angle_deg + 360.0f, 360.0f); //angle en degré en 0 et 360

    //MAJ pour envoyer au topic
    angle_source.angle_deg = angle_deg_360;
    angle_source.sound = true;
    messagebus_topic_publish(&audio_direction_topic, &angle_source, sizeof(angle_source));
>>>>>>> MicrophonesProcessing
}


float estimate_projection_angle(float *sig_FFT_a, float *sig_FFT_b, uint16_t nb_sample){
    float sum_sin = 0.0f;
    float sum_cos = 0.0f;
    float sum_weight = 0.0f;
<<<<<<< HEAD
=======
    float sig_re = 0.;
    float sig_im = 0.;
    float magnitude = 0.;
    float phase = 0.;   //à définir plus proprement

>>>>>>> MicrophonesProcessing

    // Fréquence max utile : v_son / (2*d) = 343 / (2*0.06) ≈ 2858 Hz
    // Bin correspondant : f_max * N / Fs = 2858 * 256 / 16000 ≈ 45
    uint16_t k_max = (uint16_t)(FREQ_MAX_UTILE * nb_sample / FREQ_MAX);
    // Bin min (~300 Hz) pour éviter le bruit basse fréquence
    uint16_t k_min = (uint16_t)(FREQ_MIN  * nb_sample / FREQ_MAX);


    for(u_int16_t k = k_min ; k <= k_max ; k++){
        //cross-spectrum conjugué : G = X_a*conj(X_b) :
        sig_re = sig_FFT_a[2*k]*sig_FFT_b[2*k] + sig_FFT_a[2*k+1]*sig_FFT_b[2*k+1];
        sig_im = sig_FFT_a[2*k+1]*sig_FFT_b[2*k] - sig_FFT_a[2*k]*sig_FFT_b[2*k+1];

        //normalisation PHAT : G' = G/|G|
        magnitude = sqrtf(sig_re*sig_re + sig_im*sig_im) + __FLT32_EPSILON__ ;//epsilon pour éviter division par 0
        sig_re /= magnitude;
        sig_im /= magnitude;

<<<<<<< HEAD
         //calcul de la phase :
=======
        //calcul de la phase :
>>>>>>> MicrophonesProcessing
        phase = atan2f(sig_im, sig_re);

        //conversion en sin(theta)
        float freq_k = (float)k * FREQ_MAX /nb_sample;
        
        float sin_theta_k = phase * VITESSE_SON_AIR / (2.0f * PI * freq_k * DISTANCE_MIC_LR_FB);
        sin_theta_k = fmaxf(-1.0f, fminf(1.0f, sin_theta_k)); // vérifier bien le calcul est valide (clamp)}

        // Filtre : 
        sum_sin += sin_theta_k * magnitude; //sinus pondéré
        sum_weight += magnitude; //somme des poids
        
    }

    if (sum_weight < 1e-9f) return 0.0f;
    
    return sum_sin / sum_weight;  // retourne sin(theta)
    
}
