/**
 * @file    board_pinmux.h
 * @brief   Verified Hardware Pinout & I2C Address Map for AGRI-CORE Main PCB Rev.1
 *          MCU: STM32H563ZIT6 (LQFP-144) + Co-MCU: ESP32-S3-WROOM-2-N32R16V
 *          100% aligned with Altium schematic BLK02_FN03_PinMux_Bus_Allocation.SchDoc.
 */
#ifndef AGRI_BOARD_PINMUX_H
#define AGRI_BOARD_PINMUX_H

#include <stdint.h>

/* =========================================================================
 * I2C 7-BIT ADDRESS MAP (Verified Conflict-Free on I2C1 & I2C2)
 * ========================================================================= */
/* I2C1: PB6 (SCL), PB7 (SDA) — Internal + Weather Pod via TCA9517 */
#define AGRI_I2C1_ADDR_INA238       (0x40U)  /* U5:  24V Bus Voltage/Current BIST T04 */
#define AGRI_I2C1_ADDR_OLED_LCD     (0x3CU)  /* J901: Local OLED / 3.3V-native LCD */
#define AGRI_I2C1_ADDR_SHT45        (0x44U)  /* J504: Weather Pod Temp/RH */
#define AGRI_I2C1_ADDR_DS3231M      (0x68U)  /* U704: +-5 ppm Battery-Backed RTC */
#define AGRI_I2C1_ADDR_BMP390       (0x76U)  /* J504: Barometric Pressure */

/* I2C2: PF1 (SCL), PF0 (SDA) — Field I/O, LoadCell & AFE Module */
#define AGRI_I2C2_ADDR_TCA9535      (0x20U)  /* U801: 8x ISO DI + 6x DO_CMD3..8 + Faults */
#define AGRI_I2C2_ADDR_NAU7802      (0x2AU)  /* U504: 24-bit Load Cell Bridge ADC */

/* =========================================================================
 * STM32H563ZIT6 (U201) VERIFIED PIN ALLOCATIONS
 * ========================================================================= */
/* SPI1 (PA5=SCK, PA6=MISO, PA7=MOSI): ADS124S08 (U301), DAC80502 (U303), FM25V02A (U703) */
#define PIN_SPI1_SCK                "PA5"
#define PIN_SPI1_MISO               "PA6"
#define PIN_SPI1_MOSI               "PA7"

/* SPI2 (PB13=SCK, PB14=MISO, PB15=MOSI): SX1262 LoRa (U608) + 05_OPTICAL */
#define PIN_SPI2_SCK                "PB13"
#define PIN_SPI2_MISO               "PB14"
#define PIN_SPI2_MOSI               "PB15"
#define PIN_LORA_DIO1               "PB5"    /* Pin 135: SX1262 IRQ */

/* SPI6 + USART6: STM32H563 <-> ESP32-S3-WROOM-2 (U203) High-Speed Link */
#define PIN_ESP_USART6_TX           "PC6"
#define PIN_ESP_USART6_RX           "PC7"
#define PIN_ESP_SPI6_NSS            "PG8"
#define PIN_ESP_SPI6_MISO           "PG12"
#define PIN_ESP_SPI6_SCK            "PG13"
#define PIN_ESP_SPI6_MOSI           "PG14"
#define PIN_ESP_EN                  "PG2"
#define PIN_ESP_BOOT0               "PG3"
#define PIN_ESP_IRQ                 "PG4"
#define PIN_ESP_WAKE                "PG5"

/* Fieldbus & Storage */
#define PIN_FDCAN1_RX               "PD0"
#define PIN_FDCAN1_TX               "PD1"
#define PIN_SD_PWR_EN               "PF10"   /* Pin 22: Q701/Q702 +3V3_SD Load Switch */

/* BLK04 Soil, Root & Plant Sensing GPIOs */
#define PIN_SOIL_EXCIT_EN           "PF13"   /* Pin 53: Q401/Q402 +5V_SOIL_SW Anti-Electrolysis */
#define PIN_ONEWIRE_BUS             "PG7"    /* Pin 92: DS18B20 1-Wire */
#define PIN_ROOT_FLOOD_INT          "PG9"    /* Pin 124: Root Flood Float Switch */
#define PIN_LEAF_WET_DRV            "PG10"   /* Pin 125: AC-Coupled Leaf Wetness Drive */
#define PIN_LEAF_WET_RTN            "PG11"   /* Pin 126: Leaf Wetness Sense */
#define PIN_PLANT_IRQ               "PG15"   /* Pin 132: 04_PLANT Interrupt */

/* BLK08 Hardware Safety Interlock & Actuator Feedback (EXTI Priority 0!) */
#define PIN_ADC_CUR_PUMP            "PC3"    /* Pin 29: INA240A2 1.00 V/A Actuator Current */
#define PIN_TCA9535_INT_N           "PE14"   /* Pin 67: DI_CH6 — I2C2 GPIO Expander IRQ */
#define PIN_OVLD_FAULT_N            "PE15"   /* Pin 68: DI_CH7 — U807A >2.80A Overcurrent EXTI */
#define PIN_ESTOP_INT_N             "PD7"    /* Pin 123: ACT_SAFE_OK (ESTOP & OVLD) EXTI */

/* BLK09 Local HMI */
#define PIN_BUZZER_PWM              "PB8"    /* Pin 139: 4.0 kHz Piezo Buzzer LS901 */
#define PIN_LED_STATUS              "PB9"    /* Pin 140: Green Heartbeat LED D902 */
#define PIN_UI_BTN_INT              "PE0"    /* Pin 141: SW901 Fault Acknowledge Button */
#define PIN_USB_VBUS_DET            "PC5"    /* 10k/15k VBUS Detect (3.0V @ 5V) */

/* =========================================================================
 * HARDWARE CALIBRATION CONSTANTS (Verified in Khối 1 & Khối 2 SPICE)
 * ========================================================================= */
#define AGRI_ADC_VREF_V             (2.500f) /* U302 REF5025AIDGKR +-0.05% */
#define AGRI_AI_0_10V_DIV_GAIN      (5.020f) /* (40.2k + 10.0k) / 10.0k */
#define AGRI_AI_4_20MA_SHUNT_OHM    (100.0f) /* R326/328/330/332 0.1% */
#define AGRI_ACT_CUR_V_PER_A        (1.000f) /* R884=20mOhm * INA240A2 Gain 50 */
#define AGRI_ACT_OVLD_TRIP_A        (2.815f) /* R888=10k / R889=56k on 3.318V */
#define AGRI_SOIL_EXCIT_SETTLE_MS   (50U)    /* Post +5V_SOIL_SW probe warmup delay */

/* =========================================================================
 * ESP32-S3-WROOM-2-N32R16V (U203) VERIFIED GPIOS
 * ========================================================================= */
#define ESP_PIN_LED_WIFI            (1)      /* D608 Green Wi-Fi LED */
#define ESP_PIN_LED_BLE             (2)      /* D609 Blue BLE LED */
#define ESP_PIN_BTN_PROV            (4)      /* SW601 BLE Provisioning Button */
#define ESP_PIN_OPT_INT_N           (5)      /* 05_OPTICAL Interrupt */
#define ESP_PIN_VIS_UART_TX         (6)      /* 06_VISION UART TX */
#define ESP_PIN_VIS_UART_RX         (7)      /* 06_VISION UART RX */
#define ESP_PIN_VIS_TRIG_N          (8)      /* 06_VISION Capture Trigger */

#endif /* AGRI_BOARD_PINMUX_H */
