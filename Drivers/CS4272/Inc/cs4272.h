#pragma once

#include "stm32h7xx_hal.h"
#include "stm32h7xx_hal_i2s.h"

// 7-bit address is 0b0010 00(AD0). With AD0 tied low: 0x10, shifted left for the HAL.
#define CS4272_I2C_ADDRESS (0x10U << 1)

#define CS4272_MC1 0x01U
#define CS4272_DAC_C 0x02U
#define CS4272_DAC_VOL_MIX_C 0x03U
#define CS4272_DAC_CH_A_VOL_C 0x04U
#define CS4272_DAC_CH_B_VOL_C 0x05U
#define CS4272_ADC_C 0x06U
#define CS4272_MC2 0x07U
#define CS4272_CHIP_ID 0x08U

#define CS4272_MC2_PDN (1U << 0)
#define CS4272_MC2_CPEN (1U << 1)

typedef struct {
    uint8_t inputMute[2];
    uint8_t outputMute[2];
    uint8_t outputVolume[2];
} CS4272_VolumeTypeDef;
 
typedef struct {
    I2C_HandleTypeDef* hi2c;
    I2S_HandleTypeDef* hi2s;
    GPIO_TypeDef* resetPort;
    uint16_t resetPin;
    uint8_t initialized;
    CS4272_VolumeTypeDef volume;
} CS4272_HandleTypeDef;

HAL_StatusTypeDef CS4272_Init(CS4272_HandleTypeDef* hcs4272, I2C_HandleTypeDef* hi2c, I2S_HandleTypeDef* hi2s, GPIO_TypeDef* resetPort, uint16_t resetPin);
void CS4272_Reset(CS4272_HandleTypeDef* hcs4272);

HAL_StatusTypeDef CS4272_ApplyVolume(CS4272_HandleTypeDef* hcs4272);
uint8_t CS4272_CalculateVolumeFromDB(float volumeDB);
HAL_StatusTypeDef CS4272_MuteAll(CS4272_HandleTypeDef* hcs4272);
HAL_StatusTypeDef CS4272_UnmuteAll(CS4272_HandleTypeDef* hcs4272);

