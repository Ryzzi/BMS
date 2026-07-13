#include "stm32f10x.h"
#include "bms.h"
#include "i2c.h"
#include "adc.h"
#include "gpio.h"
#include "timer.h"
#include "ds18b20.h"

uint32_t TON(uint8_t en, uint32_t preset, uint32_t* elapsed, uint32_t* count)
{
    if(en == 1)
    {
        *elapsed = Get_Tick() - *count;
        if(*elapsed < preset) return 0;
        else { *elapsed = preset; return 1; }
    }
    else { *elapsed = 0; *count = Get_Tick(); return 0; }
}

uint8_t THR_UP(int16_t value, int16_t thr, int16_t thr_hys, uint32_t preset, uint32_t* elapsed, uint32_t* count, uint8_t* high)
{
    uint8_t trans_high = TON((value >= thr), preset, elapsed, count);
    if(trans_high == 1) *high = 1;
    if((*high == 1) && (value < thr_hys)) *high = 0;
    return *high;
}

uint8_t THR_DOWN(int16_t value, int16_t thr, int16_t thr_hys, uint32_t preset, uint32_t* elapsed, uint32_t* count, uint8_t* low)
{
    uint8_t trans_low = TON((value <= thr), preset, elapsed, count);
    if(trans_low == 1) *low = 1;
    if((*low == 1) && (value > thr_hys)) *low = 0;
    return *low;
}

int16_t FILTER_INT(int16_t input, int16_t* index, int16_t val_mem[10])
{
    val_mem[*index] = input;
    int32_t sum = 0;
    for(int16_t i = 0; i < 10; i++) sum += val_mem[i];
    int16_t output = (int16_t)(sum / 10);
    if(*index >= 9) *index = 0;
    else (*index)++;
    return output;
}

void BMS_Init(bms_data_t* bms)
{
    bms->n = 16;
    bms->i = 1;
    bms->cell_max = 0;
    bms->cell_min = 5000;
    bms->pack_voltage = 0.0f;
    bms->just_err = 0;
    bms->just_high = 0;
    bms->just_low = 0;
    bms->just_pole = 0;
    bms->all_bal = 1;
    bms->just_bal = 0;
    bms->just_veryhigh = 0;
    bms->just_bal_t = 0;
    bms->soc_mAh = 0.0f;
    bms->pack_charged = 0;
    bms->pack_balanced = 0;
    bms->hmi_page = 0;
    bms->data_valid = 0;
    bms->data_sent = 0;
    bms->params.set_bat_cap = 60;
    bms->params.n = 16;
    bms->params.set_veryhigh = 3600;
    bms->params.set_veryhigh_hys = 3550;
    bms->params.set_high = 3450;
    bms->params.set_high_hys = 3420;
    bms->params.set_bal = 3400;
    bms->params.set_bal_hys = 3350;
    bms->params.set_low = 2900;
    bms->params.set_low_hys = 3100;
    bms->params.set_status_time = 3000;
    bms->params.set_timeout = 6000;
    bms->params.set_high_pole_t = 45;
    bms->params.set_high_pole_t_hys = 35;
    bms->params.set_high_bal_t = 80;
    bms->params.set_high_bal_t_hys = 50;
    bms->params.set_bal_diff_on = 40;
    bms->params.set_bal_diff_off = 20;
    bms->params.set_bal_percentage = 100;
    bms->params.set_volt_charge_offset = 0;
    bms->params.set_current_max = 200;
    bms->params.set_current_min = -200;
    bms->params.set_current_gain = 1000;
    bms->params.set_current_offset = 0;
    
    for(int16_t idx = 0; idx < MAX_CELLS; idx++)
    {
        bms->cell[idx].valHigh = 0;
        bms->cell[idx].valLow = 0;
        bms->cell[idx].temp1 = 0;
        bms->cell[idx].temp2 = 0;
        bms->cell[idx].tinyLife = 0;
        bms->cell[idx].bleed_cmd = 0;
        bms->cell[idx].arduLife = 0;
        bms->cell[idx].cmd = 0;
        bms->cell[idx].millivolt = 0;
        bms->cell[idx].volt = 0.0f;
        bms->cell[idx].veryhigh = 0;
        bms->cell[idx].high = 0;
        bms->cell[idx].bal = 0;
        bms->cell[idx].low = 0;
        bms->cell[idx].err = 0;
        bms->cell[idx].normal = 0;
        bms->cell[idx].check = 0;
        bms->cell[idx].pole_temp = 0;
        bms->cell[idx].bal_temp = 0;
        bms->cell[idx].high_pole_temp = 0;
        bms->cell[idx].high_bal_temp = 0;
        bms->cell[idx].bal_enable = 0;
    }
}

