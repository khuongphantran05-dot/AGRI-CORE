/**
 * @file    drv_ads124s08.h
 * @brief   Hardware Abstraction Driver for TI ADS124S08 24-bit Delta-Sigma ADC
 *          (BLK03_FN01), TMUX1108 BIST MUX (BLK03_FN03), and +5V_SOIL_SW pulse gate.
 */
#ifndef DRV_ADS124S08_H
#define DRV_ADS124S08_H

#include <stdint.h>
#include <stdbool.h>
#include "../board_pinmux.h"

/* ADS124S08 SPI Commands (TI SBAS660 Table 23) */
#define ADS124_CMD_NOP          (0x00U)
#define ADS124_CMD_WAKEUP       (0x02U)
#define ADS124_CMD_POWERDOWN    (0x04U)
#define ADS124_CMD_RESET        (0x06U)
#define ADS124_CMD_START        (0x08U)
#define ADS124_CMD_STOP         (0x0AU)
#define ADS124_CMD_RDATA        (0x12U)
#define ADS124_CMD_RREG         (0x20U)
#define ADS124_CMD_WREG         (0x40U)

/* ADS124S08 Key Register Addresses */
#define ADS124_REG_ID           (0x00U)
#define ADS124_REG_STATUS       (0x01U)
#define ADS124_REG_INPMUX       (0x02U)
#define ADS124_REG_PGA          (0x03U)
#define ADS124_REG_DATARATE     (0x04U)
#define ADS124_REG_REF          (0x05U)

/* AGRI-CORE AIN Channel Mapping (Single-ended vs AINCOM=GND) */
#define AGRI_AIN_SOIL_FDR       (0U)   /* CH0: 0-10V Soil FDR VWC */
#define AGRI_AIN_PT1000_TENS    (1U)   /* CH1: 0-10V Soil Temp / Tensiometer */
#define AGRI_AIN_ROOT_O2        (2U)   /* CH2: 0-10V Root Dissolved Oxygen */
#define AGRI_AIN_PLANT_AUX      (3U)   /* CH3: 0-10V 04_PLANT Analog */
#define AGRI_AIN_PAR_4_20MA     (4U)   /* CH4: 4-20mA PAR / Leaf IR */
#define AGRI_AIN_PRESS_4_20MA   (5U)   /* CH5: 4-20mA Pipe Pressure */
#define AGRI_AIN_LEVEL_4_20MA   (6U)   /* CH6: 4-20mA Tank Level */
#define AGRI_AIN_PYRAN_4_20MA   (7U)   /* CH7: 4-20mA Solar Pyranometer */
#define AGRI_AIN_BIST_MUX       (8U)   /* AIN8: U305 TMUX1108 BIST Calibration Standards */
#define AGRI_AIN_AFE_PH         (9U)   /* AIN9: Buffered pH/ORP from 02_ANALOG */
#define AGRI_AIN_AFE_AUX        (10U)  /* AIN10: Buffered EC/EIS from 02_ANALOG */
#define AGRI_AIN_COM            (12U)  /* AINCOM tied to GND */

/** Platform SPI & GPIO callbacks (decoupled from STM32 HAL for clean unit testing) */
typedef struct {
    void (*cs_set)(bool active);
    bool (*spi_txrx)(const uint8_t *tx, uint8_t *rx, uint16_t len);
    bool (*drdy_is_low)(void);
    void (*soil_excit_set)(bool on);    /* PF13: +5V_SOIL_SW gate */
    void (*bist_os_bias_set)(bool on);  /* U306: 100k open/short bias enable */
    void (*delay_ms)(uint32_t ms);
} ads124_hal_t;

bool  drv_ads124_init(const ads124_hal_t *hal);
bool  drv_ads124_read_channel_volts(const ads124_hal_t *hal, uint8_t ain_pos, float *volts_out);

/**
 * @brief Anti-electrolysis pulsed soil reading:
 *        Powers +5V_SOIL_SW -> waits AGRI_SOIL_EXCIT_SETTLE_MS -> samples AIN0/1/2 -> powers OFF.
 */
bool  drv_ads124_read_soil_pulsed(const ads124_hal_t *hal,
                                  float *vwc_volts,
                                  float *temp_volts,
                                  float *o2_volts);

/** Run BIST Open/Short weak-bias diagnostic probe on CH0..CH7 (T01/T02) */
bool  drv_ads124_bist_probe_channel(const ads124_hal_t *hal, uint8_t ch_0_7, float *bias_volts_out);

#endif /* DRV_ADS124S08_H */
