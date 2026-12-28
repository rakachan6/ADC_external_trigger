#include "stm32f4xx.h"

extern volatile uint8_t processed;

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    processed++;
}