void BMS_Read_Cell_Data(bms_data_t* bms, uint8_t address)
{
    uint8_t data[5] = {0};
    uint8_t addr_idx = address - 1;
    if(addr_idx >= MAX_CELLS) return;
    
    I2C_Read((address << 1), data, 5);
    bms->cell[addr_idx].valHigh = data[0];
    bms->cell[addr_idx].valLow = data[1];
    bms->cell[addr_idx].temp1 = data[2];
    bms->cell[addr_idx].temp2 = data[3];
    bms->cell[addr_idx].tinyLife = data[4];
}

void BMS_Send_Cell_Command(bms_data_t* bms, uint8_t address)
{
    uint8_t data[3];
    uint8_t addr_idx = address - 1;
    if(addr_idx >= MAX_CELLS) return;
    
    data[0] = bms->cell[addr_idx].bleed_cmd;
    data[1] = bms->cell[addr_idx].arduLife;
    data[2] = bms->cell[addr_idx].cmd;
    I2C_Write((address << 1), data, 3);
}

void BMS_Update_Cell_Status(bms_data_t* bms, uint8_t cell_idx)
{
    if(cell_idx >= MAX_CELLS) return;
    
    static uint32_t elapsed_veryhigh[MAX_CELLS] = {0};
    static uint32_t count_veryhigh[MAX_CELLS] = {0};
    static uint8_t mem_veryhigh[MAX_CELLS] = {0};
    static uint32_t elapsed_high[MAX_CELLS] = {0};
    static uint32_t count_high[MAX_CELLS] = {0};
    static uint8_t mem_high[MAX_CELLS] = {0};
    static uint32_t elapsed_bal[MAX_CELLS] = {0};
    static uint32_t count_bal[MAX_CELLS] = {0};
    static uint8_t mem_bal[MAX_CELLS] = {0};
    static uint32_t elapsed_low[MAX_CELLS] = {0};
    static uint32_t count_low[MAX_CELLS] = {0};
    static uint8_t mem_low[MAX_CELLS] = {0};
    static uint32_t elapsed_pole_t[MAX_CELLS] = {0};
    static uint32_t count_pole_t[MAX_CELLS] = {0};
    static uint8_t mem_pole_t[MAX_CELLS] = {0};
    static uint32_t elapsed_bal_t[MAX_CELLS] = {0};
    static uint32_t count_bal_t[MAX_CELLS] = {0};
    static uint8_t mem_bal_t[MAX_CELLS] = {0};
    
    bms->cell[cell_idx].millivolt = (int16_t)bms->cell[cell_idx].valHigh << 8 | bms->cell[cell_idx].valLow;
    
    bms->cell[cell_idx].veryhigh = THR_UP(bms->cell[cell_idx].millivolt, bms->params.set_veryhigh, bms->params.set_veryhigh_hys, bms->params.set_status_time, &elapsed_veryhigh[cell_idx], &count_veryhigh[cell_idx], &mem_veryhigh[cell_idx]);
    bms->cell[cell_idx].high = THR_UP(bms->cell[cell_idx].millivolt, bms->params.set_high, bms->params.set_high_hys, bms->params.set_status_time, &elapsed_high[cell_idx], &count_high[cell_idx], &mem_high[cell_idx]);
    bms->cell[cell_idx].bal = THR_UP(bms->cell[cell_idx].millivolt, bms->bal_calculated, bms->params.set_bal_hys, bms->params.set_status_time, &elapsed_bal[cell_idx], &count_bal[cell_idx], &mem_bal[cell_idx]);
    bms->cell[cell_idx].low = THR_DOWN(bms->cell[cell_idx].millivolt, bms->params.set_low, bms->params.set_low_hys, bms->params.set_status_time, &elapsed_low[cell_idx], &count_low[cell_idx], &mem_low[cell_idx]);
    
    bms->cell[cell_idx].pole_temp = (int16_t)((uint16_t)bms->cell[cell_idx].temp2 * 165 / 255 - 40);
    bms->cell[cell_idx].high_pole_temp = THR_UP(bms->cell[cell_idx].pole_temp, bms->params.set_high_pole_t, bms->params.set_high_pole_t_hys, bms->params.set_status_time, &elapsed_pole_t[cell_idx], &count_pole_t[cell_idx], &mem_pole_t[cell_idx]);
    
    bms->cell[cell_idx].bal_temp = (int16_t)((uint16_t)bms->cell[cell_idx].temp1 * 165 / 255 - 40);
    bms->cell[cell_idx].high_bal_temp = THR_UP(bms->cell[cell_idx].bal_temp, bms->params.set_high_bal_t, bms->params.set_high_bal_t_hys, bms->params.set_status_time, &elapsed_bal_t[cell_idx], &count_bal_t[cell_idx], &mem_bal_t[cell_idx]);
    
    if(bms->cell_max < bms->cell[cell_idx].millivolt) bms->cell_max = bms->cell[cell_idx].millivolt;
    if(bms->cell_min > bms->cell[cell_idx].millivolt) bms->cell_min = bms->cell[cell_idx].millivolt;
    bms->cell[cell_idx].volt = (float)bms->cell[cell_idx].millivolt / 1000.0f;
    bms->pack_voltage += bms->cell[cell_idx].volt;
    bms->cell[cell_idx].arduLife++;
    
    bms->just_err |= bms->cell[cell_idx].err;
    bms->just_high |= bms->cell[cell_idx].high;
    bms->just_veryhigh |= bms->cell[cell_idx].veryhigh;
    bms->just_bal |= bms->cell[cell_idx].bal;
    bms->just_low |= bms->cell[cell_idx].low;
    bms->just_pole |= bms->cell[cell_idx].high_pole_temp;
    bms->just_bal_t |= bms->cell[cell_idx].high_bal_temp;
    bms->all_bal &= bms->cell[cell_idx].bal;
}

