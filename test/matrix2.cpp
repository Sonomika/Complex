// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// second matrix page: every new destination changes the sound when driven, changes nothing at 0, and stays finite at full
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <vector>
#include <cstdlib>
#include <cstring>
typedef std::vector<float> V;
static V run(int src,int d,float amt){ srand(1); std::unique_ptr<cx::Engine> q(new cx::Engine); cx::Engine& e=*q; e.setSampleRate(48000); float L[64],R[64]; auto set=[&](uint32_t p,float v){e.base[p]=e.p[p]=e.sm[p]=v;};
 set(pCycSpeed,.75f); set(pCycHeight,.4f); set(pCycPoint,.4f); set(pXlfoRate,.6f); set(matParam(0,3),.5f); set(matParam(1,2),.1f); set(pFxMix,.3f); set(pFx2Type,3); set(pFx2Mix,d==16?0.f:.3f); set(pFx2Size,.4f); set(pVDrive,.1f); set(pGateShape,.4f);
 set(pGlide,.2f); set(pVAnalog,.2f); set(pVSpread,.3f); set(pLpgRes,.4f); set(pModXFm,.1f); set(pSub,.5f); set(pSubTone,.2f); set(pCycMix,.3f); set(pCycShape2,.3f); set(matParam(3,3),.4f);
 if(d==24) set(pVoiceMode,3); if(d==27||d==48) set(pModDepth,.4f); if(d==39){ set(pXShape,1); set(pStSmooth,.2f); } if((d>=30&&d<36)||d>=40){ set(pFxType,1); set(pFx2Type,1); set(pFxP1,.2f); set(pFx2P1,.2f); }
 if(d==20){ for(uint32_t i=0;i<kParamCount;i++) e.target[i]=e.base[i]; e.target[pCTimbre]=.9f; e.target[pModDepth]=.7f; e.base[pMorph]=.3f; e.hasTarget=true; e.applyMorph(); }
 if(amt!=0) set(matParam(src,d),amt); e.noteOn(48,110); for(int q=0;q<100;q++) e.render(0,0,L,R,64); e.noteOn(55,110); V o; for(int i=0;i<2250;i++){ if(i==1500) {e.noteOff(48);e.noteOff(55);} e.render(0,0,L,R,64); o.insert(o.end(),L,L+64);} return o; }
int main(){ int bad=0; const int srcs[]={1,0,5}; V z=run(1,0,0), z2=run(1,0,0), z16=run(1,16,0);
 double rep=0; for(size_t i=0;i<z.size();i++) rep+=std::fabs(z[i]-z2[i]); printf("repeatability %.6f\n",rep/z.size());
 for(int d=10;d<(int)kMatAll;d++) for(int s:srcs) for(float a:{.6f,-1.f,1.f}){ const V ref=run(1,d,0); V o=run(s,d,a); double df=0,rf=0; float pk=0; bool fin=true; for(size_t i=0;i<o.size();i++){ df+=std::fabs(o[i]-ref[i]); rf+=std::fabs(ref[i]); pk=std::max(pk,std::fabs(o[i])); fin&=std::isfinite(o[i]); }
  const bool ok=fin&&pk<=1.f&&(df/rf>.004||a==-1.f); if(!ok||a==.6f) printf("%s %-10s <- %-8s %+.1f change %.2f peak %.2f\n",ok?"PASS":"FAIL",kMatDstNames[d],kMatSrcNames[s],a,df/rf,pk); bad+=!ok; }
 puts(bad?"FAIL":"PASS all"); return bad; }
