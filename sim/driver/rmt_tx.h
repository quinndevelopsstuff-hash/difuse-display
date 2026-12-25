#pragma once
#include <cstdint>
#include <vector>
#include <cstdio>
#define ESP_OK 0
typedef int gpio_num_t;typedef void*rmt_channel_handle_t;typedef void*rmt_encoder_handle_t;enum{RMT_CLK_SRC_DEFAULT};
struct rmt_tx_channel_config_t{gpio_num_t gpio_num;int clk_src;uint32_t resolution_hz;size_t mem_block_symbols;size_t trans_queue_depth;struct{uint32_t with_dma:1;}flags;};
struct rmt_symbol_word_t{uint16_t duration0:15,level0:1,duration1:15,level1:1;};
struct rmt_bytes_encoder_config_t{rmt_symbol_word_t bit0,bit1;struct{uint32_t msb_first:1;}flags;};struct rmt_transmit_config_t{int loop_count;};
inline std::vector<uint8_t>sent;inline int sends=0;
inline int rmt_new_tx_channel(const rmt_tx_channel_config_t*c,void**h){printf("RMT pin %d dma %d\n",c->gpio_num,(int)c->flags.with_dma);*h=(void*)1;return 0;}
inline int rmt_new_bytes_encoder(const rmt_bytes_encoder_config_t*,void**h){*h=(void*)1;return 0;}inline int rmt_enable(void*){return 0;}inline int rmt_tx_wait_all_done(void*,int){return 0;}
inline int rmt_transmit(void*,void*,const void*p,size_t n,const rmt_transmit_config_t*){sent.assign((const uint8_t*)p,(const uint8_t*)p+n);sends++;static int k=0;if(++k%15==0){FILE*f=fopen("/tmp/wire.tmp","wb");fwrite(p,1,n,f);fclose(f);rename("/tmp/wire.tmp","/tmp/wire");}return 0;}
