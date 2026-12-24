/**
 * @file    agricore_safety.h
 * @brief   Top-Level Safety Supervisor FSM & Hardware Interlock Lockout Handler.
 *          Coordinates BLK08_FN04 ACT_SAFE_OK (E-Stop & >2.80A OVLD_FAULT_N)
 *          with BIST virtual-sensor fallback and anti-chattering valve lockout.
 */
#ifndef AGRICORE_SAFETY_H
#define AGRICORE_SAFETY_H

#include "agricore_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    agri_fsm_state_t state;
    uint32_t fault_flags;
    uint32_t ovld_trip_count;
    uint32_t estop_trip_count;
    uint32_t lockout_remaining_ms;
    bool     manual_ack_required;
} agri_safety_t;

/* Fault bitmask definitions */
#define AGRI_FLT_NONE           (0x0000U)
#define AGRI_FLT_ESTOP_ACTIVE   (1U << 0)
#define AGRI_FLT_OVLD_2P8A      (1U << 1)
#define AGRI_FLT_PWR_ALERT      (1U << 2)
#define AGRI_FLT_VWC_BIST_DEAD  (1U << 3)
#define AGRI_FLT_MULTI_SENSOR   (1U << 4)
#define AGRI_FLT_DRY_RUN        (1U << 5)

void agri_safety_init(agri_safety_t *sup);

/**
 * @brief Called immediately from STM32 EXTI ISR on DI_CH7 (OVLD_FAULT_N)
 *        or PD7 (ESTOP_INT_N) falling edge (< 20 us response).
 *        Forces lockout and prevents Q808 chattering on valve faults.
 */
void agri_safety_isr_hw_fault(agri_safety_t *sup, bool estop_tripped, bool ovld_tripped);

/**
 * @brief Periodic supervisor evaluation (e.g., 1 Hz / 100 ms).
 *        Clamps actuator command to {0, 0} whenever lockout or critical fault active.
 */
agri_fsm_state_t agri_safety_update(agri_safety_t *sup,
                                    const agri_bist_mask_t *bist,
                                    bool hw_act_safe_ok,
                                    bool pwr_alert_n,
                                    uint32_t elapsed_ms,
                                    agri_ctrl_t *cmd_in_out);

/** Acknowledge latched hardware fault via SW901 (UI_BTN_INT) once hardware rail is clean */
bool agri_safety_acknowledge(agri_safety_t *sup, bool hw_act_safe_ok);

#ifdef __cplusplus
}
#endif

#endif /* AGRICORE_SAFETY_H */
