/**
 * @file    agricore_mpc.h
 * @brief   Module 3: Receding-Horizon Finite-Control-Set Economic MPC (FCS-EMPC)
 *          Global exhaustive evaluation of 25 2-block trajectories over Np = 8 steps.
 */
#ifndef AGRICORE_MPC_H
#define AGRICORE_MPC_H

#include "agricore_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Solve 25-trajectory FCS-EMPC optimization problem (deterministic O(1) time).
 * @param x_hat      Current 4-state EKF estimate
 * @param u_prev     Previous applied actuator command
 * @param hod_h      Hour of day [0.0 .. 24.0)
 * @param vpd_kpa    Current vapor pressure deficit (kPa)
 * @param rain_mm_h  Current rainfall intensity (mm/h)
 * @param s_irr_dsm  Source water EC (dS/m)
 * @param dt_h       Control time step (h), default 0.25 (15 min)
 * @param p          Soil physical parameters
 * @param u_opt_out  Output optimal actuator command for current step
 * @param best_cost  Optional output: optimal cost J*
 */
void agri_mpc_solve(const agri_state_t *x_hat,
                    const agri_ctrl_t *u_prev,
                    float hod_h,
                    float vpd_kpa,
                    float rain_mm_h,
                    float s_irr_dsm,
                    float dt_h,
                    const agri_soil_params_t *p,
                    agri_ctrl_t *u_opt_out,
                    float *best_cost);

#ifdef __cplusplus
}
#endif

#endif /* AGRICORE_MPC_H */