void BMS_Calculate_Pack_Status(bms_data_t* bms)
{
    bms->cell_max_volt = (float)bms->cell_max / 1000.0f;
    bms->cell_min_volt = (float)bms->cell_min / 1000.0f;
    
    bms->just_err = 0;
    bms->just_high = 0;
    bms->just_veryhigh = 0;
    bms->just_bal = 0;
    bms->just_low = 0;
    bms->just_pole = 0;
    bms->just_bal_t = 0;
    bms->all_bal = 1;
    
    bms->cell_max = 0;
    bms->cell_min = 5000;
    bms->pack_voltage = 0.0f;
    
    bms->i = 1;
}

void BMS_Update_Current_Sensor(bms_data_t* bms)
{
    static int16_t cur_filter_mem[10] = {0};
    static int16_t cur_filter_index = 0;
    
    int16_t current_channel = ADC_Read(ADC_Channel_5);
    int16_t current_filtered = FILTER_INT(current_channel, &cur_filter_index, cur_filter_mem);
    
    int32_t cur_min_mA = (int32_t)abs(bms->params.set_current_min) * 1000;
    int32_t cur_max_mA = (int32_t)bms->params.set_current_max * 1000;
    int32_t cur_sign = (int32_t)current_filtered - 512;
    
    if(cur_sign >= 0) bms->current_mA = (cur_max_mA / 512) * cur_sign;
    else bms->current_mA = (cur_min_mA / 512) * cur_sign;
    
    bms->current_mA = ((bms->current_mA + 250) - ((bms->current_mA + 250) % 500));
    bms->current_A = (float)bms->current_mA / 1000.0f;
    
    if((bms->current_mA < 3000) && (bms->current_mA > -5000)) { bms->standby = 1; bms->charge_fdbk = 0; bms->discharge_fdbk = 0; }
    else if(bms->current_mA >= 3000) { bms->standby = 0; bms->charge_fdbk = 1; bms->discharge_fdbk = 0; }
    else if(bms->current_mA <= -5000) { bms->standby = 0; bms->charge_fdbk = 0; bms->discharge_fdbk = 1; }
}

static int16_t bms_temp_env = 0;
static int16_t bms_temp_bat = 0;

void BMS_Update_Temperature(void)
{
    static uint32_t last_temp_update = 0;
    
    if(Get_Tick() - last_temp_update >= 1000)
    {
        last_temp_update = Get_Tick();
        
        int16_t raw_temp = DS18B20_ReadTemperature();
        
        if(raw_temp != -999)
        {
            bms_temp_env = raw_temp / 16;
            bms_temp_bat = raw_temp / 16;
        }
    }
}

int16_t BMS_Get_Env_Temperature(void)
{
    return bms_temp_env;
}

int16_t BMS_Get_Bat_Temperature(void)
{
    return bms_temp_bat;
}

