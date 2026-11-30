#pragma once
#include <cstddef>
#include <cstdint>
using esp_err_t=int; constexpr int ESP_OK=0;
struct dac_continuous_s{};using dac_continuous_handle_t=dac_continuous_s*;
enum {DAC_CHANNEL_MASK_CH1=2,DAC_DIGI_CLK_SRC_DEFAULT=0,DAC_CHANNEL_MODE_SIMUL=0};
struct dac_continuous_config_t { int chan_mask; std::uint32_t desc_num; std::size_t buf_size; std::uint32_t freq_hz; std::int8_t offset; int clk_src,chan_mode; };
struct dac_event_data_t {void* buf;std::size_t buf_size,write_bytes;};
using dac_isr_callback_t=bool(*)(dac_continuous_handle_t,const dac_event_data_t*,void*);
struct dac_event_callbacks_t {dac_isr_callback_t on_convert_done,on_stop;};
esp_err_t dac_continuous_new_channels(const dac_continuous_config_t*,dac_continuous_handle_t*);
esp_err_t dac_continuous_register_event_callback(dac_continuous_handle_t,const dac_event_callbacks_t*,void*);
esp_err_t dac_continuous_enable(dac_continuous_handle_t);
esp_err_t dac_continuous_start_async_writing(dac_continuous_handle_t);
esp_err_t dac_continuous_disable(dac_continuous_handle_t);
esp_err_t dac_continuous_write_asynchronously(dac_continuous_handle_t,std::uint8_t*,std::size_t,const std::uint8_t*,std::size_t,std::size_t*);
