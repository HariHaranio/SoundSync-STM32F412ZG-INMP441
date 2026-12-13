#ifndef INMP441_DRIVER_H_
#define INMP441_DRIVER_H_

#include <stdint.h>
#include "I2S_Driver.h"

/* INMP441 audio parameters */
#define INMP441_SAMPLE_RATE       16000U
#define INMP441_DATA_LENGTH       24U
#define INMP441_CHANNEL_LENGTH    32U

#define INMP441_SAMPLE_MAX        8388607
#define INMP441_SAMPLE_MIN       (-8388608)

#define INMP441_FRAME_LENGTH      4U

/* Microphone channel selection */
typedef enum{
    INMP441_CHANNEL_LEFT  = 0U,
    INMP441_CHANNEL_RIGHT = 1U
}INMP441_Channel_t;


/* INMP441 configuration structure */
typedef struct{
    I2S_Config_t       I2S_Config;
    INMP441_Channel_t  Channel;
}INMP441_Config_t;


/* Function prototypes */

void INMP441_Init(INMP441_Config_t *Config);
void INMP441_DeInit(INMP441_Config_t *Config);
void INMP441_Enable(INMP441_Config_t *Config);
void INMP441_Disable(INMP441_Config_t *Config);
int32_t INMP441_ConvertSample(uint16_t MSB, uint16_t LSB);
I2S_Status_t INMP441_Synchronize(INMP441_Config_t *Config,uint32_t Timeout);
I2S_Status_t INMP441_ReadSample(INMP441_Config_t *Config,int32_t *Sample,uint32_t Timeout);
I2S_Status_t INMP441_ReadSamples(INMP441_Config_t *Config,int32_t *Buffer,uint32_t Length,uint32_t Timeout);

#endif
