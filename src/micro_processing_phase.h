#define NB_SAMPLES_10MS 160
#define VITESSE_SON_AIR 340000 //mm/s
#define DISTANCE_MIC_LR 60 //mm
#define FFT_SIZE 256 //Taille des buffers dont on fait la FFT (arm_cfft_f32 n'accepte que des puissances de 2)

void micro_data(int16_t *data, uint16_t num_samples);
//void cross_correlation(int16_t *signal_a, int16_t *signal_b, uint16_t nb_data);
int16_t estimate_delay(int16_t *signal_a, int16_t *signal_b, uint16_t nb_data);
float phase_diff(float *sig_FFT_a, float *sig_FFT_b, uint16_t nb_sample);