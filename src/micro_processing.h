#ifndef MICRO_PROCESSING
#define MICRO_PROCESSING

#define NB_SAMPLES_10MS 160

#define SOUND_START_TRESHOLD   350   // seuil bas pour démarrer facilement (déterminé empiriquement)
#define SOUND_KEEP_TRESHOLD    1500   // seuil plus strict quand le robot roule (déterminé empirquement)
#define SOUND_LOST_LIMIT       3     // nombre d'appels consécutifs (10 ms chacun --> micro_data ) 
                                     //sans son valide avant de considérer le son perdu (donc 3*10 = 30 ms ici)
#define VITESSE_SON_AIR 340000 //mm/s
#define DISTANCE_MIC_LR_FB 60 //mm
#define FFT_SIZE 256 //Taille des buffers dont on fait la FFT (arm_cfft_f32 n'accepte que des puissances de 2)
#define FREQ_MAX 16000 //éphémère !!! trouver la vraie info !!!
#define FREQ_MIN 300
#define FREQ_MAX_UTILE 2858 //Hz


/*********FUNCTIONS DECLARATION*********/
float compute_RMS(int16_t *signal, uint16_t nb_data);
void micro_data(int16_t *data, uint16_t num_samples);
float estimate_projection_angle(float *sig_FFT_a, float *sig_FFT_b, uint16_t nb_sample);
bool update_sound_detection(float rms_signal);

#endif /* MICRO_PROCESSING */
