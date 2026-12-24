/**
 * @file    agricore_ekf.c
 * @brief   Module 1 & 2: Exact C99 implementation of 4-state nonlinear dynamics,
 *          analytical Jacobians F_k & H_k, and BIST-gated EKF with exact 3x3
 *          innovation matrix inversion (zero malloc, deterministic FLOPs).
 */
#include "agricore_ekf.h"
#include <math.h>
#include <string.h>

static inline float fmax0(float v) { return (v > 0.0f) ? v : 0.0f; }

void agri_plant_step(const agri_state_t *x_in,
                     const agri_ctrl_t *u,
                     float rain_mm_h,
                     float vpd_kpa,
                     float s_irr_dsm,
                     float dt_h,
                     const agri_soil_params_t *p,
                     agri_state_t *x_out)
{
    const float th = x_in->theta_vwc;
    const float wr = x_in->wr_mm;
    const float o2 = x_in->do_mgl;
    const float S  = x_in->ec_dsm;

    const float u_irr = u->u_irr;
    const float u_drn = u->u_drn;

    const float I_k   = p->i_max_mm_h * u_irr;
    const float P_eff = p->eta_inf * rain_mm_h;
    const float ET_c  = p->kc_crop * 0.55f * (1.0f + 0.65f * vpd_kpa);
    const float DP_k  = p->k_perc * fmax0(th - p->theta_fc);
    const float D_act = p->q_drn_vwc * u_drn;

    float th_n = th + (100.0f / p->zr_mm) * dt_h * (I_k + P_eff - ET_c - DP_k - D_act);
    th_n = agri_clampf(th_n, 12.0f, 58.0f);

    float wr_n = wr + dt_h * (0.60f * fmax0(th_n - 42.0f) + 0.45f * rain_mm_h + 1.80f * u_irr - 1.35f - 7.50f * u_drn);
    if (wr_n < 5.0f) { wr_n = 5.0f; }

    float o2_n = o2 + 0.40f * dt_h * (8.4f - 0.16f * fmax0(wr_n - 22.0f) - o2);
    o2_n = agri_clampf(o2_n, 1.2f, 8.6f);

    float th_safe = (th > 12.0f) ? th : 12.0f;
    float salt_flux = I_k * (s_irr_dsm - S)
                    + P_eff * (p->s_rain - S)
                    + ET_c * S
                    + (1.0f - p->f_leach) * (DP_k + D_act) * S;
    float S_n = S + (100.0f / (p->zr_mm * th_safe)) * dt_h * salt_flux;
    S_n = agri_clampf(S_n, 0.1f, 12.0f);

    x_out->theta_vwc = th_n;
    x_out->wr_mm     = wr_n;
    x_out->do_mgl    = o2_n;
    x_out->ec_dsm    = S_n;
}

void agri_meas_predict(const agri_state_t *x,
                       float temp_c,
                       const agri_soil_params_t *p,
                       float y_out[AGRI_MEAS_DIM])
{
    y_out[0] = x->theta_vwc + p->alpha_ec * fmax0(x->ec_dsm - p->s0_ec) + p->beta_t * (temp_c - 25.0f);
    y_out[1] = x->do_mgl;
    y_out[2] = x->ec_dsm * (1.0f + p->c_t * (temp_c - 25.0f));
}

void agri_ekf_init(agri_ekf_t *ekf, const agri_state_t *x0, const agri_soil_params_t *p)
{
    if (!ekf || !x0) { return; }
    memset(ekf, 0, sizeof(*ekf));
    ekf->x_hat = *x0;
    if (p) {
        ekf->params = *p;
    } else {
        agri_params_load_loam_defaults(&ekf->params);
    }
    ekf->P[0][0] = 2.0f;
    ekf->P[1][1] = 4.0f;
    ekf->P[2][2] = 0.5f;
    ekf->P[3][3] = 0.5f;
}

