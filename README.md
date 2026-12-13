![Language](https://img.shields.io/badge/Language-Embedded%20C-blue) ![MCU](https://img.shields.io/badge/MCU-STM32F412ZG-green) ![Interface](https://img.shields.io/badge/Interface-I2S-orange) ![Development](https://img.shields.io/badge/Development-Bare%20Metal-red)

# SoundSync – STM32F412ZG Bare-Metal I2S Driver with INMP441 MEMS Microphone

## 1. Project Overview

SoundSync is a bare-metal embedded audio processing project developed using the STM32 NUCLEO-F412ZG development board and the INMP441 digital MEMS microphone.

The project implements custom register-level I2S and INMP441 drivers to acquire signed 24-bit digital audio samples, analyse their amplitude, and control the three onboard LEDs according to sound intensity.

The primary objective is to understand I2S communication, peripheral clock configuration, digital audio acquisition and microphone driver development without relying on STM32 HAL or CMSIS device headers.

## 2. Project Objectives

-   Develop a register-level I2S peripheral driver.
-   Configure the dedicated PLLI2S audio clock using RCC registers.
-   Develop a device-specific driver for the INMP441 microphone.
-   Acquire and reconstruct signed 24-bit audio samples.
-   Implement polling-based audio reception and channel synchronization.
-   Analyse audio amplitude and control the onboard LEDs in response to music and other sounds.

## 3. Hardware Requirements

  |Component                            |    Quantity  |
  |------------------------------------ | -------------|
  |STM32 NUCLEO-F412ZG                  |            1 |
  |INMP441 I2S MEMS microphone module   |            1 |
  |Jumper wires                         |  As required |
  |USB cable                            |            1 |

## 4. System Architecture

``` mermaid
flowchart TD
    A[Sound or music] --> B[INMP441 MEMS microphone]
    B -->|I2S serial data| C[STM32F412ZG I2S2 peripheral]
    C --> D[Bare-metal I2S driver]
    D --> E[INMP441 driver: sample reconstruction]
    E --> F[256-sample audio buffer]
    F --> G[Audio amplitude analysis]
    G --> H[Green LED PB0]
    G --> I[Blue LED PB7]
    G --> J[Red LED PB14]
    K[RCC and PLLI2S] --> C
    C -->|SCK and WS| B
```

## 5. INMP441 Microphone

The INMP441 is an omnidirectional digital MEMS microphone with an integrated analogue-to-digital converter and an I2S digital interface. It converts acoustic pressure into an electrical signal, digitizes it internally and transmits audio samples through its serial data pin. An external MCU ADC is not required.

  Parameter                     Specification
  ----------------------------- ------------------------------------------
  Microphone type               Omnidirectional digital MEMS
  Communication interface       I2S
  Audio data format             Signed 24-bit two's complement
  Frequency response            60 Hz to 15 kHz (nominal specified band)
  Signal-to-noise ratio         61 dBA typical
  Sensitivity                   -26 dBFS typical
  Supply used in this project   3.3 V
  Channel selection             Left or right using L/R pin

The microphone operates as an I2S slave. The STM32 generates the serial clock (SCK) and word select (WS), while the microphone transmits digital audio through SD. Connecting L/R to GND selects the left channel.

## 6. Hardware Pin Connections

  |INMP441 pin   |STM32F412ZG pin   |Function                |
  |------------- |----------------- |------------------------|
  |VDD           |3.3 V             |Power supply            |
  |GND           |GND               |Common ground           |
  |SCK           |PB13 (AF5)        |I2S2 serial clock       |
  |WS            |PB12 (AF5)        |I2S2 word select        |
  |SD            |PB15 (AF5)        |I2S2 serial data input  |
  |L/R           |GND               |Left channel selection  |

  |Onboard LED   |GPIO   |Function                |
  |------------- |------ |------------------------|
  |LD1 (Green)   |PB0    |Low sound intensity     |
  |LD2 (Blue)    |PB7    |Medium sound intensity  |
  |LD3 (Red)     |PB14   |High sound intensity    |

Use a 3.3 V supply, not 5 V. Add a 100 kΩ pull-down on SD if one is not already provided by the microphone module.

## 7. I2S and Clock Configuration

The STM32 operates in I2S master receiver mode using the Philips I2S standard. The dedicated PLLI2S provides the audio kernel clock independently of the APB peripheral bus clock.
                                      
|Configuration                    |Value            |  
|  ------------------------------ |-----------------|  
|  System clock                   |100 MHz          |  
|  HSE clock                      |8 MHz            |  
|  PLLI2S M / N / R               |5 / 128 / 5      |  
|  I2S kernel clock               |40.96 MHz        |  
|  I2S peripheral                 |I2S2 (APB1)      |  
|  Operating mode                 |Master receiver  |  
|  I2S standard                   |Philips          |  
|  Data length                    |24 bits          |  
|  Channel slot length            |32 bits          |  
|  I2S prescaler                  |20               |  
|  ODD                            |0                |  
|  Master clock output            |Disabled         |  
|  Sampling frequency (nominal)   |16 kHz           |  
|  Serial clock (nominal)         |1.024 MHz        |  

### Clock calculation

``` text
PLLI2S input = 8 MHz / 5 = 1.6 MHz
PLLI2S VCO   = 1.6 MHz × 128 = 204.8 MHz
I2SCLK       = 204.8 MHz / 5 = 40.96 MHz
SCK          = 40.96 MHz / (2 × 20 + 0) = 1.024 MHz
Fs           = 1.024 MHz / 64 = 16 kHz
```

These are calculated clock values for the intended RCC configuration, not measured results.

## 8. Bare-Metal Driver Development

### 8.1 RCC Driver

The RCC driver configures the system clock, dedicated PLLI2S clock, I2S kernel clock source and peripheral clock gating.

The Bare-Metal driver used.
-   [RCC_Driver.c](https://github.com/HariHaranio/STM32F412xG_bare_mate_Drivers/blob/main/Src/RCC_Driver.c)
-   [RCC_Driver.h](https://github.com/HariHaranio/STM32F412xG_bare_mate_Drivers/blob/main/Inc/RCC_Driver.h)

  ---------------------------------------------------------------------------------------------------------
  Function                            Purpose
  ----------------------------------- ---------------------------------------------------------------------
  `RCC_Config_HSE_SystemClock()`      Configure the system clock and invoke the audio clock configuration

  `RCC_Config_PLLI2S_Clock()`         Configure and enable PLLI2S

  `RCC_Enable_I2S()`                  Enable the selected I2S peripheral bus clock

  `RCC_Disable_I2S()`                 Disable the selected I2S peripheral bus clock
  ---------------------------------------------------------------------------------------------------------

### 8.2 I2S Driver

Files: `I2S_Driver.h` and `I2S_Driver.c`.

The Bare-Metal driver used.
- [I2S_Driver.h](https://github.com/HariHaranio/STM32F412xG_bare_mate_Drivers/blob/main/Inc/I2S_Driver.h)
- [I2S_Driver.c](https://github.com/HariHaranio/STM32F412xG_bare_mate_Drivers/blob/main/Src/I2S_Driver.c)

The driver provides register-level peripheral configuration, GPIO alternate-function configuration, enable/disable operations and polling-based data transmission and reception. Its instance selection covers I2S1 through I2S5; this application uses I2S2 only.

  -------------------------------------------------------------------------------------------
  Function                            Purpose
  ----------------------------------- -------------------------------------------------------
  `I2S_Init()`                        Initialize the I2S peripheral and prescaler

  `I2S_DeInit()`                      Disable I2S and its peripheral clock

  `I2S_ConfigureGPIO()`               Configure I2S GPIO alternate functions

  `I2S_Enable()`                      Enable I2S communication

  `I2S_Disable()`                     Disable I2S communication

  `I2S_ReceiveData()`                 Receive 16-bit data-register transfers using polling

  `I2S_TransmitData()`                Transmit 16-bit data-register transfers using polling
  -------------------------------------------------------------------------------------------

The driver uses `SPI_CR1`, `SPI_I2SCFGR`, `SPI_I2SPR`, `SPI_SR` and `SPI_DR` registers. Status flags and timeout counters are used to manage polling-based communication and report errors. Transmission support is part of the driver but is not used by this microphone application.

### 8.3 INMP441 Microphone Driver

Files: `INMP441_Driver.h` and `INMP441_Driver.c`.

The microphone driver builds on the generic I2S driver and handles microphone-specific configuration, channel synchronization, audio sample reconstruction and buffered acquisition.

  ----------------------------------------------------------------------------------------------
  Function                            Purpose
  ----------------------------------- ----------------------------------------------------------
  `INMP441_Init()`                    Configure I2S for the microphone

  `INMP441_DeInit()`                  Deinitialize the microphone interface

  `INMP441_Enable()`                  Enable audio reception

  `INMP441_Disable()`                 Disable audio reception

  `INMP441_Synchronize()`             Synchronize reception to the beginning of a stereo frame

  `INMP441_ConvertSample()`           Reconstruct a signed 24-bit sample from two halfwords

  `INMP441_ReadSample()`              Receive one sample from the selected channel

  `INMP441_ReadSamples()`             Receive multiple samples into an audio buffer
  ----------------------------------------------------------------------------------------------

### Audio sample reconstruction

The I2S frame contains two 32-bit channel slots. In 24-bit mode, the STM32 data register is accessed twice per channel. The selected channel's 24 valid bits are reconstructed from two 16-bit transfers, and the unused low eight bits are discarded.

``` text
Aligned I2S frame (64 clock cycles)

|       Left channel (32 bits)       |      Right channel (32 bits)       |
|  --------------------------------- | -----------------------------------|
| 24-bit audio data | 8 unused bits  | 24-bit slot data | 8 unused bits   |
| Halfword 0        | Halfword 1     | Halfword 2       | Halfword 3      |
```


Only the left channel carries valid microphone audio in this configuration; the inactive channel is discarded.

``` c
int32_t INMP441_ConvertSample(uint16_t MSB, uint16_t LSB)
{
    uint32_t RawData;
    int32_t Sample;

    RawData = ((uint32_t)MSB << 16U) | (uint32_t)LSB;
    RawData >>= 8U;

    Sample = (int32_t)RawData;

    if(RawData & 0x00800000U)
    {
        Sample -= 0x01000000;
    }

    return Sample;
}
```

The resulting signed sample range is -8,388,608 to +8,388,607.

## 9. Application Working Principle

1.  Configure the system clock, PLLI2S and SysTick.
2.  Initialize all three onboard LEDs and turn them off.
3.  Initialize and enable the INMP441 microphone interface.
4.  Wait 500 ms for microphone startup settling.
5.  Synchronize the I2S channel before acquiring audio.
6.  Receive 256 signed audio samples into the application buffer.
7.  Calculate minimum, maximum, absolute peak and peak-to-peak amplitude.
8.  Update the three LEDs according to the measured peak amplitude.
9.  Repeat the acquisition. On synchronization or reception failure, turn off all LEDs, wait 10 ms and retry.

At 16 kHz, each 256-sample buffer represents a nominal 16 ms of audio and occupies 1024 bytes of RAM.

### Audio processing functions

  ----------------------------------------------------------------------------------------------------
  Function                            Purpose
  ----------------------------------- ----------------------------------------------------------------
  `Audio_ProcessSamples()`            Calculate audio minimum, maximum, peak and peak-to-peak values

  `Audio_LEDControl()`                Control the three LEDs according to peak amplitude

  `Audio_ResetLEDs()`                 Turn off all LEDs and clear their state variables
  ----------------------------------------------------------------------------------------------------

``` text
AudioMin        = minimum sample value
AudioMax        = maximum sample value
AudioPeak       = maximum absolute sample value
AudioPeakToPeak = AudioMax - AudioMin
```

### Music-reactive LED control

``` c
#define LED_GREEN_THRESHOLD     50000L
#define LED_BLUE_THRESHOLD      150000L
#define LED_RED_THRESHOLD       300000L
```

  Audio peak (raw counts)   Green   Blue   Red
  ------------------------- ------- ------ -----
  Below 50,000              OFF     OFF    OFF
  50,000--149,999           ON      OFF    OFF
  150,000--299,999          ON      ON     OFF
  300,000 and above         ON      ON     ON

The LEDs form a cumulative audio level indicator. The thresholds are adjustable and are not calibrated sound pressure levels. The application reacts to sound amplitude, not individual music frequencies or spoken commands.

## 10. Firmware Modules

The following is a logical module overview, not a verified repository directory tree.

``` text
Application
  main.c / main.h
Device driver
  INMP441_Driver.c / INMP441_Driver.h
Peripheral drivers
  I2S_Driver.c / I2S_Driver.h
  RCC_Driver.c / RCC_Driver.h
  GPIO_Driver.c / GPIO_Driver.h
  SysTick_Driver.c / SysTick_Driver.h
  PWR and FLASH drivers
Register definitions
  stm32f412xG.h
  stm32f412xg_macros.h
```

## 11. Getting Started

1.  Open the firmware project in STM32CubeIDE or the configured ARM GCC development environment.
2.  Ensure the custom driver sources and headers are included in the build.
3.  Verify that the RCC system clock initialization configures PLLI2S as described above.
4.  Connect the INMP441 according to the wiring table.
5.  Build and flash the firmware to the NUCLEO-F412ZG board.
6.  Play music near the microphone and observe the onboard LEDs.
7.  Adjust the LED thresholds to suit the measured audio amplitude. Use debugger watch variables such as `AudioStatus`, `AudioPeak` and `AudioBuffer` to inspect operation.

## 12. Current Implementation and Limitations

-   Register-level I2S and microphone driver implementation.
-   Polling-based acquisition with channel synchronization and error handling.
-   Signed 24-bit sample reconstruction and 256-sample buffering.
-   Three-level amplitude-based onboard LED visualization.
-   No DMA-based continuous acquisition yet; polling and processing can introduce sample gaps.
-   Hardware validation, actual sampling frequency and channel alignment should be confirmed on the target board.

## 13. References

-   [INMP441 Datasheet](https://www.mouser.com/datasheet/2/400/INMP441-1112508.pdf)
-   [STM32F412 Reference Manual -- RM0402](https://www.st.com/resource/en/reference_manual/rm0402-stm32f412-advanced-armbased-32bit-mcus-stmicroelectronics.pdf)
-   [STM32 Nucleo-144 User Manual -- UM1974](https://www.st.com/resource/en/user_manual/dm00244518-stm32-nucleo144-boards-mb1137-stmicroelectronics.pdf)
