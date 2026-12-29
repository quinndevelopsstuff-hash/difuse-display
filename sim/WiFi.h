#pragma once
#include "Arduino.h"
#define WL_CONNECTED 3
#define WIFI_STA 1
#define WIFI_ALL_CHANNEL_SCAN 1
#define WIFI_CONNECT_AP_BY_SIGNAL 0
#define WIFI_SCAN_RUNNING -1
enum WiFiEvent_t{ARDUINO_EVENT_WIFI_STA_GOT_IP,ARDUINO_EVENT_WIFI_STA_DISCONNECTED};struct WiFiEventInfo_t{struct{int reason;}wifi_sta_disconnected;};
struct W{int64_t scan=0;struct IP{String toString(){return"127.0.0.1";}};int status(){return esp_timer_get_time()>1000000?3:0;}
void onEvent(void(*f)(WiFiEvent_t,WiFiEventInfo_t)){WiFiEventInfo_t i;i.wifi_sta_disconnected.reason=201;f(ARDUINO_EVENT_WIFI_STA_DISCONNECTED,i);f(ARDUINO_EVENT_WIFI_STA_GOT_IP,i);}
IP localIP(){return{};}uint32_t gatewayIP(){return 0x0100007f;}void mode(int){}void setHostname(const char*){}void setAutoReconnect(bool){}void setSleep(bool){}void setScanMethod(int){}void setSortMethod(int){}void begin(const char*,const char*){}void disconnect(){}
int scanNetworks(bool){scan=esp_timer_get_time();return-1;}int scanComplete(){return esp_timer_get_time()-scan>2000000?11:-1;}void scanDelete(){}
int r[11]={-71,-44,-88,-60,-52,-79,-83,-66,-90,-57,-75};uint8_t id[6];uint8_t*BSSID(int i){memset(id,i*4+1,6);return id;}
int RSSI(int i){return r[i];}signed char RSSI(){return-44;}int channel(int i){return i<3?6:11;}int channel(){return 6;}String SSID(int i){return i==5?"":i==3?"Say \"hi\" \\ <b>":String("Sample net ")+String(i);}};inline W WiFi;
