#include "INMP441_Driver.h"
#include "stm32f412xG.h"
#include "stm32f412xg_macros.h"


void INMP441_Init(INMP441_Config_t *Config) {
    /* Validate configuration pointer */
    if(Config == 0) {
        return;
    }

    /* Configure I2S operating mode */
    Config->I2S_Config.Mode = I2S_MASTER_RX;

    /* Configure Philips I2S standard */
    Config->I2S_Config.Standard = I2S_STANDARD_PHILIPS;

    /* Configure 24-bit audio data */
    Config->I2S_Config.DataLength = I2S_DATA_LEN_24BIT;

    /* Configure 32-bit channel length */
    Config->I2S_Config.ChannelLength = I2S_CHANNEL_LEN_32BIT;

    /* Configure clock polarity */
    Config->I2S_Config.ClockPolarity = I2S_CPOL_LOW;

    /* Configure PCM synchronization */
    Config->I2S_Config.PCMSync = I2S_PCM_SHORT_FRAME;

    /* Disable master clock output */
    Config->I2S_Config.MasterClock = I2S_MCLK_DISABLE;

    /* Configure even prescaler */
    Config->I2S_Config.Odd = I2S_PRESCALER_EVEN;

    /* Disable asynchronous start */
    Config->I2S_Config.AsyncStart = I2S_ASYNC_DISABLE;

    /*
     * I2S Clock = 40.96 MHz
     * Sampling Frequency = 16 kHz
     * I2SDIV = 20
     * ODD = 0
     */
    Config->I2S_Config.Prescaler = 20U;

    /* Initialize I2S peripheral */
    I2S_Init(&Config->I2S_Config);
}

void INMP441_DeInit(INMP441_Config_t *Config) {
    if(Config == 0) {
        return;
    }

    I2S_DeInit(&Config->I2S_Config);
}

void INMP441_Enable(INMP441_Config_t *Config) {
    if(Config == 0) {
        return;
    }

    I2S_Enable(&Config->I2S_Config);
}

void INMP441_Disable(INMP441_Config_t *Config){

    if(Config == 0) {
        return;
    }

    I2S_Disable(&Config->I2S_Config);
}

int32_t INMP441_ConvertSample(uint16_t MSB, uint16_t LSB) {
    uint32_t RawData;
    int32_t Sample;

    /* Combine two 16-bit data register values */
    RawData = ((uint32_t)MSB << 16U) |  (uint32_t)LSB;

    /* Remove the unused lower 8 bits */
    RawData >>= 8U;

    /* Convert to signed 24-bit audio data */
    Sample = (int32_t)RawData;

    /* Perform sign extension */
    if(RawData & 0x00800000U) {
        Sample -= 0x01000000;
    }

    return Sample;
}

I2S_Status_t INMP441_Synchronize(INMP441_Config_t *Config,uint32_t Timeout) {

    I2S_RegDef_t *I2Sx;

    uint32_t Status;
    uint32_t PreviousChannel;
    uint32_t CurrentChannel;
    uint32_t TimeoutCount;

    uint8_t PreviousValid = 0U;

    /* Validate configuration */
    if(Config == 0){
        return I2S_ERROR;
    }

    I2Sx = Config->I2S_Config.I2Sx;

    /* Validate peripheral */
    if((I2Sx != I2S1) && (I2Sx != I2S2) && (I2Sx != I2S3) &&  (I2Sx != I2S4) && (I2Sx != I2S5)) {
        return I2S_ERROR;
    }

    if(!(I2Sx->I2SCFGR & SPI_I2SCFGR_I2SE_Msk)) {
        return I2S_ERROR;
    }

    PreviousChannel = 0U;
    TimeoutCount = Timeout;

    while(1){
        Status = I2Sx->SR;

        /* Clear overrun and restart synchronization */
        if(Status & SPI_SR_OVR_Msk) {
            (void)I2Sx->DR;
            (void)I2Sx->SR;

            PreviousValid = 0U;
        }
        else if(Status & SPI_SR_RXNE_Msk) {
            /* Identify the received channel */
            CurrentChannel = (Status & SPI_SR_CHSIDE_Msk) >>  SPI_SR_CHSIDE_Pos;

            /* Detect right-to-left transition */
            if((PreviousValid != 0U) && (PreviousChannel == 1U) && (CurrentChannel == 0U)){
                /*
                 * Leave the first left-channel
                 * halfword in DR for reception.
                 */
                return I2S_OK;
            }

            /* Discard data until synchronized */
            (void)I2Sx->DR;

            PreviousChannel = CurrentChannel;
            PreviousValid = 1U;
        }

        if(TimeoutCount == 0U) {
            return I2S_TIMEOUT;
        }

        TimeoutCount--;
    }
}

I2S_Status_t INMP441_ReadSample(INMP441_Config_t *Config, int32_t *Sample,uint32_t Timeout){
    uint16_t RxBuffer[INMP441_FRAME_LENGTH];

    I2S_Status_t Status;

    /* Validate parameters */
    if((Config == 0) || (Sample == 0)){
        return I2S_ERROR;
    }

    if((Config->Channel != INMP441_CHANNEL_LEFT) && (Config->Channel != INMP441_CHANNEL_RIGHT)) {
        return I2S_ERROR;
    }

    /* Receive one complete I2S frame */
    Status = I2S_ReceiveData(&Config->I2S_Config,  RxBuffer, INMP441_FRAME_LENGTH,Timeout);

    if(Status != I2S_OK){
        return Status;
    }

    /* Select the left channel */
    if(Config->Channel == INMP441_CHANNEL_LEFT)  {
        *Sample = INMP441_ConvertSample(RxBuffer[0],
                                       RxBuffer[1]);
    }

    /* Select the right channel */
    else{
        *Sample = INMP441_ConvertSample(RxBuffer[2], RxBuffer[3]);
    }
    return I2S_OK;
}

I2S_Status_t INMP441_ReadSamples(INMP441_Config_t *Config,int32_t *Buffer,uint32_t Length,uint32_t Timeout) {
    I2S_Status_t Status;

    /* Validate parameters */
    if((Config == 0) || (Buffer == 0) || (Length == 0U)){
        return I2S_ERROR;
    }
    while(Length > 0U){
        /* Receive one audio sample */
        Status = INMP441_ReadSample(Config,Buffer, Timeout);
        if(Status != I2S_OK){
            return Status;
        }
        Buffer++;
        Length--;
    }
    return I2S_OK;
}
