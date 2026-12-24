/**
 * @file    agricore_bist.c
 * @brief   Module 4: Bit-exact C99 implementation of 6-Class Raw-Waveform BIST.
 *          Matches MATLAB classify_bist_window() thresholds & feature pipeline:
 *            1) Open-Wire  (> 2.90 V for >= 3 samples via 100k bias)
 *            2) Short-GND  (< 0.15 V for >= 3 samples)
 *            3) EMI Spike  (5-tap moving median + 6.5 * MAD > 0.22 V)
 *            4) Stuck-At   (8-sample sliding std < 0.0025 V)
 *            5) Gain Drift (16-sample OLS slope > 0.0065 V/s & net shift > 0.10 V)
 *            6) Normal
 */
#include "agricore_bist.h"
#include <math.h>
#include <string.h>

/* Small insertion sort for <= 40 floats (deterministic, zero heap) */
static void sort_floats(float *arr, size_t n)
{
    for (size_t i = 1U; i < n; ++i) {
        float key = arr[i];
        size_t j = i;
        while (j > 0U && arr[j - 1U] > key) {
            arr[j] = arr[j - 1U];
            --j;
        }
        arr[j] = key;
    }
}

static float median_copy(const float *src, size_t n)
{
    float tmp[AGRI_BIST_WIN_LEN];
    if (n == 0U || n > AGRI_BIST_WIN_LEN) { return 0.0f; }
    memcpy(tmp, src, n * sizeof(float));
    sort_floats(tmp, n);
    if ((n & 1U) != 0U) {
        return tmp[n / 2U];
    }
    return 0.5f * (tmp[n / 2U - 1U] + tmp[n / 2U]);
}

void agri_bist_init(agri_bist_ch_t *ch)
{
    if (!ch) { return; }
    memset(ch, 0, sizeof(*ch));
    ch->last_class = BIST_CLASS_NORMAL;
    ch->is_healthy = 1U;
}

void agri_bist_push_sample(agri_bist_ch_t *ch, float v_adc)
{
    if (!ch) { return; }
    ch->buf[ch->head] = v_adc;
    ch->head = (uint8_t)((ch->head + 1U) % AGRI_BIST_WIN_LEN);
    if (ch->count < AGRI_BIST_WIN_LEN) {
        ch->count++;
    }
}

agri_bist_class_t agri_bist_classify_window(const float *win, size_t len, uint8_t *det_index)
{
    if (!win || len != AGRI_BIST_WIN_LEN) {
        if (det_index) { *det_index = 0U; }
        return BIST_CLASS_NORMAL;
    }

    /* 1. Hard physical rail check: Open-Wire (> 2.90 V) & Short-to-GND (< 0.15 V) */
    uint8_t open_cnt = 0U, short_cnt = 0U;
    uint8_t first_open = 0U, first_short = 0U;
    for (size_t i = 0U; i < len; ++i) {
        if (win[i] > 2.90f) {
            if (open_cnt == 0U) { first_open = (uint8_t)i; }
            open_cnt++;
        }
        if (win[i] < 0.15f) {
            if (short_cnt == 0U) { first_short = (uint8_t)i; }
            short_cnt++;
        }
    }
    if (open_cnt >= 3U) {
        if (det_index) { *det_index = first_open; }
        return BIST_CLASS_OPEN;
    }
    if (short_cnt >= 3U) {
        if (det_index) { *det_index = first_short; }
        return BIST_CLASS_SHORT;
    }

    /* 2. EMI Spike detector: 5-tap centered moving median + robust MAD */
    float res_sp[AGRI_BIST_WIN_LEN];
    for (size_t i = 0U; i < len; ++i) {
        size_t lo = (i >= 2U) ? (i - 2U) : 0U;
        size_t hi = ((i + 2U) < len) ? (i + 2U) : (len - 1U);
        float med = median_copy(&win[lo], hi - lo + 1U);
        res_sp[i] = fabsf(win[i] - med);
    }
    float mad_r = 1.4826f * median_copy(res_sp, len);
    if (mad_r < 0.015f) { mad_r = 0.015f; }
    float sp_thresh = 6.5f * mad_r;
    if (sp_thresh < 0.22f) { sp_thresh = 0.22f; }

    for (size_t i = 0U; i < len; ++i) {
        if (res_sp[i] > sp_thresh) {
            if (det_index) { *det_index = (uint8_t)i; }
            return BIST_CLASS_SPIKE;
        }
    }

    /* 3. Stuck-At detector: 8-sample sliding unbiased sample standard deviation < 0.0025 V */
    for (size_t k = 7U; k < len; ++k) {
        float sum = 0.0f;
        for (size_t j = k - 7U; j <= k; ++j) {
            sum += win[j];
        }
        float mean = sum * 0.125f;
        float var_num = 0.0f;
        for (size_t j = k - 7U; j <= k; ++j) {
            float d = win[j] - mean;
            var_num += d * d;
        }
        float sd = sqrtf(var_num / 7.0f);
        if (sd < 0.0025f) {
            if (det_index) { *det_index = (uint8_t)k; }
            return BIST_CLASS_STUCK;
        }
    }

    /* 4. Gain Drift detector: 16-sample OLS slope on tail + net shift vs first 8 samples */
    const size_t tail_n = 16U;
    const size_t tail_start = len - tail_n;
    /* Precomputed for t = 1..16: mean_t = 8.5, sum((t - 8.5)^2) = 340.0 */
    const float mean_t = 8.5f;
    const float den_t  = 340.0f;
    float sum_y = 0.0f;
    for (size_t i = 0U; i < tail_n; ++i) {
        sum_y += win[tail_start + i];
    }
    float mean_y = sum_y / (float)tail_n;
    float num_cov = 0.0f;
    for (size_t i = 0U; i < tail_n; ++i) {
        float dt = (float)(i + 1U) - mean_t;
        num_cov += dt * (win[tail_start + i] - mean_y);
    }
    float slope = num_cov / den_t;

    float head_avg = 0.0f, tail_avg = 0.0f;
    for (size_t i = 0U; i < 8U; ++i) { head_avg += win[i]; }
    for (size_t i = len - 6U; i < len; ++i) { tail_avg += win[i]; }
    head_avg /= 8.0f;
    tail_avg /= 6.0f;

    if (fabsf(slope) > 0.0065f && fabsf(tail_avg - head_avg) > 0.10f) {
        if (det_index) { *det_index = (uint8_t)(tail_start + 6U); }
        return BIST_CLASS_DRIFT;
    }

    if (det_index) { *det_index = 0U; }
    return BIST_CLASS_NORMAL;
}

uint8_t agri_bist_evaluate_channel(agri_bist_ch_t *ch)
{
    if (!ch || ch->count < AGRI_BIST_WIN_LEN) {
        return 1U; /* Warmup: assume healthy until window fills */
    }
    float ordered[AGRI_BIST_WIN_LEN];
    for (size_t i = 0U; i < AGRI_BIST_WIN_LEN; ++i) {
        size_t idx = ((size_t)ch->head + i) % AGRI_BIST_WIN_LEN;
        ordered[i] = ch->buf[idx];
    }
    ch->last_class = agri_bist_classify_window(ordered, AGRI_BIST_WIN_LEN, NULL);
    /* Normal or isolated transient Spike can be filtered; hard faults gate EKF R_k -> inf */
    ch->is_healthy = (ch->last_class == BIST_CLASS_NORMAL) ? 1U : 0U;
    return ch->is_healthy;
}
