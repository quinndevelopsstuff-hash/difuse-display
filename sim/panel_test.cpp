#include "Arduino.h"
#include "../src/panel.h"
#include <cassert>
int main(){ Panel p;p.begin(2);uint8_t t[768];drawTest(t);int bad=0,maxt=0,fixes=0;
 // every way a panel can be wired or mounted
 for(int phys=0;phys<32;phys++){Layout real=Layout::unpack(phys);
  auto seen=[&](int x,int y,uint8_t*o){uint8_t*w=&sent[real.led(x,y)*3];o[0]=w[real.redFirst?0:1];o[1]=w[real.redFirst?1:0];o[2]=w[2];};
  auto white=[&](int x,int y){uint8_t o[3];seen(x,y,o);return o[0]==18&&o[1]==18&&o[2]==18;};
  auto whites=[&](auto map){for(int y=0;y<16;y++)for(int x=0;x<16;x++){bool e=t[(y*16+x)*3]==18;int u=x,v=y;map(u,v);if(white(u,v)!=e)return false;}return true;};
  auto rot=[](int k){return[k](int&x,int&y){for(int i=0;i<k;i++){int o=x;x=15-y;y=o;}};};
  p.layout=Layout();p.show(t);
  // what a person can see: is the picture whole in some turn, mirror or color swap?
  auto match=[&](int k,bool m,bool c){for(int y=0;y<16;y++)for(int x=0;x<16;x++){int u=m?15-x:x,v=y;rot(k)(u,v);uint8_t o[3];seen(u,v,o);uint8_t*e=t+(y*16+x)*3;if(o[c?1:0]!=e[0]||o[c?0:1]!=e[1]||o[2]!=e[2])return false;}return true;};
  auto whole=[&]{for(int k=0;k<4;k++)for(int q=0;q<4;q++)if(match(k,q&1,q&2))return true;return false;};
  if(!whole()){p.layout.zigzag=!p.layout.zigzag;p.show(t);fixes++;} if(!whole())bad+=100;
  int turns=0;while(!whites(rot(0))&&turns<5){p.layout.turns=(p.layout.turns+1)%4;p.show(t);turns++;} maxt=std::max(maxt,turns);
  uint8_t o[3];seen(0,15,o);if(o[2]!=36){p.layout.mirror=!p.layout.mirror;p.show(t);}
  seen(0,0,o);if(o[0]!=36){p.layout.redFirst=!p.layout.redFirst;p.show(t);}
  for(int i=0;i<256;i++){seen(i%16,i/16,o);if(memcmp(o,t+i*3,3)){bad++;break;}}}
 printf("32 wirings, %d unsolved, at most %d turns, %d needed the row fix\n",bad,maxt,fixes);
 uint8_t w[768];memset(w,255,768);p.show(w);long s=0;for(auto b:sent)s+=b;printf("all white asked: %.2f A sent, each byte %d; test pattern ",p.amps,sent[0]);p.show(t);printf("%.2f A\n",p.amps);assert(s/255.0*.016<=.7001);
 p.show(nullptr);s=0;for(auto b:sent)s+=b;printf("off: %ld\n",s);}
