#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "I2S_Driver.h"
#include "RCC_Driver.h"
#include "GPIO_Driver.h"
#include "SysTick_Driver.h"
#include "INMP441_Driver.h"

//Application macros

#define AUDIO_BUFFER_SIZE       256U
#define AUDIO_TIMEOUT           100000U
#define LED_GREEN_THRESHOLD     50000L
#define LED_BLUE_THRESHOLD      150000L
#define LED_RED_THRESHOLD       300000L
#define DISPLAY_INTERVAL        10U

// Onboard green LED - PB0
GPIO_PINCONFIG_T LED1 = {
    .pin           = 0,
    .mode          = GPIO_MODE_OUTPUT,
    .otype         = GPIO_OTYPE_PP,
    .pupdr         = GPIO_NO_PULL,
    .speed         = GPIO_SPEED_LOW,
    .alternatefunc = 0
};

// Onboard blue LED - PB7
GPIO_PINCONFIG_T LED2 = {
    .pin           = 7,
    .mode          = GPIO_MODE_OUTPUT,
    .otype         = GPIO_OTYPE_PP,
    .pupdr         = GPIO_NO_PULL,
    .speed         = GPIO_SPEED_LOW,
    .alternatefunc = 0
};

// Onboard red LED - PB14
GPIO_PINCONFIG_T LED3 = {
    .pin           = 14,
    .mode          = GPIO_MODE_OUTPUT,
    .otype         = GPIO_OTYPE_PP,
    .pupdr         = GPIO_NO_PULL,
    .speed         = GPIO_SPEED_LOW,
    .alternatefunc = 0
};


// INMP441 microphone configuration

INMP441_Config_t Microphone = {
    .I2S_Config = {
        .I2Sx          = I2S2,
        .Mode          = I2S_MASTER_RX,
        .Standard      = I2S_STANDARD_PHILIPS,
        .DataLength    = I2S_DATA_LEN_24BIT,
        .ChannelLength = I2S_CHANNEL_LEN_32BIT,
        .ClockPolarity = I2S_CPOL_LOW,
        .PCMSync       = I2S_PCM_SHORT_FRAME,
        .MasterClock   = I2S_MCLK_DISABLE,
        .Odd           = I2S_PRESCALER_EVEN,
        .AsyncStart    = I2S_ASYNC_DISABLE,
        .Prescaler     = 20U
    },
    .Channel = INMP441_CHANNEL_LEFT
};


// Audio variables

int32_t AudioBuffer[AUDIO_BUFFER_SIZE];

int32_t AudioMin = 0;
int32_t AudioMax = 0;
int32_t AudioPeak = 0;
int32_t AudioPeakToPeak = 0;

I2S_Status_t AudioStatus;
uint32_t DisplayCount = 0U;

// LED state variables

uint8_t LED1_State = 0U;
uint8_t LED2_State = 0U;
uint8_t LED3_State = 0U;

//Function prototypes
void Audio_ProcessSamples(int32_t *Buffer, uint32_t Length); // Audio sample processing
void Audio_LEDControl(void); //Music-based LED control
void Audio_ResetLEDs(void); //Turn OFF all onboard LEDs

int main(void){

    RCC_Config_HSE_SystemClock();// Configure system clock and PLLI2S

    SysTick_Init();//Initialize SysTick

    RCC_Enable_GPIO(GPIOB);
    GPIO_Init(GPIOB, &LED1);
    GPIO_Init(GPIOB, &LED2);
    GPIO_Init(GPIOB, &LED3);

    Audio_ResetLEDs();


    INMP441_Init(&Microphone);    //Init the INMP441
    INMP441_Enable(&Microphone);  //Enable the INMP441


    SysTick_DelayMs(500);// Allow microphone startup settling

    while(1){

        AudioStatus = INMP441_Synchronize(&Microphone,AUDIO_TIMEOUT);	//Synchronize I2S channel */

        /* Check synchronization status */
        if(AudioStatus != I2S_OK){
            Audio_ResetLEDs();
            DisplayCount = 0U;
            SysTick_DelayMs(10);
            continue;
        }
        /* Receive microphone audio samples */
        AudioStatus = INMP441_ReadSamples(&Microphone,AudioBuffer,AUDIO_BUFFER_SIZE,AUDIO_TIMEOUT);
        /* Check audio reception status */
        if(AudioStatus == I2S_OK){

            Audio_ProcessSamples(  AudioBuffer,AUDIO_BUFFER_SIZE);  //Calculate audio amplitude
            Audio_LEDControl();			// Control all three onboard LEDs
            DisplayCount++; //Increment display counter
            /*
             * Transmit audio information once every
             * ten successful acquisitions.
             */
            if(DisplayCount >= DISPLAY_INTERVAL){
                DisplayCount = 0U;
            }
        }else{
            /* Turn OFF all LEDs on reception error */
            Audio_ResetLEDs();
            DisplayCount = 0U;
            SysTick_DelayMs(10);
        }
    }
}

void Audio_ProcessSamples(int32_t *Buffer,uint32_t Length){
    uint32_t i;
    int32_t Sample;
    int32_t AbsoluteSample;
    /* Validate parameters */
    if((Buffer == 0) || (Length == 0U)){
        return;
    }
    /* Initialize audio parameters */
    AudioMin = Buffer[0];
    AudioMax = Buffer[0];
    AudioPeak = 0;

    for(i = 0U; i < Length; i++){
        Sample = Buffer[i];
        /* Calculate minimum amplitude */
        if(Sample < AudioMin){
            AudioMin = Sample;
        }
        /* Calculate maximum amplitude */
        if(Sample > AudioMax){
            AudioMax = Sample;
        }
        /* Calculate absolute amplitude */
        if(Sample < 0){
            AbsoluteSample = -Sample;
        }
        else{
            AbsoluteSample = Sample;
        }
        /* Calculate peak amplitude */
        if(AbsoluteSample > AudioPeak){
            AudioPeak = AbsoluteSample;
        }
    }
    /* Calculate peak-to-peak amplitude */
    AudioPeakToPeak = AudioMax - AudioMin;
}

void Audio_LEDControl(void){
	// Green LED - Low sound intensity

    if(AudioPeak >= LED_GREEN_THRESHOLD){
        GPIO_SetPin(GPIOB, LED1.pin);
        LED1_State = 1U;
    }else{
        GPIO_ResetPin(GPIOB, LED1.pin);
        LED1_State = 0U;
    }

    //Blue LED - Medium sound intensity
    if(AudioPeak >= LED_BLUE_THRESHOLD){
        GPIO_SetPin(GPIOB, LED2.pin);
        LED2_State = 1U;
    }else {
        GPIO_ResetPin(GPIOB, LED2.pin);
        LED2_State = 0U;
    }

    // Red LED - High sound intensity
    if(AudioPeak >= LED_RED_THRESHOLD){
        GPIO_SetPin(GPIOB, LED3.pin);
        LED3_State = 1U;
    }else{
        GPIO_ResetPin(GPIOB, LED3.pin);
        LED3_State = 0U;
    }
}

void Audio_ResetLEDs(void){
    GPIO_ResetPin(GPIOB, LED1.pin);
    GPIO_ResetPin(GPIOB, LED2.pin);
    GPIO_ResetPin(GPIOB, LED3.pin);

    LED1_State = 0U;
    LED2_State = 0U;
    LED3_State = 0U;
}
