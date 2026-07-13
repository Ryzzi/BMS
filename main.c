#include "stm32f10x.h"
#include "gpio.h"
#include "i2c.h"
#include "adc.h"
#include "uart.h"
#include "timer.h"
#include "bms.h"
#include "ds18b20.h"

bms_data_t bms;

void MySystemInit(void)
{
    RCC_DeInit();
    RCC_HSEConfig(RCC_HSE_ON);
    while(RCC_GetFlagStatus(RCC_FLAG_HSERDY) == RESET);
    RCC_PLLConfig(RCC_PLLSource_HSE_Div1, RCC_PLLMul_9);
    RCC_PLLCmd(ENABLE);
    while(RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while(RCC_GetSYSCLKSource() != 0x08);
}

int main(void)
{
    MySystemInit();
    GPIO_Init();
    I2C_Init();
    ADC_Init();
    UART_Init();
    Timer_Init();
    DS18B20_Init();
    BMS_Init(&bms);
    
    uint32_t tick_500 = Get_Tick();
    uint32_t tick_800 = Get_Tick();
    uint32_t tick_2000 = Get_Tick();
    uint32_t tick_10000 = Get_Tick();
    
    uint8_t osc_500_prev = 0;
    uint8_t osc_800_prev = 0;
    uint8_t osc_2000_prev = 0;
    uint8_t osc_10000_prev = 0;
    
    while(1)
    {
        uint8_t osc_500 = 0, osc_800 = 0, osc_2000 = 0, osc_10000 = 0;
        
        if(Get_Tick() - tick_500 >= 500) { tick_500 += 500; osc_500 = 1; }
        if(Get_Tick() - tick_800 >= 800) { tick_800 += 800; osc_800 = 1; }
        if(Get_Tick() - tick_2000 >= 2000) { tick_2000 += 2000; osc_2000 = 1; }
        if(Get_Tick() - tick_10000 >= 10000) { tick_10000 += 10000; osc_10000 = 1; }
        
        if(osc_500 && !osc_500_prev)
        {
            BMS_Read_Cell_Data(&bms, bms.i);
            BMS_Update_Cell_Status(&bms, bms.i - 1);
            
            if(bms.i < bms.n)
            {
                bms.i++;
            }
            else
            {
                BMS_Calculate_Pack_Status(&bms);
                BMS_Update_Current_Sensor(&bms);
                BMS_Update_Temperature();
                BMS_Update_SOC(&bms);
                BMS_Control_Relays(&bms);
                BMS_Manage_Balancing(&bms);
            }
        }
        
        if(osc_800 && !osc_800_prev)
        {
            BMS_Send_Cell_Command(&bms, bms.i);
        }
        
        osc_500_prev = osc_500;
        osc_800_prev = osc_800;
        osc_2000_prev = osc_2000;
        osc_10000_prev = osc_10000;
    }
}
