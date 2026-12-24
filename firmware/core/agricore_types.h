/**
 * @file    agricore_types.h
 * @brief   Core data types, physical parameters, and static bounds for AGRI-CORE
 *          Embedded C99 (zero dynamic allocation, Cortex-M33 FPU float32).
 */
#ifndef AGRICORE_TYPES_H
#define AGRICORE_TYPES_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define AGRI_STATE_DIM      (4U)   /* [theta_VWC (%), Wr (mm), DO (mg/L), EC (dS/m)] */
#define AGRI_MEAS_DIM       (3U)   /* [y_theta (%), y_DO (mg/L), y_EC (dS/m)] */
#define AGRI_CTRL_DIM       (2U)   /* [u_irr (0/0.5/1), u_drn (0/1)] */
#define AGRI_BIST_WIN_LEN   (40U)  /* 40-sample (40-s @ 1 Hz) raw ADC BIST window */
#define AGRI_MPC_HORIZON    (8U)   /* Np = 8 steps (2.0 h @ 15-min dt) */
#define AGRI_MPC_NUM_MODES  (5U)   /* 5 discrete pump/drain modes */

/** 6-Class BIST Diagnostic Classification */
typedef enum {
    BIST_CLASS_NORMAL = 1,
    BIST_CLASS_OPEN   = 2,
    BIST_CLASS_SHORT  = 3,
    BIST_CLASS_DRIFT  = 4,
    BIST_CLASS_STUCK  = 5,
    BIST_CLASS_SPIKE  = 6
} agri_bist_class_t;

/** Top-Level Safety & Operational State Machine */
typedef enum {
    AGRI_FSM_BOOT = 0,
    AGRI_FSM_BIST_CHECK,
    AGRI_FSM_NORMAL_RUN,
    AGRI_FSM_VIRTUAL_FALLBACK,   /* BIST flagged VWC fault; EKF runs virtual sensor */
    AGRI_FSM_DEGRADED_SAFE,      /* Multi-sensor fault or comms timeout */
    AGRI_FSM_HW_SAFETY_LOCKOUT   /* Hardware ACT_SAFE_OK = LOW (E-Stop or >2.80A) */
} agri_fsm_state_t;

/** Physical Soil & Sensor Calibration Parameters (Module 1) */
typedef struct {
    float zr_mm;          /* Root zone depth (mm), default 250.0 */
    float i_max_mm_h;     /* Max irrigation flux (mm/h), default 24.0 */
    float q_max_l_h;      /* Max pump flow (L/h), default 120.0 */
    float eta_inf;        /* Infiltration efficiency, default 0.80 */
    float kc_crop;        /* Crop coefficient, default 1.0 */
    float k_perc;         /* Deep percolation coeff (mm/(h*%)), default 0.0875 */
    float theta_fc;       /* Field capacity (%), default 24.0 */
    float q_drn_vwc;      /* Active drainage VWC rate (mm/h), default 1.125 */
    float f_leach;        /* Leaching efficiency, default 0.85 */
    float s_rain;         /* Rainwater EC (dS/m), default 0.05 */
    float alpha_ec;       /* FDR salinity cross-sensitivity (% VWC / (dS/m)), default 2.8 */
    float s0_ec;          /* Salinity onset threshold (dS/m), default 1.0 */
    float beta_t;         /* Uncompensated probe thermal drift (% VWC / C), default 0.14 */
    float c_t;            /* EC temperature coeff (1/C), default 0.02 */
} agri_soil_params_t;

/** 4-State Plant Vector */
typedef struct {
    float theta_vwc;      /* Volumetric water content (%) [12..58] */
    float wr_mm;          /* Perched root-zone water storage (mm) [>=5] */
    float do_mgl;         /* Root-zone dissolved oxygen (mg/L) [1.2..8.6] */
    float ec_dsm;         /* Pore-water electrical conductivity (dS/m) [0.1..12] */
} agri_state_t;

/** Sensor Measurement Vector */
typedef struct {
    float y_theta;        /* Raw FDR soil moisture reading (%) */
    float y_do;           /* Raw dissolved oxygen reading (mg/L) */
    float y_ec;           /* Raw bulk EC reading (dS/m) */
    float temp_c;         /* Soil / air temperature (deg C) */
    float vpd_kpa;        /* Vapor pressure deficit (kPa) */
    float rain_mm_h;      /* Rainfall intensity (mm/h) */
    float s_irr_dsm;      /* Source irrigation water EC (dS/m) */
} agri_meas_t;

/** BIST Channel Health Mask (1 = healthy, 0 = faulted -> Virtual Sensor) */
typedef struct {
    uint8_t m_theta;
    uint8_t m_do;
    uint8_t m_ec;
    agri_bist_class_t cls_theta;
    agri_bist_class_t cls_do;
    agri_bist_class_t cls_ec;
} agri_bist_mask_t;

/** Actuator Control Command */
typedef struct {
    float u_irr;          /* 0.0 (Off), 0.5 (Half / Pulsed), 1.0 (Full) */
    float u_drn;          /* 0.0 (Off), 1.0 (Active Drain) */
    uint8_t mode_id;      /* 0..4 */
} agri_ctrl_t;

/** Helper: Load verified loam soil defaults matching Paper 2 */
static inline void agri_params_load_loam_defaults(agri_soil_params_t *p)
{
    if (!p) { return; }
    p->zr_mm      = 250.0f;
    p->i_max_mm_h = 24.0f;
    p->q_max_l_h  = 120.0f;
    p->eta_inf    = 0.80f;
    p->kc_crop    = 1.0f;
    p->k_perc     = 0.0875f;
    p->theta_fc   = 24.0f;
    p->q_drn_vwc  = 1.125f;
    p->f_leach    = 0.85f;
    p->s_rain     = 0.05f;
    p->alpha_ec   = 2.8f;
    p->s0_ec      = 1.0f;
    p->beta_t     = 0.14f;
    p->c_t        = 0.02f;
}

static inline float agri_clampf(float v, float lo, float hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

#ifdef __cplusplus
}
#endif

#endif /* AGRICORE_TYPES_H */
