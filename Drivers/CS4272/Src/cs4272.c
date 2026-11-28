#include "cs4272.h"
#include "stm32h7xx_hal_def.h"
#include <stdint.h>

#define CLAMP(x, min, max) ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x))) 

static HAL_StatusTypeDef CS4272_WriteReg(CS4272_HandleTypeDef* hcs4272, uint8_t reg, uint8_t value)
{
    return HAL_I2C_Mem_Write(hcs4272->hi2c, CS4272_I2C_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, HAL_MAX_DELAY);
}

static HAL_StatusTypeDef CS4272_ReadReg(CS4272_HandleTypeDef* hcs4272, uint8_t reg, uint8_t* value)
{
    return HAL_I2C_Mem_Read(hcs4272->hi2c, CS4272_I2C_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, value, 1, HAL_MAX_DELAY);
}

HAL_StatusTypeDef CS4272_Init(CS4272_HandleTypeDef* hcs4272, I2C_HandleTypeDef* hi2c, I2S_HandleTypeDef* hi2s, GPIO_TypeDef* resetPort, uint16_t resetPin)
{    
    hcs4272->hi2c = hi2c;
    hcs4272->hi2s = hi2s;
    hcs4272->resetPort = resetPort;
    hcs4272->resetPin = resetPin;
    hcs4272->initialized = 0;

    HAL_StatusTypeDef status = HAL_OK;

    // MCLK/LRCK should already be stable before releasing RST.
    CS4272_Reset(hcs4272);

    // Set to Slave mode
    status |= CS4272_WriteReg(hcs4272, CS4272_MC2, CS4272_MC2_CPEN | CS4272_MC2_PDN);
    if (status != HAL_OK) {
        return HAL_ERROR;
    }

    // Verify communication: Chip ID part number (bits 7:4) is fixed at 0000b.
    uint8_t chipId = 0xFF;
    status |= CS4272_ReadReg(hcs4272, CS4272_CHIP_ID, &chipId);
    if (status != HAL_OK || (chipId & 0xF0U) != 0x00U) {
        return HAL_ERROR;
    }

    // Single-Speed Mode, Ratio1/0 = (MCLK = 256 x Fs), slave mode, DAC if format = I2S
    status |= CS4272_WriteReg(hcs4272, CS4272_MC1, 0x01); // DAC_DIF2-0

    // DAuto-mute off, fast roll-off filter, no de-emphasis
    status |= CS4272_WriteReg(hcs4272, CS4272_DAC_C, 0x00);

    // Soft ramp enabled, ATAPI = aL/bR (normal stereo)
    status |= CS4272_WriteReg(hcs4272, CS4272_DAC_VOL_MIX_C, 0x29);

    hcs4272->volume.inputMute[0] = 0;
    hcs4272->volume.inputMute[1] = 0;
    hcs4272->volume.outputMute[0] = 0;
    hcs4272->volume.outputMute[1] = 0;
    hcs4272->volume.outputVolume[0] = 0x00; // 0 dB
    hcs4272->volume.outputVolume[1] = 0x00; // 0 dB
    status |= CS4272_ApplyVolume(hcs4272);

    // Clear PDN (CPEN remains) to start the power-up sequence
    status |= CS4272_WriteReg(hcs4272, CS4272_MC2, CS4272_MC2_CPEN);
    HAL_Delay(1);

    if (status != HAL_OK) {
        return HAL_ERROR;
    }

    hcs4272->initialized = 1;
    return HAL_OK;
}

void CS4272_Reset(CS4272_HandleTypeDef* hcs4272)
{
    HAL_GPIO_WritePin(hcs4272->resetPort, hcs4272->resetPin, GPIO_PIN_RESET);
    HAL_Delay(10);
    HAL_GPIO_WritePin(hcs4272->resetPort, hcs4272->resetPin, GPIO_PIN_SET);
    HAL_Delay(2);
}

static inline uint8_t VolumeToRegister(uint8_t volume, uint8_t mute)
{
    // DAC volume register: bit 7 = MUTE, bits 6:0 = attenuation.
    return (mute ? 0x80U : 0x00U) | (volume & 0x7FU);
}

HAL_StatusTypeDef CS4272_ApplyVolume(CS4272_HandleTypeDef* hcs4272)
{
    HAL_StatusTypeDef status = HAL_OK;
    status |= CS4272_WriteReg(hcs4272, CS4272_DAC_CH_A_VOL_C,
                              VolumeToRegister(hcs4272->volume.outputVolume[0], hcs4272->volume.outputMute[0]));
    status |= CS4272_WriteReg(hcs4272, CS4272_DAC_CH_B_VOL_C,
                              VolumeToRegister(hcs4272->volume.outputVolume[1], hcs4272->volume.outputMute[1]));
    // ADC if format = I2S, MUTEA, MUTEB, high-pass filters
    uint8_t adcCtrl = 0x10U;
    if (hcs4272->volume.inputMute[0]) adcCtrl |= 0x08U;
    if (hcs4272->volume.inputMute[1]) adcCtrl |= 0x04U;
    status |= CS4272_WriteReg(hcs4272, CS4272_ADC_C, adcCtrl);
    if (status != HAL_OK) {
        return HAL_ERROR;
    }
    return HAL_OK;
}

uint8_t CS4272_CalculateVolumeFromDB(float volumeDB)
{
    // DAC attenuation goes from 0 dB (0x00) to -127 dB (0x7F) in 1 dB steps
    volumeDB = CLAMP(volumeDB, -127.0f, 0.0f);
    return (uint8_t)(-volumeDB + 0.5f);
}

HAL_StatusTypeDef CS4272_MuteAll(CS4272_HandleTypeDef* hcs4272)
{
    hcs4272->volume.inputMute[0] = 1;
    hcs4272->volume.inputMute[1] = 1;
    hcs4272->volume.outputMute[0] = 1;
    hcs4272->volume.outputMute[1] = 1;
    return CS4272_ApplyVolume(hcs4272);
}

HAL_StatusTypeDef CS4272_UnmuteAll(CS4272_HandleTypeDef* hcs4272)
{
    hcs4272->volume.inputMute[0] = 0;
    hcs4272->volume.inputMute[1] = 0;
    hcs4272->volume.outputMute[0] = 0;
    hcs4272->volume.outputMute[1] = 0;
    return CS4272_ApplyVolume(hcs4272);
}