void BMS_Update_SOC(bms_data_t* bms)
{
    static uint32_t h = 0;
    
    if(Get_Tick() - h >= 100)
    {
        h += 100;
        bms->soc_mAh_max = (float)bms->params.set_bat_cap * 1000.0f;
        if((bms->charge_fdbk || bms->discharge_fdbk))
        {
            bms->soc_mAh = bms->soc_mAh + (float)bms->current_mA / 36000.0f;
            if(bms->soc_mAh < 0) bms->soc_mAh = 0;
            if(bms->soc_mAh > bms->soc_mAh_max) bms->soc_mAh = bms->soc_mAh_max;
        }
        bms->soc_perc = (int16_t)(bms->soc_mAh * 100.0f / bms->soc_mAh_max);
    }
    
    if(bms->all_bal) { bms->soc_mAh = bms->soc_mAh_max; bms->soc_perc = 100; }
}

void BMS_Control_Relays(bms_data_t* bms)
{
    uint8_t any_err = 0;
    uint8_t any_high = 0;
    uint8_t any_veryhigh = 0;
    uint8_t any_low = 0;
    uint8_t any_pole_temp = 0;
    uint8_t any_bal_temp = 0;
    uint8_t all_bal = 1;
    
    for(int16_t idx = 0; idx < bms->n; idx++)
    {
        any_err |= bms->cell[idx].err;
        any_high |= bms->cell[idx].high;
        any_veryhigh |= bms->cell[idx].veryhigh;
        any_low |= bms->cell[idx].low;
        any_pole_temp |= bms->cell[idx].high_pole_temp;
        any_bal_temp |= bms->cell[idx].high_bal_temp;
        all_bal &= bms->cell[idx].bal;
    }
    
    int16_t temp_env = BMS_Get_Env_Temperature();
    int16_t temp_bat = BMS_Get_Bat_Temperature();
    
    uint8_t env_overtemp = (temp_env > 60);
    uint8_t bat_overtemp = (temp_bat > 50);
    
    uint8_t charge_protect = any_err || any_high || any_veryhigh || bms->pack_charged || any_pole_temp || env_overtemp || bat_overtemp;
    uint8_t discharge_protect = any_err || any_low || any_pole_temp || env_overtemp || bat_overtemp;
    
    if(charge_protect)
    {
        Charge_Relay_Control(0);
        bms->charge_on = 0;
    }
    else
    {
        Charge_Relay_Control(1);
        bms->charge_on = 1;
    }
    
    if(discharge_protect)
        Discharge_Relay_Control(0);
    else
        Discharge_Relay_Control(1);
    
    if(all_bal) bms->pack_charged = 1;
    if(bms->pack_charged && (bms->cell_min < bms->params.set_bal_hys)) bms->pack_charged = 0;
    
    if(bms->pack_charged && all_bal) bms->pack_balanced = 1;
    if(!bms->pack_charged) bms->pack_balanced = 0;
    
    if(bms->charge_on)
        bms->bal_calculated = bms->params.set_bal + bms->params.set_volt_charge_offset;
    else
        bms->bal_calculated = bms->params.set_bal;
    
    uint8_t alarm_condition = any_err || any_low || any_pole_temp || any_bal_temp || any_veryhigh || env_overtemp || bat_overtemp;
    Alarm_LED_Control(alarm_condition);
}

void BMS_Manage_Balancing(bms_data_t* bms)
{
    for(int16_t idx = 0; idx < bms->n; idx++)
    {
        if(((bms->cell[idx].millivolt - bms->cell_min) > bms->params.set_bal_diff_on) && !bms->just_err && !bms->cell[idx].high_bal_temp)
            bms->cell[idx].bal_enable = 1;
        if((bms->just_err) || bms->cell[idx].high_bal_temp || ((bms->cell[idx].bal_enable) && ((bms->cell[idx].millivolt - bms->cell_min) < bms->params.set_bal_diff_off)))
            bms->cell[idx].bal_enable = 0;
        
        if((bms->cell[idx].bal_enable && bms->cell[idx].bal && !bms->pack_balanced))
        {
            bms->cell[idx].bleed_cmd = (uint8_t)((uint16_t)bms->params.set_bal_percentage * 255 / 100);
            bms->cell[idx].cmd |= 0x01;
        }
        else
        {
            bms->cell[idx].bleed_cmd = 0;
            bms->cell[idx].cmd &= ~0x01;
        }
    }
}
