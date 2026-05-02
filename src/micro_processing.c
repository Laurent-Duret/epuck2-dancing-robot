#include <ch.h>
#include <hal.h>
#include <usbcfg.h>
#include <stdbool.h>
#include <chprintf.h>
#include <audio/microphone.h>
#include <arm_math.h>
#include <arm_const_structs.h> //usefull for FFT

#include "micro_processing.h"
#include "topics.h"

//tout les buffers pour stocker les données des micros
static float micLeft_cmplx_input[2 * FFT_SIZE];
static float micRight_cmplx_input[2 * FFT_SIZE];
static float micFront_cmplx_input[2 * FFT_SIZE];
static float micBack_cmplx_input[2 * FFT_SIZE];







// Met à jour la détection du son à partir du RMS.
// Détection initiale avec un seuil bas (SOUND_START_TRESHOLD)
// pour être sensible au début du son.
// Une fois détecté, un seuil plus élevé (SOUND_KEEP_TRESHOLD)
// est utilisé pour éviter que le bruit des moteurs maintienne
// la détection (ou frottement avec surface)
// La disparition du son est confirmée après plusieurs cycles
// consécutifs sans signal valide (SOUND_LOST_LIMIT).

bool update_sound_detection(float rms_signal) {
    static bool sound_state = false;
    static uint8_t lost_counter = 0;

    if (!sound_state) {
        // Robot silencieux / sleep : on veut détecter facilement le début du son
        if (rms_signal > SOUND_START_TRESHOLD) {
            sound_state = true;
            lost_counter = 0;
        }
    } else {
        // Son déjà détecté : on devient plus strict pour éviter
        // que le bruit des roues maintienne sound_detected à true
        if (rms_signal > SOUND_KEEP_TRESHOLD) {
            lost_counter = 0;
        } else {
            lost_counter++;

            if (lost_counter >= SOUND_LOST_LIMIT) {
                sound_state = false;
                lost_counter = 0;
            }
        }
    }

    return sound_state;
}


static uint16_t nb_samples = 0;

void micro_data(int16_t *data, uint16_t num_samples){

	/*
	*   Fonction de callback appelée toutes les 10ms. Donne un buffer de 160 donnés * 4 micros
	*	
	*	tout les 256 données par buffer, effectue le calcul de la position d'une source sonore à partir de la phase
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
    bool sound_state = update_sound_detection(RMS_signal);
    if (!sound_state){
        nb_samples = 0;
        angle_source.angle_deg = 0.;
        angle_source.sound_detected = false;
        
        //messagebus_topic_publish(&audio_direction_topic, &angle_source, sizeof(angle_source));
        bool published = messagebus_topic_publish(&audio_direction_topic,
                                              &angle_source,
                                              sizeof(angle_source));
        chprintf((BaseSequentialStream*)&SD3,
             "AUDIO PUB: ok=%d sound=%d angle=%d RMS=%d\r\n",
             published,
             angle_source.sound_detected,
             angle_source.angle_deg,
             (int)RMS_signal);

        return; 
    }
    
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

        /*	
		*	FFT - SRP-PHAT processing	
		*/
    if(nb_samples >= (2 * FFT_SIZE)){
		
        arm_cfft_f32(&arm_cfft_sR_f32_len1024, micRight_cmplx_input, 0, 1);
        arm_cfft_f32(&arm_cfft_sR_f32_len1024, micLeft_cmplx_input, 0, 1);
        arm_cfft_f32(&arm_cfft_sR_f32_len1024, micFront_cmplx_input, 0, 1);
        arm_cfft_f32(&arm_cfft_sR_f32_len1024, micBack_cmplx_input, 0, 1);
	}
    

    if(nb_samples < (2 * FFT_SIZE)){
        return;
    }  

    //Calcul de l'angle projeté sur les deux axes :
    angle_LR = estimate_projection_angle(micLeft_cmplx_input, micRight_cmplx_input, FFT_SIZE); //correspond à sin(theta)
    angle_FB = estimate_projection_angle(micFront_cmplx_input, micBack_cmplx_input, FFT_SIZE); //correspond à cos(theta)

    angle = atan2f(angle_LR, angle_FB); //angle en radian entre -pi et pi
    float angle_deg_360 = angle * 180.0f / PI; //angle en degré en -180 et 180

    //MAJ pour envoyer au topic
    angle_source.angle_deg = angle_deg_360;
    angle_source.sound_detected = true;
    //messagebus_topic_publish(&audio_direction_topic, &angle_source, sizeof(angle_source));
    bool published = messagebus_topic_publish(&audio_direction_topic,
                                          &angle_source,
                                          sizeof(angle_source));
    chprintf((BaseSequentialStream*)&SD3,
         "AUDIO PUB: ok=%d sound=%d angle=%d RMS=%d LR=%d FB=%d\r\n",
         published,
         angle_source.sound_detected,
         angle_source.angle_deg,
         (int)RMS_signal,
         (int)(angle_LR * 1000),
         (int)(angle_FB * 1000));

    nb_samples = 0;

}


float estimate_projection_angle(float *sig_FFT_a, float *sig_FFT_b, uint16_t nb_sample){

    float sum_sin = 0.0f;
    float sum_weight = 0.0f;

    // Fréquence max utile : v_son / (2*d) = 343 / (2*0.06) ≈ 2858 Hz
    // Bin correspondant : f_max * N / Fs = 2858 * 256 / 16000 ≈ 45
    uint16_t k_max = (uint16_t)(FREQ_MAX_UTILE * nb_sample / FREQ_MAX);
    
    // Bin min (~300 Hz) pour éviter le bruit basse fréquence
    uint16_t k_min = (uint16_t)(FREQ_MIN  * nb_sample / FREQ_MAX);


    for(u_int16_t k = k_min ; k <= k_max ; k++){
        //cross-spectrum conjugué : G = X_a*conj(X_b) :
        float sig_re = sig_FFT_a[2*k]*sig_FFT_b[2*k] + sig_FFT_a[2*k+1]*sig_FFT_b[2*k+1];
        float sig_im = sig_FFT_a[2*k+1]*sig_FFT_b[2*k] - sig_FFT_a[2*k]*sig_FFT_b[2*k+1];

        //normalisation PHAT : G' = G/|G|
        float magnitude = sqrtf(sig_re*sig_re + sig_im*sig_im) + __FLT32_EPSILON__ ; //epsilon pour éviter division par 0
        sig_re /= magnitude;
        sig_im /= magnitude;

        //calcul de la phase :
        float phase = atan2f(sig_im, sig_re);

        //conversion en sin(theta)
        float freq_k = (float)k * FREQ_MAX /nb_sample;
        
        float sin_theta_k = phase * VITESSE_SON_AIR / (2.0f * PI * freq_k * DISTANCE_MIC_LR_FB);
        sin_theta_k = fmaxf(-1.0f, fminf(1.0f, sin_theta_k)); // vérifier que le calcul est valide (clamp)

        // Filtre : 
        sum_sin += sin_theta_k; //sinus pondéré
        sum_weight += 1.0f; //somme des poids
        
    }

    if (sum_weight < 1e-9f) return 0.0f;
    
    return sum_sin / sum_weight;  // retourne sin(theta)
    
}


float compute_RMS(int16_t *signal, uint16_t nb_data){
    float sum = 0.;
    for (uint16_t i = 0 ; i < nb_data ; i++){
        float x = (float)signal[i];
        sum += x * x;
    }
    return sqrtf(sum/nb_data);
}


