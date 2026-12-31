// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// the readings behind the slider lights: each source moves once per cycle over its full range
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
int main(){ int bad=0; auto run=[&](const char* n,int src,auto setup,int wantLo,int wantHi,float lo,float hi){ std::unique_ptr<cx::Engine> q(new cx::Engine); auto&e=*q; e.setSampleRate(48000); auto set=[&](uint32_t p,float v){e.base[p]=e.p[p]=e.sm[p]=v;}; set(pGateShape,.6f); set(pLevelOffset,.3f); setup(e,set); e.noteOn(48,100); float L[64],R[64],mn=9,mx=-9; int peaks=0; bool up=false; for(int i=0;i<3750;i++){ e.render(0,0,L,R,64); if(i<100) continue; float x=src<0?e.mGate:e.mSrc[src]; mn=std::min(mn,x); mx=std::max(mx,x); if(x>.75f&&!up){up=true;peaks++;} if(x<.25f)up=false; } bool ok=mn<=lo&&mx>=hi&&peaks>=wantLo&&peaks<=wantHi; printf("%s %-34s %.2f .. %.2f, %d pulses in 5 s\n",ok?"PASS":"FAIL",n,mn,mx,peaks); bad+=!ok; };
 run("xlfo, 1 s a cycle",1,[](auto&e,auto set){ set(pXlfoRate,.589f); },4,6,.05f,.95f);
 run("cycler, half height",0,[](auto&e,auto set){ set(pCycSpeed,.6f); set(pCycHeight,.5f); set(pCycShape,.5f); },0,60,.05f,.7f);
 run("gate opened by the cycler",-1,[](auto&e,auto set){ set(pCycSpeed,.6f); set(pCycHeight,1); set(pGateShape,1.f); },0,60,.05f,.7f);
 run("pressure",6,[](auto&e,auto set){ e.pressure(100); },0,1,1.f,.75f);
 run("velocity",5,[](auto&e,auto set){},0,1,1.f,.75f);
 puts(bad?"FAIL":"PASS all"); return bad; }
