#ifndef MICRO_PROCESSING_H
#define MICRO_PROCESSING_H

#define NB_SAMPLES_10MS 160
#define SOUND_TRESHOLD 1300    //seuil détection du son (déterminé empiriquement)
#define VITESSE_SON_AIR 340000  //mm/s
#define DISTANCE_MIC_LR_FB 60   //mm
#define FFT_SIZE 256            //Taille des buffers dont on fait la FFT (arm_cfft_f32 n'accepte que des puissances de 2)
#define FREQ_MAX 16000          //Hz
#define FREQ_MIN 300            //Hz
#define FREQ_MAX_UTILE 2858     //Hz


/***********************DÉCLARATION DES FONCTIONS***********************/
float compute_RMS(int16_t *signal, uint16_t nb_data);
void micro_data(int16_t *data, uint16_t num_samples);
float estimate_projection_angle(float *sig_FFT_a, float *sig_FFT_b, uint16_t nb_sample);

#endif /* MICRO_PROCESSING_H */
