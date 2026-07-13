#ifndef BMS_H
#define BMS_H

#include "stm32f10x.h"

#define MAX_CELLS 16

typedef struct {
    uint8_t valHigh;
    uint8_t valLow;
    uint8_t temp1;
    uint8_t temp2;
    uint8_t tinyLife;
    uint8_t bleed_cmd;
    uint8_t arduLife;
    uint8_t cmd;
    int16_t millivolt;
    float volt;
    uint8_t veryhigh;
    uint8_t high;
    uint8_t bal;
    uint8_t low;
    uint8_t err;
    uint8_t normal;
    uint8_t check;
    int16_t pole_temp;
    int16_t bal_temp;
    uint8_t high_pole_temp;
    uint8_t high_bal_temp;
    uint8_t bal_enable;
} cell_str;

typedef struct {
    int16_t set_veryhigh;
    int16_t set_veryhigh_hys;
    int16_t set_high;
    int16_t set_high_hys;
    int16_t set_bal;
    int16_t set_bal_hys;
    int16_t set_low;
    int16_t set_low_hys;
    uint16_t set_status_time;
    uint16_t set_timeout;
    int16_t set_high_pole_t;
    int16_t set_high_pole_t_hys;
    int16_t set_high_bal_t;
    int16_t set_high_bal_t_hys;
    int16_t set_bal_diff_on;
    int16_t set_bal_diff_off;
    int16_t set_bal_percentage;
    int16_t set_volt_charge_offset;
    int16_t set_current_gain;
    int16_t set_current_offset;
    int16_t set_current_max;
    int16_t set_current_min;
    uint16_t set_bat_cap;
    int16_t n;
} bms_params_t;

typedef struct {
    cell_str cell[MAX_CELLS];
    int16_t n;
    int16_t i;
    int16_t cell_max;
    int16_t cell_min;
    float pack_voltage;
    uint8_t just_err;
    uint8_t just_high;
    uint8_t just_veryhigh;
    uint8_t just_bal;
    uint8_t just_low;
    uint8_t just_pole;
    uint8_t just_bal_t;
    uint8_t all_bal;
    int16_t current_mA;
    float current_A;
    uint8_t standby;
    uint8_t charge_fdbk;
    uint8_t discharge_fdbk;
    float soc_mAh;
    float soc_mAh_max;
    int16_t soc_perc;
    uint8_t charge_on;
    uint8_t limiter_on;
    uint8_t pack_charged;
    uint8_t pack_balanced;
    bms_params_t params;
    int16_t bal_calculated;
    uint8_t hmi_page;
    uint8_t data_valid;
    uint8_t data_sent;
} bms_data_t;

void BMS_Init(bms_data_t* bms);
void BMS_Read_Cell_Data(bms_data_t* bms, uint8_t address);
void BMS_Send_Cell_Command(bms_data_t* bms, uint8_t address);
void BMS_Update_Cell_Status(bms_data_t* bms, uint8_t cell_idx);
void BMS_Calculate_Pack_Status(bms_data_t* bms);
void BMS_Update_Current_Sensor(bms_data_t* bms);
void BMS_Update_SOC(bms_data_t* bms);
void BMS_Control_Relays(bms_data_t* bms);
void BMS_Manage_Balancing(bms_data_t* bms);

#endif
