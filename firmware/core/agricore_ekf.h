/**
 * @file    agricore_ekf.h
 * @brief   Module 1 & 2: 4-State Coupled Soil-Root-DO-Salinity Plant Model
 *          and BIST-Gated Extended Kalman Filter with Virtual Sensor Fallback.
 */
#ifndef AGRICORE_EKF_H
#define AGRICORE_EKF_H

#include "agricore_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    agri_state_t x_hat;
    float P[AGRI_STATE_DIM][AGRI_STATE_DIM];
    agri_soil_params_t params;
    uint32_t step_count;
    uint32_t virtual_sensor_steps;
} agri_ekf_t;

/** Module 1: Nonlinear 4-state plant propagation (shared by EKF & FCS-EMPC) */
void agri_plant_step(const agri_state_t *x_in,
                     const agri_ctrl_t *u,
                     float rain_mm_h,
                     float vpd_kpa,
                     float s_irr_dsm,
                     float dt_h,
                     const agri_soil_params_t *p,
                     agri_state_t *x_out);

/** Module 1: Measurement model including FDR salinity illusion & thermal drift */
void agri_meas_predict(const agri_state_t *x,
                       float temp_c,
                       const agri_soil_params_t *p,
                       float y_out[AGRI_MEAS_DIM]);

/** Initialize EKF state and diagonal covariance P0 = diag([2.0, 4.0, 0.5, 0.5]) */
void agri_ekf_init(agri_ekf_t *ekf, const agri_state_t *x0, const agri_soil_params_t *p);

/**
 * @brief Execute one BIST-gated 4-state EKF predict + update cycle.
 *        When bist->m_theta == 0, R(0,0) -> inf and EKF seamlessly operates
 *        as a physics-constrained Virtual Soil Moisture Sensor.
 */
void agri_ekf_step(agri_ekf_t *ekf,
                   const agri_ctrl_t *u_prev,
                   const agri_meas_t *meas,
                   const agri_bist_mask_t *bist,
                   float dt_h);

#ifdef __cplusplus
}
#endif

#endif /* AGRICORE_EKF_H */
