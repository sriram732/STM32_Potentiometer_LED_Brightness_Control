
#include "stm32f446xx.h"
#include <stdint.h>

/* Global variables for debugger */
volatile uint16_t adc_value;
volatile float voltage;

/* GPIO PA0 for potentiometer */
void GPIO_ADC_Init(void)
{
    RCC->AHB1ENR |= (1U << 0);       // GPIOA clock enable

    GPIOA->MODER &= ~(3U << 0);
    GPIOA->MODER |=  (3U << 0);      // PA0 Analog mode

    GPIOA->PUPDR &= ~(3U << 0);      // No pull-up/down
}

/* ADC1 Clock Initialization */
void ADC1_Clock_Init(void)
{
    RCC->APB2ENR |= (1U << 8);       // ADC1 clock enable

    ADC123_COMMON->CCR &= ~(3U << 16);
    ADC123_COMMON->CCR |=  (1U << 16); // ADC clock = PCLK2 / 4// ADC clock = PCLK2 / 4
}

/* ADC1 Channel Configuration */
void ADC1_Channel_Init(void)
{
    ADC1->CR1 &= ~(3U << 24);        // 12-bit resolution

    ADC1->CR2 &= ~(1U << 1);         // Single conversion mode
    ADC1->CR2 &= ~(1U << 11);        // Right alignment

    ADC1->SQR1 &= ~(0xFU << 20);     // One conversion

    ADC1->SQR3 &= ~(0x1FU << 0);
    ADC1->SQR3 |=  (0U << 0);        // Channel 0 (PA0)
}

/* ADC Sampling Time */
void ADC1_SamplingTime_Init(void)
{
    ADC1->SMPR2 &= ~(7U << 0);
    ADC1->SMPR2 |=  (7U << 0);       // 480 ADC cycles
}

/* Enable ADC1 */
void ADC1_Enable(void)
{
    ADC1->CR2 |= (1U << 0);          // ADON

    for (volatile uint32_t i = 0; i < 10000; i++)
    {
        // Small stabilization delay
    }
}

/* Start ADC Conversion */
void ADC1_StartConversion(void)
{
    ADC1->CR2 |= (1U << 30);         // SWSTART
}

/* Wait for ADC Conversion */
void ADC1_WaitForConversion(void)
{
    while (!(ADC1->SR & (1U << 1)))
    {
        // Wait until EOC
    }
}

/* Read ADC Value */
uint16_t ADC1_ReadValue(void)
{
    return (uint16_t)ADC1->DR;       // Reading DR clears EOC
}

/* Convert ADC Value to Voltage */
float ADC1_GetVoltage(uint16_t adc_value)
{
    return ((float)adc_value * 3.3f) / 4095.0f;
}

/* TIM2 Clock Initialization */
void TIM2_Clock_Init(void)
{
    RCC->APB1ENR |= (1U << 0);       // TIM2 clock enable
}

/* TIM2 Prescaler */
void TIM2_Prescaler_Init(void)
{
    TIM2->PSC = 15;                  // 16MHz / 16 = 1MHz
}

/* TIM2 Auto Reload */
void TIM2_ARR_Init(void)
{
    TIM2->ARR = 999;                 // 1000 counts per period
}

/* TIM2 PWM Mode 1 */
void TIM2_PWM_Mode_Init(void)
{
    TIM2->CCMR1 &= ~(3U << 0);       // CC1 channel output

    TIM2->CCMR1 &= ~(7U << 4);
    TIM2->CCMR1 |=  (6U << 4);       // PWM Mode 1

    TIM2->CCMR1 |= (1U << 3);        // OC1 preload enable

    TIM2->CR1 |= (1U << 7);           // ARR preload enable
}

/* TIM2 Channel 1 Enable */
void TIM2_Channel1_Init(void)
{
    TIM2->CCER &= ~(1U << 1);        // Active high polarity
    TIM2->CCER |=  (1U << 0);        // CC1E output enable
}

/* GPIO PA5 = TIM2_CH1 = LD2 */
void GPIO_PWM_Init(void)
{
    RCC->AHB1ENR |= (1U << 0);       // GPIOA clock enable

    GPIOA->MODER &= ~(3U << 10);
    GPIOA->MODER |=  (2U << 10);     // PA5 Alternate Function

    GPIOA->AFR[0] &= ~(0xFU << 20);
    GPIOA->AFR[0] |=  (1U << 20);    // AF1 = TIM2_CH1

    GPIOA->OSPEEDR &= ~(3U << 10);
    GPIOA->OSPEEDR |=  (2U << 10);   // High speed
}

/* Start TIM2 */
void TIM2_Start(void)
{
    TIM2->EGR |= (1U << 0);          // Generate update event

    TIM2->SR &= ~(1U << 0);          // Clear update flag

    TIM2->CR1 |= (1U << 0);          // Counter enable
}

/* Main Program */
int main(void)
{

    SCB->CPACR |= (0xFU << 20);

    __DSB();
    __ISB();
    /* ADC Initialization */
    GPIO_ADC_Init();

    ADC1_Clock_Init();
    ADC1_Channel_Init();
    ADC1_SamplingTime_Init();
    ADC1_Enable();

    /* PWM Initialization */
    TIM2_Clock_Init();
    TIM2_Prescaler_Init();
    TIM2_ARR_Init();
    TIM2_PWM_Mode_Init();
    TIM2_Channel1_Init();

    GPIO_PWM_Init();

    TIM2->CCR1 = 0;                  // LED initially OFF

    TIM2_Start();

    while (1)
    {
        /* Read potentiometer */
        ADC1_StartConversion();

        ADC1_WaitForConversion();

        adc_value = ADC1_ReadValue();

        /* Convert ADC reading to voltage */
        voltage = ADC1_GetVoltage(adc_value);

        /* ADC 0-4095 mapped to PWM 0-1000 */
        TIM2->CCR1 = (uint32_t)adc_value * 1000U / 4095U;
    }
}
