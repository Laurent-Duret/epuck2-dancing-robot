#define NB_SAMPLES_10MS 160
#define VITESSE_SON_AIR 340000 //mm/s
#define DISTANCE_MIC_LR 60 //mm

void micro_data(int16_t *data, uint16_t num_samples);
//void cross_correlation(int16_t *signal_a, int16_t *signal_b, uint16_t nb_data);
int16_t estimate_delay(int16_t *signal_a, int16_t *signal_b, uint16_t nb_data);