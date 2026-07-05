#include "app.h"
#include "main.h"
#include <stdio.h>
#include <string.h>

extern UART_HandleTypeDef huart1;
extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim3;

static uint16_t adc_raw = 0;
static uint16_t voltage_mv = 0;

static uint16_t setpoint_mv = 1650;
static int16_t error_mv = 0;
static uint8_t output_percent = 0;
static uint16_t deadband_mv = 50;

static char msg[96];

static uint16_t App_ReadAdcRaw(void)
{
    uint16_t value = 0;

    HAL_ADC_Start(&hadc1);

    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
    {
        value = HAL_ADC_GetValue(&hadc1);
    }

    HAL_ADC_Stop(&hadc1);

    return value;
}

void App_Init(void)
{
    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
    HAL_UART_Transmit(&huart1, (uint8_t*)"APP START\r\n", 11, 100);
}

static void App_SetPwmOutput(uint8_t percent)
{
    if (percent > 100)
    {
        percent = 100;
    }

    uint32_t pulse = (percent * 999UL) / 100UL;

    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
}

void App_Loop(void)
{
    adc_raw = App_ReadAdcRaw();

    voltage_mv = (uint16_t)((adc_raw * 3243UL) / 4095UL);

    error_mv = (int16_t)setpoint_mv - (int16_t)voltage_mv;

    if(error_mv > deadband_mv)
    {
        if(output_percent < 100)
        {
            output_percent++;
        }
    }
    else if(error_mv < -(int16_t)deadband_mv)
    {
        if(output_percent > 0)
        {
            output_percent--;
        }
    }
    
    App_SetPwmOutput(output_percent);

    snprintf(msg, sizeof(msg), "SetPoint=%u | Output=%u | Error=%d | Outputpercent=%u\r\n", setpoint_mv, voltage_mv, error_mv, output_percent);

    HAL_UART_Transmit(&huart1, (uint8_t*)msg, strlen(msg), 100);

    HAL_GPIO_TogglePin(GPIOC, GPIO_PIN_13);

    HAL_Delay(300);
}
