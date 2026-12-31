// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// xlfo steps: order, timing, semitones, per note, trigger and rests, song lock, no stuck notes
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <vector>
#include <string>
struct R{ std::unique_ptr<cx::Engine> q{new cx::Engine}; cx::Engine& e=*q; std::vector<float> L; R(){ e.setSampleRate(48000); set(pXShape,1); set(matParam(1,2),.5f); set(pXlfoRate,.5f); set(pGateShape,.4f); set(pCPitch,.5f); set(pEnvWidth,.25f); }
 void set(uint32_t p,float v){e.base[p]=e.p[p]=e.sm[p]=v;}
 void run(float s){ float l[64],r[64]; for(int i=0;i<(int)(s*750);i++){ e.render(0,0,l,r,64); L.insert(L.end(),l,l+64);} }
 double semi(int n){ return 12*std::log2(e.leadHz/440.)+69-n; } };
int main(){ int bad=0; auto ck=[&](bool ok,const std::string& n){ printf("%s  %s\n",ok?"PASS":"FAIL",n.c_str()); bad+=!ok; }; const int want[8]={0,7,3,12,-5,10,3,-12}; const float st=.025f*std::sqrt(50.f);
 for(int m:{0,1,2,3}){ R r; r.set(pVoiceMode,m); r.set(pVUnison,1+3*(m==3)); r.set(pVDetune,0); r.e.noteOn(48,100); std::string s; bool ok=true; r.run(st*.5f); for(int i=0;i<10;i++){ const double x=r.semi(48); ok&=std::fabs(x-want[i%8])<.12; char b[16]; snprintf(b,16,"%.1f ",x); s+=b; r.run(st);} ck(ok,"one held note plays the pattern, voice mode "+std::to_string(m)+": "+s); }
 { R r; r.set(pStLen,3); r.e.noteOn(48,100); r.run(st*.5f); bool ok=true; for(int i=0;i<7;i++){ ok&=std::fabs(r.semi(48)-want[i%3])<.1; r.run(st);} ck(ok,"length 3"); }
 { R r; r.set(pStAdv,1); bool ok=true; std::string s; for(int i=0;i<9;i++){ r.e.noteOn(48,100); r.run(.1f); const double x=r.semi(48); ok&=std::fabs(x-want[i%8])<.1; char b[16]; snprintf(b,16,"%.1f ",x); s+=b; r.e.noteOff(48); r.run(.1f);} ck(ok,"per note: "+s); }
 { R r; r.set(pVoiceMode,2); r.set(pStAdv,1); r.e.noteOn(48,100); r.e.noteOn(52,100); r.e.noteOn(55,100); r.run(.1f); ck(r.e.stepIdx==0,"a chord is one step"); r.e.noteOff(48); r.e.noteOn(60,100); r.run(.1f); ck(r.e.stepIdx==1,"the next note moves on"); }
 { R r; r.set(pXlfoSync,1); r.set(pXlfoRate,13/15.f); bool ok=true; for(int i=0;i<40;i++){ const double b=17.0+i*.25+.1; r.e.setTransport(true,120,b); r.e.noteOn(48,100); r.run(.004f); ok&=r.e.stepIdx==(int)std::floor(b*4)%8; r.e.noteOff(48);} ck(ok,"1/16 steps locked to the song position"); }
 { // hits: loudness follows the level bars, and a rest is quiet
  R r; const float lv[8]={1,.3f,0,1,1,1,0,.3f}; for(int i=0;i<8;i++) r.set(pStLev1+i,lv[i]); r.set(pXlfoRate,.2f); const float s2=.025f*std::pow(50.f,.8f); r.set(matParam(1,2),.001f); r.set(pStTrig,1); r.set(pVactrol,0); r.set(pFxMix,0); r.e.noteOn(48,120); r.run(s2*8); std::string s; float pk[8]; for(int i=0;i<8;i++){ float m=0; const int a=(int)((i+(lv[i]<.01f?.6f:0))*s2*48000),b=(int)((i+.95f)*s2*48000); for(int k=a;k<b&&k<(int)r.L.size();k++) m=std::max(m,std::fabs(r.L[k])); pk[i]=m; char t[16]; snprintf(t,16,"%.3f ",m); s+=t; }
  ck(pk[1]<pk[0]*.7f&&pk[2]<.02f&&pk[6]<.02f&&pk[3]>pk[1]&&pk[7]<pk[5]*.7f,"hits and rests: "+s); }
 for(int m:{0,1,2,3}) for(int adv=0;adv<2;adv++){ R r; r.set(pVoiceMode,m); r.set(pStAdv,adv); r.set(pFxMix,0); r.set(pGateShape,.72f); for(int k:{48,52,55}) r.e.noteOn(k,100); r.run(1.3f); for(int k:{48,52,55}) r.e.noteOff(k); r.run(5); float x=0; for(size_t i=r.L.size()-9600;i<r.L.size();i++) x=std::max(x,std::fabs(r.L[i])); if(x>1e-3f) ck(false,"stuck note in mode "+std::to_string(m)); } ck(true,"notes end when the keys do (any FAIL is listed above)");
 { R r; r.set(pStSmooth,1); r.e.noteOn(48,100); r.run(st*1.5f); const double x=r.semi(48); ck(x>2&&x<5.5,"smooth: halfway between steps 1 and 2 = "+std::to_string(x)); }
 { R r; r.set(pStTrig,0); r.set(pGateShape,.72f); r.set(pStLev1+1,0); r.e.noteOn(48,100); r.run(st*1.5f); float x=0; for(size_t i=r.L.size()-1000;i<r.L.size();i++) x=std::max(x,std::fabs(r.L[i])); ck(x>.05f,"trigger off: the levels do nothing"); }
 { R a,b; a.set(pXShape,0); b.set(pXShape,0); b.set(pStTrig,0); b.set(pStep1,1); b.set(pStLen,2); a.e.noteOn(48,100); b.e.noteOn(48,100); a.run(1); b.run(1); bool ok=true; for(size_t i=0;i<a.L.size();i++) ok&=a.L[i]==b.L[i]; ck(ok,"triangle: the step settings change nothing"); }
 puts(bad?"FAIL":"PASS all"); return bad; }
