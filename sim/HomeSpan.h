#pragma once
#include "Arduino.h"
#include <vector>
typedef bool boolean;
inline uint32_t millis(){return esp_timer_get_time()/1000;}
enum class Category{Lighting};
struct SpanCharacteristic{const char*n;double v,nv;bool up=false;SpanCharacteristic(const char*n,double v);
template<class T=int>T getVal(){return(T)v;}template<class T=int>T getNewVal(){return(T)nv;}bool updated(){return up;}
template<class T>void setVal(T x,bool=true){v=nv=x;printf("HOME<- %s=%g\n",n,v);fflush(stdout);}template<class A,class B,class C>SpanCharacteristic*setRange(A,B,C){return this;}};
struct SpanService{std::vector<SpanCharacteristic*>c;SpanService();virtual ~SpanService(){}virtual boolean update(){return true;}virtual void loop(){}};
inline std::vector<SpanService*>svcs;inline SpanService::SpanService(){svcs.push_back(this);}inline SpanCharacteristic::SpanCharacteristic(const char*n,double v):n(n),v(v),nv(v){svcs.back()->c.push_back(this);}
struct SpanAccessory{};namespace Service{struct AccessoryInformation:SpanService{};struct LightBulb:SpanService{};}
namespace Characteristic{struct Identify:SpanCharacteristic{Identify():SpanCharacteristic("Identify",0){}};
#define CH(X) struct X:SpanCharacteristic{X(double v=0):SpanCharacteristic(#X,v){}};
CH(On)CH(Brightness)CH(Hue)CH(Saturation)}
enum HS_STATUS{HS_OTA_STARTED};
struct Span{Span&setStatusCallback(void(*)(HS_STATUS)){return*this;}Span&setSketchVersion(const char*){return*this;}int enableOTA(const char*h){puts(h);return 0;}void markSketchOK(){puts("MARKED OK");}Span&setPortNum(int){return*this;}Span&setHostNameSuffix(const char*){return*this;}Span&setWifiCredentials(const char*,const char*){return*this;}void begin(Category,const char*,const char*,const char*){}
void autoPoll(){std::thread([]{for(;;){delay(5);for(auto s:svcs)s->loop();FILE*f=fopen("/tmp/home","r");if(!f)continue;char n[20];double v;auto l=svcs.back();while(fscanf(f,"%19s %lf",n,&v)==2)for(auto c:l->c)if(!strcmp(c->n,n)){c->nv=v;c->up=true;}fclose(f);remove("/tmp/home");l->update();for(auto c:l->c){c->v=c->nv;c->up=false;}}}).detach();}};inline Span homeSpan;
