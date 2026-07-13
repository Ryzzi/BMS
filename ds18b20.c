#include "stm32f10x.h"
#include "ds18b20.h"
#include "timer.h"

static void DS18B20_SetOutput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = DS18B20_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DS18B20_GPIO_PORT, &GPIO_InitStructure);
}

static void DS18B20_SetInput(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = DS18B20_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DS18B20_GPIO_PORT, &GPIO_InitStructure);
}

static void DS18B20_DelayUs(uint16_t us)
{
    for(uint16_t i = 0; i < us; i++)
    {
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
        __NOP();
    }
}

void DS18B20_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    DS18B20_SetOutput();
    GPIO_SetBits(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN);
}

uint8_t DS18B20_Reset(void)
{
    uint8_t presence = 0;
    
    DS18B20_SetOutput();
    GPIO_ResetBits(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN);
    DS18B20_DelayUs(480);
    
    DS18B20_SetInput();
    DS18B20_DelayUs(60);
    
    if(GPIO_ReadInputDataBit(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN) == 0)
        presence = 1;
    
    DS18B20_DelayUs(420);
    
    DS18B20_SetOutput();
    GPIO_SetBits(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN);
    
    return presence;
}

void DS18B20_WriteBit(uint8_t bit)
{
    DS18B20_SetOutput();
    GPIO_ResetBits(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN);
    
    if(bit)
    {
        DS18B20_DelayUs(6);
        DS18B20_SetOutput();
        GPIO_SetBits(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN);
        DS18B20_DelayUs(64);
    }
    else
    {
        DS18B20_DelayUs(60);
        DS18B20_SetOutput();
        GPIO_SetBits(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN);
        DS18B20_DelayUs(10);
    }
}

uint8_t DS18B20_ReadBit(void)
{
    uint8_t bit = 0;
    
    DS18B20_SetOutput();
    GPIO_ResetBits(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN);
    DS18B20_DelayUs(6);
    
    DS18B20_SetInput();
    DS18B20_DelayUs(9);
    
    if(GPIO_ReadInputDataBit(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN))
        bit = 1;
    
    DS18B20_DelayUs(55);
    
    DS18B20_SetOutput();
    GPIO_SetBits(DS18B20_GPIO_PORT, DS18B20_GPIO_PIN);
    
    return bit;
}

void DS18B20_WriteByte(uint8_t byte)
{
    for(uint8_t i = 0; i < 8; i++)
    {
        DS18B20_WriteBit(byte & 0x01);
        byte >>= 1;
    }
}

uint8_t DS18B20_ReadByte(void)
{
    uint8_t byte = 0;
    for(uint8_t i = 0; i < 8; i++)
    {
        byte >>= 1;
        if(DS18B20_ReadBit())
            byte |= 0x80;
    }
    return byte;
}

int16_t DS18B20_ReadTemperature(void)
{
    uint8_t temp_low, temp_high;
    int16_t temperature;
    
    if(!DS18B20_Reset())
        return -999;
    
    DS18B20_WriteByte(DS18B20_CMD_SKIP_ROM);
    DS18B20_WriteByte(DS18B20_CMD_CONVERT_T);
    
    Delay_ms(750);
    
    if(!DS18B20_Reset())
        return -999;
    
    DS18B20_WriteByte(DS18B20_CMD_SKIP_ROM);
    DS18B20_WriteByte(DS18B20_CMD_READ_SCRATCHPAD);
    
    temp_low = DS18B20_ReadByte();
    temp_high = DS18B20_ReadByte();
    
    temperature = (int16_t)temp_high << 8 | temp_low;
    
    return temperature;
}