/* Closed-form 3x3 symmetric/general matrix inverse (returns false if singular) */
static bool inv3x3(const float A[3][3], float inv[3][3])
{
    float c00 =  (A[1][1] * A[2][2] - A[1][2] * A[2][1]);
    float c01 = -(A[1][0] * A[2][2] - A[1][2] * A[2][0]);
    float c02 =  (A[1][0] * A[2][1] - A[1][1] * A[2][0]);

    float c10 = -(A[0][1] * A[2][2] - A[0][2] * A[2][1]);
    float c11 =  (A[0][0] * A[2][2] - A[0][2] * A[2][0]);
    float c12 = -(A[0][0] * A[2][1] - A[0][1] * A[2][0]);

    float c20 =  (A[0][1] * A[1][2] - A[0][2] * A[1][1]);
    float c21 = -(A[0][0] * A[1][2] - A[0][2] * A[1][0]);
    float c22 =  (A[0][0] * A[1][1] - A[0][1] * A[1][0]);

    float det = A[0][0] * c00 + A[0][1] * c01 + A[0][2] * c02;
    if (fabsf(det) < 1e-18f) {
        return false;
    }
    float idet = 1.0f / det;
    inv[0][0] = c00 * idet; inv[0][1] = c10 * idet; inv[0][2] = c20 * idet;
    inv[1][0] = c01 * idet; inv[1][1] = c11 * idet; inv[1][2] = c21 * idet;
    inv[2][0] = c02 * idet; inv[2][1] = c12 * idet; inv[2][2] = c22 * idet;
    return true;
}

