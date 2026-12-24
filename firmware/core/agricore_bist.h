/**
 * @file    agricore_bist.h
 * @brief   Module 4: 6-Class Raw-Waveform BIST Classifier (Open, Short,
 *          Gain Drift, Stuck-At, EMI Spike, Normal) — zero dynamic memory.
 */
#ifndef AGRICORE_BIST_H
#define AGRICORE_BIST_H

#include "agricore_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float buf[AGRI_BIST_WIN_LEN];
    uint8_t head;
    uint8_t count;
    agri_bist_class_t last_class;
    uint8_t is_healthy;
} agri_bist_ch_t;

void agri_bist_init(agri_bist_ch_t *ch);

/** Push one 1 Hz raw ADC voltage sample (V) into ring buffer */
void agri_bist_push_sample(agri_bist_ch_t *ch, float v_adc);

/**
 * @brief Classify a complete contiguous 40-sample window.
 * @param win       Pointer to 40 voltage samples (V)
 * @param len       Window length (must be == AGRI_BIST_WIN_LEN)
 * @param det_index Optional output: 0-based index where fault was triggered
 * @return          Detected BIST class (1..6)
 */
agri_bist_class_t agri_bist_classify_window(const float *win, size_t len, uint8_t *det_index);

/** Run classification on the channel's rolling buffer (returns healthy flag 1/0) */
uint8_t agri_bist_evaluate_channel(agri_bist_ch_t *ch);

#ifdef __cplusplus
}
#endif

#endif /* AGRICORE_BIST_H */
