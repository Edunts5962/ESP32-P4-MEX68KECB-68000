#pragma once
#include "driver/sdmmc_host.h"
using i2s_chan_handle_t=void*;
#define I2S_NUM_0 0
#define I2S_ROLE_MASTER 0
#define I2S_DATA_BIT_WIDTH_16BIT 16
#define I2S_SLOT_MODE_STEREO 2
struct i2s_chan_config_t{int dma_desc_num,dma_frame_num;bool auto_clear;};struct i2s_std_config_t{int clk_cfg,slot_cfg;struct{int mclk,bclk,ws,dout,din;}gpio_cfg;};
#define I2S_CHANNEL_DEFAULT_CONFIG(a,b) i2s_chan_config_t{}
#define I2S_STD_CLK_DEFAULT_CONFIG(a) (a)
#define I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(a,b) (a)
int i2s_new_channel(const i2s_chan_config_t*,i2s_chan_handle_t*,i2s_chan_handle_t*);int i2s_channel_init_std_mode(i2s_chan_handle_t,const i2s_std_config_t*);int i2s_channel_enable(i2s_chan_handle_t);int i2s_channel_disable(i2s_chan_handle_t);int i2s_del_channel(i2s_chan_handle_t);int i2s_channel_write(i2s_chan_handle_t,const void*,size_t,size_t*,uint32_t);int i2s_channel_read(i2s_chan_handle_t,void*,size_t,size_t*,uint32_t);
