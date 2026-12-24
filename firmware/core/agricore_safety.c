/**
 * @file    agricore_safety.c
 * @brief   Deterministic Safety Supervisor State Machine for AGRI-CORE.
 */
#include "agricore_safety.h"
#include <string.h>

#define AGRI_OVLD_COOLDOWN_MS   (5000U)  /* 5-second lockout cooldown after >2.80A trip */

void agri_safety_init(agri_safety_t *sup)
{
    if (!sup) { return; }
    memset(sup, 0, sizeof(*sup));
    sup->state = AGRI_FSM_BOOT;
}

void agri_safety_isr_hw_fault(agri_safety_t *sup, bool estop_tripped, bool ovld_tripped)
{
    if (!sup) { return; }
    if (estop_tripped) {
        sup->fault_flags |= AGRI_FLT_ESTOP_ACTIVE;
        sup->estop_trip_count++;
        sup->manual_ack_required = true;
    }
    if (ovld_tripped) {
        sup->fault_flags |= AGRI_FLT_OVLD_2P8A;
        sup->ovld_trip_count++;
        sup->lockout_remaining_ms = AGRI_OVLD_COOLDOWN_MS;
        if (sup->ovld_trip_count >= 3U) {
            /* Repeated overcurrent trips require physical operator inspection */
            sup->manual_ack_required = true;
        }
    }
    sup->state = AGRI_FSM_HW_SAFETY_LOCKOUT;
}

agri_fsm_state_t agri_safety_update(agri_safety_t *sup,
                                    const agri_bist_mask_t *bist,
                                    bool hw_act_safe_ok,
                                    bool pwr_alert_n,
                                    uint32_t elapsed_ms,
                                    agri_ctrl_t *cmd_in_out)
{
    if (!sup || !bist || !cmd_in_out) {
        return AGRI_FSM_HW_SAFETY_LOCKOUT;
    }

    /* 1. Hardware interlock has absolute highest priority */
    if (!hw_act_safe_ok) {
        sup->state = AGRI_FSM_HW_SAFETY_LOCKOUT;
        cmd_in_out->u_irr = 0.0f;
        cmd_in_out->u_drn = 0.0f;
        cmd_in_out->mode_id = 0U;
        return sup->state;
    }

    if (sup->lockout_remaining_ms > 0U) {
        sup->lockout_remaining_ms = (elapsed_ms >= sup->lockout_remaining_ms)
                                    ? 0U : (sup->lockout_remaining_ms - elapsed_ms);
    }

    if (sup->state == AGRI_FSM_HW_SAFETY_LOCKOUT) {
        if (sup->manual_ack_required || sup->lockout_remaining_ms > 0U) {
            cmd_in_out->u_irr = 0.0f;
            cmd_in_out->u_drn = 0.0f;
            cmd_in_out->mode_id = 0U;
            return sup->state;
        }
        /* Cooldown expired and hardware rail restored: hold BIST_CHECK for 1 cycle before re-enabling loads */
        sup->fault_flags &= ~(AGRI_FLT_OVLD_2P8A | AGRI_FLT_ESTOP_ACTIVE);
        sup->state = AGRI_FSM_BIST_CHECK;
        cmd_in_out->u_irr = 0.0f;
        cmd_in_out->u_drn = 0.0f;
        cmd_in_out->mode_id = 0U;
        return sup->state;
    }

    /* 2. Power supervisor alert (INA238 PWR_ALERT_N active-low) */
    if (!pwr_alert_n) {
        sup->fault_flags |= AGRI_FLT_PWR_ALERT;
        sup->state = AGRI_FSM_DEGRADED_SAFE;
        cmd_in_out->u_irr = 0.0f;
        cmd_in_out->u_drn = 0.0f;
        cmd_in_out->mode_id = 0U;
        return sup->state;
    } else {
        sup->fault_flags &= ~AGRI_FLT_PWR_ALERT;
    }

    /* 3. BIST Channel Health Assessment */
    uint8_t healthy_cnt = (uint8_t)(bist->m_theta + bist->m_do + bist->m_ec);
    if (healthy_cnt == 0U) {
        /* All 3 core sensors dead -> fail safe (cut pumps/valves) */
        sup->fault_flags |= AGRI_FLT_MULTI_SENSOR;
        sup->state = AGRI_FSM_DEGRADED_SAFE;
        cmd_in_out->u_irr = 0.0f;
        cmd_in_out->u_drn = 0.0f;
        cmd_in_out->mode_id = 0U;
        return sup->state;
    }

    sup->fault_flags &= ~AGRI_FLT_MULTI_SENSOR;
    if (bist->m_theta == 0U) {
        /* Seamless EKF Virtual Sensor Fallback: keep FCS-EMPC running safely */
        sup->fault_flags |= AGRI_FLT_VWC_BIST_DEAD;
        sup->state = AGRI_FSM_VIRTUAL_FALLBACK;
    } else {
        sup->fault_flags &= ~AGRI_FLT_VWC_BIST_DEAD;
        sup->state = AGRI_FSM_NORMAL_RUN;
    }

    return sup->state;
}

bool agri_safety_acknowledge(agri_safety_t *sup, bool hw_act_safe_ok)
{
    if (!sup || !hw_act_safe_ok) {
        return false;
    }
    sup->manual_ack_required = false;
    sup->lockout_remaining_ms = 0U;
    sup->ovld_trip_count = 0U;
    sup->fault_flags &= ~(AGRI_FLT_ESTOP_ACTIVE | AGRI_FLT_OVLD_2P8A);
    sup->state = AGRI_FSM_BIST_CHECK;
    return true;
}
