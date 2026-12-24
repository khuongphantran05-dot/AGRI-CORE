/**
 * @file    drv_actuators_safety.h
 * @brief   Driver interface for BLK08 Solenoid Valves (VALVE_CH1..6),
 *          Isolated DO (PUMP_EN, FAN_PWM, TCA9535 0x20 DO3..8),
 *          and EXTI Hardware Safety Interlock (PE15 OVLD_FAULT_N, PD7 ESTOP_INT_N).
 */
#ifndef DRV_ACTUATORS_SAFETY_H
#define DRV_ACTUATORS_SAFETY_H

#include <stdint.h>
#include <stdbool.h>
#include "../../core/agricore_types.h"
#include "../board_pinmux.h"

/* TCA9535 Register Map (U801 @ I2C2 0x20) */
#define TCA9535_REG_INPUT0      (0x00U)  /* P00..P07 = ISO_DI_1..8 */
#define TCA9535_REG_INPUT1      (0x01U)  /* P16 = OVLD_FAULT_N, P17 = ACT_SAFE_OK */
#define TCA9535_REG_OUTPUT1     (0x03U)  /* P10..P15 = DO_CMD_3..8 */
#define TCA9535_REG_CONFIG0     (0x06U)  /* 0xFF = all inputs */
#define TCA9535_REG_CONFIG1     (0x07U)  /* 0xC0 = P10..P15 outputs, P16..P17 inputs */

typedef struct {
    void (*set_valves_mask)(uint8_t mask_6bit); /* Direct GPIO BSRR atomic write (< 1 us!) */
    void (*set_pump_en)(bool on);               /* DO1: PUMP_EN */
    void (*set_drain_en)(bool on);              /* DO3 via TCA9535 or dedicated zone valve */
    void (*set_buzzer_alarm)(bool on);          /* PB8: 4 kHz piezo LS901 */
    bool (*read_estop_ok)(void);                /* PD7: ACT_SAFE_OK (1=safe, 0=fault) */
    bool (*read_ovld_ok)(void);                 /* PE15: OVLD_FAULT_N (1=ok, 0=>2.80A!) */
    bool (*read_pwr_alert_n)(void);             /* INA238 PWR_ALERT_N (1=ok, 0=alert) */
    bool (*i2c2_write_reg)(uint8_t addr7, uint8_t reg, uint8_t val);
    bool (*i2c2_read_reg)(uint8_t addr7, uint8_t reg, uint8_t *val);
} agri_act_hal_t;

/** Initialize TCA9535 (0x20) direction registers and force all actuators OFF */
static inline bool drv_act_init(const agri_act_hal_t *hal)
{
    if (!hal || !hal->set_valves_mask || !hal->set_pump_en) { return false; }
    hal->set_valves_mask(0x00U);
    hal->set_pump_en(false);
    if (hal->set_drain_en) { hal->set_drain_en(false); }
    if (hal->i2c2_write_reg) {
        hal->i2c2_write_reg(AGRI_I2C2_ADDR_TCA9535, TCA9535_REG_OUTPUT1, 0x00U);
        hal->i2c2_write_reg(AGRI_I2C2_ADDR_TCA9535, TCA9535_REG_CONFIG0, 0xFFU);
        hal->i2c2_write_reg(AGRI_I2C2_ADDR_TCA9535, TCA9535_REG_CONFIG1, 0xC0U);
    }
    return true;
}

/**
 * @brief Emergency atomic cutoff called inside EXTI ISR (< 2 us via GPIO BSRR).
 *        Prevents Q808 chattering if a solenoid valve coil overloads > 2.80A!
 */
static inline void drv_act_emergency_off_isr(const agri_act_hal_t *hal)
{
    if (!hal) { return; }
    if (hal->set_valves_mask) { hal->set_valves_mask(0x00U); }
    if (hal->set_pump_en)     { hal->set_pump_en(false); }
    if (hal->set_drain_en)    { hal->set_drain_en(false); }
}

/** Apply validated FCS-EMPC command to physical irrigation & drainage actuators */
static inline void drv_act_apply_ctrl(const agri_act_hal_t *hal,
                                      const agri_ctrl_t *cmd,
                                      uint8_t active_zone_mask)
{
    if (!hal || !cmd) { return; }
    bool irr_on = (cmd->u_irr >= 0.45f);
    bool drn_on = (cmd->u_drn >= 0.50f);
    if (hal->set_valves_mask) { hal->set_valves_mask(irr_on ? (active_zone_mask & 0x3FU) : 0x00U); }
    if (hal->set_pump_en)     { hal->set_pump_en(irr_on); }
    if (hal->set_drain_en)    { hal->set_drain_en(drn_on); }
}

#endif /* DRV_ACTUATORS_SAFETY_H */
