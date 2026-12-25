#pragma once
#include <cstdint>
#include <thread>
#include <atomic>
typedef int wifi_promiscuous_pkt_type_t;
#define WIFI_PKT_DATA 2
#define WIFI_PROMIS_FILTER_MASK_DATA 2
struct wifi_promiscuous_filter_t{uint32_t filter_mask;};struct wifi_promiscuous_pkt_t{int rx;uint8_t payload[];};
typedef void(*cb_t)(void*,wifi_promiscuous_pkt_type_t);inline cb_t gcb;inline std::atomic<bool>prom{false};
inline void esp_wifi_set_promiscuous_filter(wifi_promiscuous_filter_t*){}inline void esp_wifi_set_promiscuous_rx_cb(cb_t c){gcb=c;}
inline void esp_wifi_set_promiscuous(bool on){prom=on;static bool st=false;if(!st){st=true;std::thread([]{alignas(8) uint8_t b[64]={};for(;;){std::this_thread::sleep_for(std::chrono::milliseconds(rand()%60));if(!prom)continue;int k=rand()%3;for(int j=0;j<1+rand()%12;j++){b[4]=8;b[5]=2;for(int i=0;i<6;i++)b[4+10+i]=k*4+1;gcb(b,2);}}}).detach();}}
