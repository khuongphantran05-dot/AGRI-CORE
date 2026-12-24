/**
 * @file    agricore_mpc.c
 * @brief   Module 3: Exact C99 implementation of 25-trajectory FCS-EMPC solver.
 *          Matches MATLAB solve_fcs_empc() weights and constraints 100%.
 */
#include "agricore_mpc.h"
#include "agricore_ekf.h"
#include <float.h>

static const float k_modes[AGRI_MPC_NUM_MODES][2] = {
    { 0.0f, 0.0f },  /* Mode 0: Idle */
    { 0.5f, 0.0f },  /* Mode 1: Half / Pulsed Irrigation */
    { 1.0f, 0.0f },  /* Mode 2: Full Irrigation */
    { 0.0f, 1.0f },  /* Mode 3: Active Drainage */
    { 1.0f, 1.0f }   /* Mode 4: Salt Leaching (Irrigate + Drain) */
};

static inline float fmax0(float v) { return (v > 0.0f) ? v : 0.0f; }

void agri_mpc_solve(const agri_state_t *x_hat,
                    const agri_ctrl_t *u_prev,
                    float hod_h,
                    float vpd_kpa,
                    float rain_mm_h,
                    float s_irr_dsm,
                    float dt_h,
                    const agri_soil_params_t *p,
                    agri_ctrl_t *u_opt_out,
                    float *best_cost)
{
    if (!x_hat || !u_prev || !p || !u_opt_out) { return; }

    float vpd_term = 0.75f * vpd_kpa;
    if (vpd_term > 2.0f) { vpd_term = 2.0f; }
    const float th_low = 27.2f + vpd_term;
    const float is_night = (hod_h < 5.5f || hod_h > 18.5f) ? 1.0f : 0.0f;
    const float water_unit_cost = 1.6f + 2.2f * is_night;
    const float s_src_excess = fmax0(s_irr_dsm - 1.5f);

    float best_J = FLT_MAX;
    uint8_t best_m1 = 0U;

    for (uint8_t m1 = 0U; m1 < AGRI_MPC_NUM_MODES; ++m1) {
        agri_ctrl_t u1 = { k_modes[m1][0], k_modes[m1][1], m1 };
        for (uint8_t m2 = 0U; m2 < AGRI_MPC_NUM_MODES; ++m2) {
            agri_ctrl_t u2 = { k_modes[m2][0], k_modes[m2][1], m2 };

            agri_state_t x_sim = *x_hat;
            agri_ctrl_t  u_last = *u_prev;
            float J = 0.0f;

            for (uint8_t j = 0U; j < AGRI_MPC_HORIZON; ++j) {
                const agri_ctrl_t *uj = (j < 4U) ? &u1 : &u2;
                agri_state_t x_next;
                agri_plant_step(&x_sim, uj, rain_mm_h, vpd_kpa, s_irr_dsm, dt_h, p, &x_next);
                x_sim = x_next;

                const float d_dry  = fmax0(th_low - x_sim.theta_vwc);
                const float d_wet  = fmax0(x_sim.theta_vwc - 41.0f);
                const float d_hyp  = fmax0(6.2f - x_sim.do_mgl);
                const float d_wr   = fmax0(x_sim.wr_mm - 21.0f);
                const float d_salt = fmax0(x_sim.ec_dsm - 3.6f);

                const float c_water = water_unit_cost * uj->u_irr + 0.55f * uj->u_drn;
                const float c_dry   = 18.0f * d_dry * d_dry;
                const float c_wet   = 4.5f  * d_wet * d_wet;
                const float c_hyp   = 95.0f * d_hyp * d_hyp + 4.0f * d_wr * d_wr;
                const float c_salt  = 28.0f * d_salt * d_salt;
                const float c_s_src = (x_sim.theta_vwc > 23.5f)
                                      ? (25.0f * uj->u_irr * s_src_excess)
                                      : 0.0f;

                const float du_i = uj->u_irr - u_last.u_irr;
                const float du_d = uj->u_drn - u_last.u_drn;
                const float c_sw = 2.2f * (du_i * du_i + du_d * du_d);

                J += c_water + c_dry + c_wet + c_hyp + c_salt + c_s_src + c_sw;
                u_last = *uj;
            }

            if (J < best_J) {
                best_J = J;
                best_m1 = m1;
            }
        }
    }

    u_opt_out->u_irr   = k_modes[best_m1][0];
    u_opt_out->u_drn   = k_modes[best_m1][1];
    u_opt_out->mode_id = best_m1;
    if (best_cost) { *best_cost = best_J; }
}
