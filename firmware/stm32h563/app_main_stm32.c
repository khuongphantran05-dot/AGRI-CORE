/**
 * @file    app_main_stm32.c
 * @brief   AGRI-CORE Main Controller Application (STM32H563ZIT6 @ 250 MHz).
 *          Executes:
 *            - 1 Hz BIST sampling & 40-s sliding window fault classification
 *            - 15-min (900 s) 4-state EKF + Virtual Sensor + 25-traj FCS-EMPC loop
 *            - EXTI Priority-0 hardware safety lockout on PE15 (OVLD) & PD7 (ESTOP)
 *            - CRC-16/CCITT binary telemetry streaming to ESP32-S3 over USART6
 *            - Independent Watchdog (IWDG) supervision & autonomous offline fallback
 */
#include "../core/agricore_types.h"
#include "../core/agricore_bist.h"
#include "../core/agricore_ekf.h"
#include "../core/agricore_mpc.h"
#include "../core/agricore_safety.h"
#include "../core/agricore_link_proto.h"
#include "board_pinmux.h"
#include "drivers/drv_ads124s08.h"
#include "drivers/drv_actuators_safety.h"

/* Static global state (zero heap / zero malloc) */
static agri_ekf_t     g_ekf;
static agri_bist_ch_t g_bist_vwc;
static agri_bist_ch_t g_bist_do;
static agri_bist_ch_t g_bist_ec;
static agri_safety_t  g_safety;
static agri_ctrl_t    g_u_prev = { 0.0f, 0.0f, 0U };
static uint16_t       g_tx_seq = 0U;

/* Platform HAL instances (bound to STM32Cube HAL in board_stm32h5_bsp.c) */
extern const ads124_hal_t   g_ads124_hal;
extern const agri_act_hal_t g_act_hal;
extern void bsp_uart6_send_esp32(const uint8_t *buf, size_t len);
extern void bsp_iwdg_refresh(void);
extern uint32_t bsp_rtc_get_epoch_s(void);
extern float bsp_rtc_get_hour_of_day(void);

/**
 * @brief EXTI Interrupt Callback for PE15 (OVLD_FAULT_N) and PD7 (ESTOP_INT_N).
 *        Executes in < 5 us on Cortex-M33 @ 250 MHz to eliminate valve chattering.
 */
void AGRI_EXTI_SafetyFault_ISR(bool is_estop_pin, bool is_ovld_pin)
{
    drv_act_emergency_off_isr(&g_act_hal);
    agri_safety_isr_hw_fault(&g_safety, is_estop_pin, is_ovld_pin);
}

/** Initialize all AGRI-CORE subsystems safely */
void agri_app_init(void)
{
    agri_soil_params_t params;
    agri_params_load_loam_defaults(&params);

    agri_state_t x0 = { 32.0f, 10.0f, 8.0f, 1.5f };
    agri_ekf_init(&g_ekf, &x0, &params);
    agri_bist_init(&g_bist_vwc);
    agri_bist_init(&g_bist_do);
    agri_bist_init(&g_bist_ec);
    agri_safety_init(&g_safety);

    drv_act_init(&g_act_hal);
    (void)drv_ads124_init(&g_ads124_hal);
}

/** Called at 1 Hz from TIM/RTC tick: samples raw ADC windows for live BIST */
void agri_app_tick_1hz(void)
{
    float v_vwc = 0.0f, v_temp = 0.0f, v_o2 = 0.0f;
    if (drv_ads124_read_soil_pulsed(&g_ads124_hal, &v_vwc, &v_temp, &v_o2)) {
        agri_bist_push_sample(&g_bist_vwc, v_vwc);
        agri_bist_push_sample(&g_bist_do,  v_o2);
    }

    float v_ec = 0.0f;
    if (drv_ads124_read_channel_volts(&g_ads124_hal, AGRI_AIN_AFE_AUX, &v_ec)) {
        agri_bist_push_sample(&g_bist_ec, v_ec);
    }
    bsp_iwdg_refresh();
}

/** Called every 15 minutes (dt = 0.25 h): BIST -> 4-State EKF -> FCS-EMPC -> Safety -> Telemetry */
void agri_app_control_step_15min(const agri_meas_t *meas_calibrated,
                                 float vbus_v,
                                 float i_act_a,
                                 uint8_t zone_mask)
{
    /* 1. Evaluate 6-Class BIST Health Flags */
    agri_bist_mask_t bist;
    bist.m_theta   = agri_bist_evaluate_channel(&g_bist_vwc);
    bist.m_do      = agri_bist_evaluate_channel(&g_bist_do);
    bist.m_ec      = agri_bist_evaluate_channel(&g_bist_ec);
    bist.cls_theta = g_bist_vwc.last_class;
    bist.cls_do    = g_bist_do.last_class;
    bist.cls_ec    = g_bist_ec.last_class;

    /* 2. BIST-Gated 4-State EKF (with seamless Virtual Sensor fallback if m_theta == 0) */
    agri_ekf_step(&g_ekf, &g_u_prev, meas_calibrated, &bist, 0.25f);

    /* 3. 25-Trajectory FCS-EMPC Global Solver (Np = 8 steps = 2.0 h) */
    agri_ctrl_t u_opt = { 0.0f, 0.0f, 0U };
    agri_mpc_solve(&g_ekf.x_hat, &g_u_prev,
                   bsp_rtc_get_hour_of_day(),
                   meas_calibrated->vpd_kpa,
                   meas_calibrated->rain_mm_h,
                   meas_calibrated->s_irr_dsm,
                   0.25f, &g_ekf.params, &u_opt, NULL);

    /* 4. Hardware Safety Interlock Gate (ACT_SAFE_OK + INA238 PWR_ALERT_N) */
    bool hw_safe = g_act_hal.read_estop_ok ? g_act_hal.read_estop_ok() : false;
    bool pwr_ok  = g_act_hal.read_pwr_alert_n ? g_act_hal.read_pwr_alert_n() : true;
    agri_fsm_state_t fsm = agri_safety_update(&g_safety, &bist, hw_safe, pwr_ok, 900000U, &u_opt);

    /* 5. Apply Validated Control Command to Actuators */
    drv_act_apply_ctrl(&g_act_hal, &u_opt, zone_mask);
    g_u_prev = u_opt;

    /* 6. Stream CRC-16 Protected Telemetry Frame to ESP32-S3 (USART6) */
    agri_telemetry_pkt_t pkt;
    pkt.timestamp_s    = bsp_rtc_get_epoch_s();
    pkt.theta_hat      = g_ekf.x_hat.theta_vwc;
    pkt.wr_hat         = g_ekf.x_hat.wr_mm;
    pkt.do_hat         = g_ekf.x_hat.do_mgl;
    pkt.ec_hat         = g_ekf.x_hat.ec_dsm;
    pkt.vbus_v         = vbus_v;
    pkt.i_act_a        = i_act_a;
    pkt.fsm_state      = (uint8_t)fsm;
    pkt.bist_mask_bits = (uint8_t)((bist.m_theta & 1U) | ((bist.m_do & 1U) << 1) | ((bist.m_ec & 1U) << 2));
    pkt.ctrl_mode_id   = u_opt.mode_id;
    pkt.fault_flags_lo = (uint8_t)(g_safety.fault_flags & 0xFFU);

    uint8_t frame[AGRI_LINK_MAX_FRAME];
    size_t flen = agri_link_encode_telemetry(g_tx_seq++, &pkt, frame, sizeof(frame));
    if (flen > 0U) {
        bsp_uart6_send_esp32(frame, flen);
    }
    bsp_iwdg_refresh();
}