void agri_ekf_step(agri_ekf_t *ekf,
                   const agri_ctrl_t *u_prev,
                   const agri_meas_t *meas,
                   const agri_bist_mask_t *bist,
                   float dt_h)
{
    if (!ekf || !u_prev || !meas || !bist) { return; }
    const agri_soil_params_t *p = &ekf->params;

    /* 1. Nonlinear State Prediction */
    agri_state_t x_pred;
    agri_plant_step(&ekf->x_hat, u_prev, meas->rain_mm_h, meas->vpd_kpa, meas->s_irr_dsm, dt_h, p, &x_pred);

    /* 2. Analytical State Jacobian F_k (4x4) */
    const float th = (ekf->x_hat.theta_vwc > 12.0f) ? ekf->x_hat.theta_vwc : 12.0f;
    const float S  = ekf->x_hat.ec_dsm;
    const float I_k   = p->i_max_mm_h * u_prev->u_irr;
    const float P_eff = p->eta_inf * meas->rain_mm_h;
    const float ET_c  = p->kc_crop * 0.55f * (1.0f + 0.65f * meas->vpd_kpa);
    const float DP_k  = p->k_perc * fmax0(th - p->theta_fc);
    const float D_act = p->q_drn_vwc * u_prev->u_drn;

    const float ind_fc  = (th > p->theta_fc) ? 1.0f : 0.0f;
    const float ind_aer = (x_pred.theta_vwc > 42.0f) ? 1.0f : 0.0f;
    const float ind_wr  = (x_pred.wr_mm > 22.0f) ? 1.0f : 0.0f;

    float F[4][4] = {
        {1.0f, 0.0f, 0.0f, 0.0f},
        {0.0f, 1.0f, 0.0f, 0.0f},
        {0.0f, 0.0f, 1.0f, 0.0f},
        {0.0f, 0.0f, 0.0f, 1.0f}
    };
    F[0][0] = 1.0f - (100.0f / p->zr_mm) * dt_h * p->k_perc * ind_fc;
    F[1][0] = 0.60f * dt_h * ind_aer * F[0][0];
    F[2][0] = -0.064f * dt_h * ind_wr * F[1][0];
    F[2][1] = -0.064f * dt_h * ind_wr;
    F[2][2] = 1.0f - 0.40f * dt_h;

    const float br = I_k * (meas->s_irr_dsm - S)
                   + P_eff * (p->s_rain - S)
                   + ET_c * S
                   + (1.0f - p->f_leach) * (DP_k + D_act) * S;
    F[3][0] = -(100.0f * dt_h / (p->zr_mm * th * th)) * br
            +  (100.0f * dt_h / (p->zr_mm * th)) * (1.0f - p->f_leach) * p->k_perc * ind_fc * S;
    F[3][3] = 1.0f + (100.0f * dt_h / (p->zr_mm * th)) * (-I_k - P_eff + ET_c + (1.0f - p->f_leach) * (DP_k + D_act));

    /* 3. Covariance Prediction: P_pred = F * P * F^T + Q */
    float FP[4][4] = {{0}};
    float P_pred[4][4] = {{0}};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            float acc = 0.0f;
            for (int k = 0; k < 4; ++k) { acc += F[i][k] * ekf->P[k][j]; }
            FP[i][j] = acc;
        }
    }
    const float Q_diag[4] = {0.06f, 0.25f, 0.02f, 0.015f};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            float acc = 0.0f;
            for (int k = 0; k < 4; ++k) { acc += FP[i][k] * F[j][k]; }
            P_pred[i][j] = acc + ((i == j) ? Q_diag[i] : 0.0f);
        }
    }

    /* 4. Measurement Prediction & Analytical Jacobian H_k (3x4) */
    float y_pred[3];
    agri_meas_predict(&x_pred, meas->temp_c, p, y_pred);

    float H[3][4] = {{0}};
    H[0][0] = 1.0f;
    H[0][3] = (x_pred.ec_dsm > p->s0_ec) ? p->alpha_ec : 0.0f;
    H[1][2] = 1.0f;
    H[2][3] = 1.0f + p->c_t * (meas->temp_c - 25.0f);

    /* BIST-Gated Measurement Noise Covariance R_k(m_k):
     * Use 1e9f (float32-safe giant variance) when channel BIST flag == 0,
     * keeping S_inn well-conditioned in single-precision IEEE-754! */
    const float R_diag[3] = {
        bist->m_theta ? (1.25f * 1.25f) : 1.0e9f,
        bist->m_do    ? (0.25f * 0.25f) : 1.0e9f,
        bist->m_ec    ? (0.12f * 0.12f) : 1.0e9f
    };

    if (bist->m_theta == 0U) {
        ekf->virtual_sensor_steps++;
    }

    /* 5. Innovation Covariance S_inn = H * P_pred * H^T + R (3x3) */
    float PHt[4][3] = {{0}};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 3; ++j) {
            float acc = 0.0f;
            for (int k = 0; k < 4; ++k) { acc += P_pred[i][k] * H[j][k]; }
            PHt[i][j] = acc;
        }
    }
    float S_inn[3][3] = {{0}};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            float acc = 0.0f;
            for (int k = 0; k < 4; ++k) { acc += H[i][k] * PHt[k][j]; }
            S_inn[i][j] = acc + ((i == j) ? R_diag[i] : 0.0f);
        }
    }

    /* 6. Kalman Gain K = PHt * inv(S_inn) (4x3) */
    float S_inv[3][3];
    if (!inv3x3(S_inn, S_inv)) {
        /* Fallback to pure prediction if numerical singularity ever occurs */
        ekf->x_hat = x_pred;
        memcpy(ekf->P, P_pred, sizeof(P_pred));
        ekf->step_count++;
        return;
    }

    float K[4][3] = {{0}};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 3; ++j) {
            float acc = 0.0f;
            for (int k = 0; k < 3; ++k) { acc += PHt[i][k] * S_inv[k][j]; }
            K[i][j] = acc;
        }
    }

    /* 7. State Update with Zeroed Innovation on Faulted Channels (extra float32 safety) */
    const float innov[3] = {
        bist->m_theta ? (meas->y_theta - y_pred[0]) : 0.0f,
        bist->m_do    ? (meas->y_do    - y_pred[1]) : 0.0f,
        bist->m_ec    ? (meas->y_ec    - y_pred[2]) : 0.0f
    };

    float xp[4] = { x_pred.theta_vwc, x_pred.wr_mm, x_pred.do_mgl, x_pred.ec_dsm };
    for (int i = 0; i < 4; ++i) {
        xp[i] += K[i][0] * innov[0] + K[i][1] * innov[1] + K[i][2] * innov[2];
    }

    ekf->x_hat.theta_vwc = agri_clampf(xp[0], 12.0f, 58.0f);
    ekf->x_hat.wr_mm     = (xp[1] > 5.0f) ? xp[1] : 5.0f;
    ekf->x_hat.do_mgl    = agri_clampf(xp[2], 1.2f, 8.6f);
    ekf->x_hat.ec_dsm    = agri_clampf(xp[3], 0.1f, 12.0f);

    /* 8. Covariance Update: P = (I - K*H) * P_pred (symmetrized) */
    float IKH[4][4];
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            float kh = K[i][0] * H[0][j] + K[i][1] * H[1][j] + K[i][2] * H[2][j];
            IKH[i][j] = ((i == j) ? 1.0f : 0.0f) - kh;
        }
    }
    float P_new[4][4];
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            float acc = 0.0f;
            for (int k = 0; k < 4; ++k) { acc += IKH[i][k] * P_pred[k][j]; }
            P_new[i][j] = acc;
        }
    }
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            ekf->P[i][j] = 0.5f * (P_new[i][j] + P_new[j][i]);
        }
    }
    ekf->step_count++;
}
