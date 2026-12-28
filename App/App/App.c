#include "App.h"
#include "main.h"
#include "printf.h"
#include "stm32f4xx_hal_def.h"

extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim3; 
extern UART_HandleTypeDef huart1;

#define ADC_DATA_SIZE (2)

// DMA writes halfwords. The HAL API takes a word-aligned address.
_Alignas(uint32_t) volatile uint16_t adc_data[ADC_DATA_SIZE];
uint16_t processing_buffer[ADC_DATA_SIZE];
uint32_t lost_blocks = 0;
volatile uint8_t snapshot = 0;
volatile uint8_t processed = 0;
char message[128];

void app_init()
{
    HAL_StatusTypeDef adc_status = 
        HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_data, ADC_DATA_SIZE);
    
    HAL_StatusTypeDef tim_status = 
        HAL_TIM_Base_Start(&htim3);

    if ((adc_status != HAL_OK) ||
        (tim_status != HAL_OK))
        Error_Handler();
}

void app_while()
{
    //event not occured
    if (snapshot == processed)
        return;

    snapshot = processed;

    for (size_t i = 0; i < ADC_DATA_SIZE; i++)
    {
        processing_buffer[i] = adc_data[i];
    }

    if (snapshot != processed)
        lost_blocks++;
    else
    {
        // Keep the message buffer intact while UART is busy.
        if (HAL_UART_GetState(&huart1) != HAL_UART_STATE_READY)
        {
            lost_blocks++; 
            return;   
        }

        uint8_t len;
        len = sprintf_(message, 
            "ADC data1 = %u\n \
            ADC data2 = %u\n \
            Lost block = %lu\n", 
                    processing_buffer[0], processing_buffer[1], lost_blocks);
        HAL_StatusTypeDef uart_status;
        uart_status = HAL_UART_Transmit_IT(&huart1, (uint8_t*)message, len);
        if (uart_status != HAL_OK)
            lost_blocks++;
    }
}
