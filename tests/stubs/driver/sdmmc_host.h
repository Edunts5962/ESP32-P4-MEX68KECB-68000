#pragma once
#include <stdint.h>
#include <stddef.h>
using gpio_num_t=int;using esp_err_t=int;
#define ESP_OK 0
#define ESP_ERR_TIMEOUT 263
#define SDMMC_HOST_SLOT_0 0
#define SDMMC_HOST_SLOT_1 1
#define SDMMC_HOST_FLAG_4BIT 2
#define SDMMC_FREQ_DEFAULT 20000
struct sdmmc_host_t{int slot,flags,max_freq_khz;void*pwr_ctrl_handle;};struct sdmmc_slot_config_t{int width,clk,cmd,d0,d1,d2,d3;};
#define SDMMC_HOST_DEFAULT() sdmmc_host_t{}
#define SDMMC_SLOT_CONFIG_DEFAULT() sdmmc_slot_config_t{}
int sdmmc_host_init();int sdmmc_host_init_slot(int,const sdmmc_slot_config_t*);int sdmmc_host_deinit();const char*esp_err_to_name(int);

size_t sdmmc_host_get_slot_width(int);
