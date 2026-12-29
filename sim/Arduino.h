#pragma once
#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <queue>
#include <chrono>
#include <thread>
#define ESP_ARDUINO_VERSION_MAJOR 2
struct String{void reserve(size_t){}std::string s;String(const char*c=""):s(c){}String(const std::string&c):s(c){}
explicit String(int v):s(std::to_string(v)){}explicit String(unsigned v):s(std::to_string(v)){}explicit String(long v):s(std::to_string(v)){}
String(double v,unsigned d):String((float)v,d){}String(float v,unsigned d){char b[32];snprintf(b,32,"%.*f",d,v);s=b;}
size_t length()const{return s.size();}char operator[](size_t i)const{return s[i];}const char*c_str()const{return s.c_str();}
String&operator+=(const String&o){s+=o.s;return*this;}String&operator+=(const char*o){s+=o;return*this;}String&operator+=(char o){s+=o;return*this;}};
inline String operator+(const String&a,const String&b){return String(a.s+b.s);}inline String operator+(const char*a,const String&b){return String(a+b.s);}inline String operator+(const String&a,const char*b){return String(a.s+b);}
struct Ser{void begin(int){}void println(const String&s=""){puts(s.c_str());fflush(stdout);}void print(const String&s){printf("%s",s.c_str());}};inline Ser Serial;
inline int64_t esp_timer_get_time(){static auto t0=std::chrono::steady_clock::now();return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now()-t0).count();}
inline uint32_t millis(){return esp_timer_get_time()/1000;}
inline void delay(int ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));}
inline uint32_t touchRead(int){FILE*f=fopen("/tmp/touch","r");if(f){fclose(f);return 52000;}return 27000+rand()%400;}
inline void neopixelWrite(int,int,int,int){}inline void configTzTime(const char*z,const char*,const char*){setenv("TZ",z,1);}
#define constrain(x,a,b) ((x)<(a)?(a):(x)>(b)?(b):(x))
typedef std::mutex*SemaphoreHandle_t;inline SemaphoreHandle_t xSemaphoreCreateMutex(){return new std::mutex;}
#define portMAX_DELAY 0
#define pdTRUE 1
inline void xSemaphoreTake(SemaphoreHandle_t m,int){m->lock();}inline void xSemaphoreGive(SemaphoreHandle_t m){m->unlock();}
struct Q{std::mutex m;std::queue<std::string>q;size_t n;};typedef Q*QueueHandle_t;
inline Q*xQueueCreate(int,size_t n){auto q=new Q;q->n=n;return q;}
inline int xQueueSend(Q*q,const void*p,int){std::lock_guard<std::mutex>l(q->m);q->q.push(std::string((const char*)p,q->n));if(getenv("TAPLOG")&&*(const char*)p=='X'){if(FILE*f=fopen("/tmp/taplog","a")){timespec w;clock_gettime(CLOCK_REALTIME,&w);fprintf(f,"%.1f\n",w.tv_sec*1e3+w.tv_nsec/1e6);fclose(f);}}return 1;}
inline int xQueueReceive(Q*q,void*p,int){std::lock_guard<std::mutex>l(q->m);if(q->q.empty())return 0;memcpy(p,q->q.front().data(),q->n);q->q.pop();return 1;}

// SIM_TIME=seconds since 1970 starts the simulator's clock somewhere else
#include <sys/time.h>
inline int simNow(timeval*v,void*){gettimeofday(v,nullptr);static long off=getenv("SIM_TIME")?atol(getenv("SIM_TIME"))-v->tv_sec:0;v->tv_sec+=off;return 0;}
#define gettimeofday simNow

// Words the real board already uses, so a clash shows up here first
#define ANALOG            0xC0
#define CHANGE    0x03
#define DEFAULT  1
#define DEG_TO_RAD 0.017453292519943295769236907684886
#define DISABLED  0x00
#define DISPLAY 0x1
#define EULER      2.718281828459045235360287471352
#define EXTERNAL 0
#define FALLING   0x02
#define HALF_PI    1.5707963267948966192313216916398
#define HIGH 0x1
#define INPUT 0x01
#define INPUT_PULLDOWN    0x09
#define INPUT_PULLUP      0x05
#define LOW  0x0
#define LSBFIRST 0
#define MSBFIRST 1
#define NOT_AN_INTERRUPT -1
#define NOT_A_PIN        -1
#define NOT_A_PORT       -1
#define NOT_ON_TIMER     0
#define ONHIGH    0x05
#define ONHIGH_WE 0x0D
#define ONLOW     0x04
#define ONLOW_WE  0x0C
#define OUTPUT            0x03
#define PI         3.1415926535897932384626433832795
#define PULLDOWN          0x08
#define PULLUP            0x04
#define RAD_TO_DEG 57.295779513082320876798154814105
#define RISING    0x01
#define SERIAL  0x0
#define TWO_PI     6.283185307179586476925286766559

inline int xTaskCreatePinnedToCore(void(*f)(void*),const char*,int,void*p,int,void*,int){std::thread(f,p).detach();return 1;}
