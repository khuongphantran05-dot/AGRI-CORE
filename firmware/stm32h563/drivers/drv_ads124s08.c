/**
 * @file    drv_ads124s08.c
 * @brief   TI ADS124S08 24-bit ADC driver implementation (External REF5025 = 2.500V).
 */
#include "drv_ads124s08.h"

static bool ads124_write_reg(const ads124_hal_t *hal, uint8_t reg, uint8_t val)
{
    uint8_t tx[3] = { (uint8_t)(ADS124_CMD_WREG | (reg & 0x1FU)), 0x00U, val };
    uint8_t rx[3] = { 0 };
    hal->cs_set(true);
    bool ok = hal->spi_txrx(tx, rx, 3U);
    hal->cs_set(false);
    return ok;
}

static bool ads124_read_reg(const ads124_hal_t *hal, uint8_t reg, uint8_t *val_out)
{
    uint8_t tx[3] = { (uint8_t)(ADS124_CMD_RREG | (reg & 0x1FU)), 0x00U, 0x00U };
    uint8_t rx[3] = { 0 };
    hal->cs_set(true);
    bool ok = hal->spi_txrx(tx, rx, 3U);
    hal->cs_set(false);
    if (ok && val_out) { *val_out = rx[2]; }
    return ok;
}

static bool ads124_send_cmd(const ads124_hal_t *hal, uint8_t cmd)
{
    uint8_t rx = 0U;
    hal->cs_set(true);
    bool ok = hal->spi_txrx(&cmd, &rx, 1U);
    hal->cs_set(false);
    return ok;
}

bool drv_ads124_init(const ads124_hal_t *hal)
{
    if (!hal || !hal->cs_set || !hal->spi_txrx || !hal->delay_ms) {
        return false;
    }

    /* Reset ADC and wait 2 ms per datasheet t_d(RSSC) */
    if (!ads124_send_cmd(hal, ADS124_CMD_RESET)) { return false; }
    hal->delay_ms(2U);

    /* Verify Device ID (ADS124S08 DEV_ID[2:0] == 0x00) */
    uint8_t dev_id = 0xFFU;
    if (!ads124_read_reg(hal, ADS124_REG_ID, &dev_id)) { return false; }
    if ((dev_id & 0x07U) != 0x00U) { return false; }

    /* PGA: bypassed, Gain = 1 (single-ended 0..2.5V range) */
    if (!ads124_write_reg(hal, ADS124_REG_PGA, 0x00U)) { return false; }

    /* DATARATE: Single-shot mode, Low-latency filter, 20 SPS (50/60 Hz rejection!) */
    if (!ads124_write_reg(hal, ADS124_REG_DATARATE, 0x34U)) { return false; }

    /* REF: External REFP0/REFN0 (U302 REF5025 = 2.500V), ref buffers enabled */
    if (!ads124_write_reg(hal, ADS124_REG_REF, 0x00U)) { return false; }

    /* Ensure switched soil rail & BIST bias start OFF */
    if (hal->soil_excit_set)   { hal->soil_excit_set(false); }
    if (hal->bist_os_bias_set) { hal->bist_os_bias_set(false); }
    return true;
}

bool drv_ads124_read_channel_volts(const ads124_hal_t *hal, uint8_t ain_pos, float *volts_out)
{
    if (!hal || !volts_out || ain_pos > 11U) { return false; }

    /* Select AIN_POS vs AINCOM (GND) */
    uint8_t mux_val = (uint8_t)((ain_pos << 4) | (AGRI_AIN_COM & 0x0FU));
    if (!ads124_write_reg(hal, ADS124_REG_INPMUX, mux_val)) { return false; }

    /* Trigger single-shot conversion */
    if (!ads124_send_cmd(hal, ADS124_CMD_START)) { return false; }

    /* Wait for DRDY low (timeout 100 ms @ 20 SPS) */
    if (hal->drdy_is_low) {
        uint32_t waited = 0U;
        while (!hal->drdy_is_low() && waited < 100U) {
            hal->delay_ms(1U);
            waited++;
        }
        if (waited >= 100U) { return false; }
    } else {
        hal->delay_ms(55U);
    }

    /* Read 24-bit signed two's complement result */
    uint8_t tx[4] = { ADS124_CMD_RDATA, 0x00U, 0x00U, 0x00U };
    uint8_t rx[4] = { 0 };
    hal->cs_set(true);
    bool ok = hal->spi_txrx(tx, rx, 4U);
    hal->cs_set(false);
    if (!ok) { return false; }

    int32_t raw = ((int32_t)rx[1] << 16) | ((int32_t)rx[2] << 8) | (int32_t)rx[3];
    if ((raw & 0x800000L) != 0L) {
        raw |= (int32_t)0xFF000000UL; /* Sign-extend 24-bit to 32-bit */
    }
    *volts_out = ((float)raw / 8388608.0f) * AGRI_ADC_VREF_V;
    return true;
}

bool drv_ads124_read_soil_pulsed(const ads124_hal_t *hal,
                                 float *vwc_volts,
                                 float *temp_volts,
                                 float *o2_volts)
{
    if (!hal || !hal->soil_excit_set) { return false; }

    /* Turn ON +5V_SOIL_SW briefly for measurement only (anti-electrolysis) */
    hal->soil_excit_set(true);
    hal->delay_ms(AGRI_SOIL_EXCIT_SETTLE_MS);

    bool ok = true;
    if (vwc_volts)  { ok = ok && drv_ads124_read_channel_volts(hal, AGRI_AIN_SOIL_FDR, vwc_volts); }
    if (temp_volts) { ok = ok && drv_ads124_read_channel_volts(hal, AGRI_AIN_PT1000_TENS, temp_volts); }
    if (o2_volts)   { ok = ok && drv_ads124_read_channel_volts(hal, AGRI_AIN_ROOT_O2, o2_volts); }

    /* Immediately turn OFF +5V_SOIL_SW regardless of read outcome */
    hal->soil_excit_set(false);
    return ok;
}

bool drv_ads124_bist_probe_channel(const ads124_hal_t *hal, uint8_t ch_0_7, float *bias_volts_out)
{
    if (!hal || !hal->bist_os_bias_set || ch_0_7 > 7U || !bias_volts_out) {
        return false;
    }
    hal->bist_os_bias_set(true);
    hal->delay_ms(5U);
    bool ok = drv_ads124_read_channel_volts(hal, ch_0_7, bias_volts_out);
    hal->bist_os_bias_set(false);
    return ok;
}
