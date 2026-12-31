// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// mono glide as a player expects it
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <string>
struct R{ std::unique_ptr<cx::Engine> q{new cx::Engine}; cx::Engine& e=*q; void set(uint32_t p,float v){e.base[p]=e.p[p]=e.sm[p]=v;}
 R(float g=.3f,int all=0,int mode=0){ e.setSampleRate(48000); e.base[pVAnalog] = e.p[pVAnalog] = e.sm[pVAnalog] = 0; /* no drift: only glide may move the pitch */ set(pVoiceMode,mode); set(pGlide,g); set(pGlideAll,all); set(pGateShape,.7f); set(pEnvWidth,.3f);} 
 void run(float s){ float L[16],Q[16]; for(int i=0;i<s*3000;i++) e.render(0,0,L,Q,16);} 
 double n(){ float L[16],Q[16]; e.render(0,0,L,Q,16); return 69+12*std::log2(e.leadHz/440.); } };
int main(){ int bad=0; auto ck=[&](bool ok,std::string s){ printf("%s  %s\n",ok?"PASS":"FAIL",s.c_str()); bad+=!ok; }; char b[200];
 R z(0); z.e.noteOn(48,100); z.run(.2f); const double off=z.n()-48; // the panel's pitch slider
 { R r; r.e.noteOn(48,100); double a=r.n()-off; ck(std::fabs(a-48)<.05,"first note starts on pitch"); }
 { R r; r.e.noteOn(48,100); r.run(.3f); r.e.noteOff(48); r.run(.05f); r.e.noteOn(60,100); ck(std::fabs(r.n()-off-60)<.05,"gap between notes: jumps"); }
 { R r; r.e.noteOn(48,100); r.run(.3f); r.e.noteOff(48); r.e.noteOn(60,100); ck(std::fabs(r.n()-off-60)<.05,"touching notes, off then on: jumps"); }
 { R r; r.e.noteOn(48,100); r.run(.3f); r.e.noteOn(60,100); r.e.noteOff(48); ck(std::fabs(r.n()-off-60)<.05,"touching notes, on then off at the same moment: jumps"); }
 { R r; r.e.noteOn(48,100); r.run(.3f); r.e.noteOn(60,100); double a=r.n()-off; r.run(.02f); r.e.noteOff(48); double c=r.n()-off, prev=c; bool mono=true; for(int i=0;i<9000;i++){ double x=r.n()-off; mono&=x>=prev-1e-3; prev=x; } snprintf(b,200,"overlap: one slide, always upwards (%.1f, %.1f ... %.2f)",a,c,prev); ck(a<50&&mono&&std::fabs(prev-60)<.05,b); }
 { R r; r.e.noteOn(48,100); r.run(.3f); r.e.noteOn(60,100); r.run(2); r.e.noteOff(48); r.run(.2f); double c=r.n()-off; r.e.noteOff(60); r.run(.05f); r.e.noteOn(55,100); ck(std::fabs(c-60)<.05&&std::fabs(r.n()-off-55)<.05,"after the slide the next separate note jumps"); }
 { R r; r.e.noteOn(48,100); r.run(.3f); r.e.noteOn(60,100); r.run(2); r.e.noteOff(60); double a=r.n()-off; r.run(2); ck(a>58&&std::fabs(r.n()-off-48)<.05,"short note on a held one: slides back to the held note"); }
 { R r; r.e.noteOn(48,100); r.run(.3f); r.e.noteOn(48,100); ck(std::fabs(r.n()-off-48)<.01,"same key twice: no slide"); }
 for(int m:{0,1}){ R r(.3f,0,m); r.set(pGateShape,.3f); r.e.noteOn(48,100); r.run(1.5f); float e0=r.e.voices[0].env.v; r.e.noteOn(60,100); float e1=0; for(int i=0;i<60;i++){ r.n(); e1=std::max(e1,r.e.voices[0].env.v); } snprintf(b,200,"%s: envelope %.2f > %.2f on the overlapping note (%s)",m?"legato":"mono",e0,e1,m?"carries on":"plays again"); ck(m?e1<=e0+.01f:e1>e0+.3f,b); }
 { R r(.3f,1); r.e.noteOn(48,100); r.run(2); r.e.noteOff(48); r.run(.3f); r.e.noteOn(60,100); double a=r.n()-off; ck(a<50,"glide every note on: separate notes slide too"); }
 for(float g:{.1f,.2f,.3f,.5f,.7f,1.f}){ double tt[2]; int k=0; for(int iv:{1,24}){ R r(g); r.e.noteOn(48,100); r.run(.3f); r.e.noteOn(48+iv,100); int i=0; while(std::fabs(r.n()-off-48-iv)>.05*iv&&i<60000) i++; tt[k++]=i/3000.; } printf("   knob %.1f: arrives after %.3f s (semitone) %.3f s (two octaves), screen says %.3f s\n",g,tt[0],tt[1],3*(.002+1.5*g*g)); if(tt[0]>6||tt[1]>6) ck(false,"never arrives"); }
 puts(bad?"FAIL":"PASS all"); return bad; }
