// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// voice drive: heard loudness (K-weighted, as LUFS) must not rise as the amount goes up
#include "../plugin/Dsp.h"
#include <cstdio>
#include <vector>
#include <algorithm>
static const int SR=48000;
struct Bq{double b0,b1,b2,a1,a2,x1=0,x2=0,y1=0,y2=0; double run(double x){double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;x2=x1;x1=x;y2=y1;y1=y;return y;}};
static double lufs(const std::vector<float>&L,const std::vector<float>&R){ double s=0; for(auto*v:{&L,&R}){ Bq a{1.53512485958697,-2.69169618940638,1.19839281085285,-1.69065929318241,0.73248077421585},b{1,-2,1,-1.99004745483398,0.99007225036621}; for(float x:*v){double y=b.run(a.run(x)); s+=y*y;} } return -0.691+10*std::log10(s/L.size()+1e-12);}
struct Src{const char*n; float gate,timbre,level; std::vector<int> notes; int vel;};
int main(int c,char**v){(void)v; std::vector<Src> S={{"sine bass",.74f,0,.0f,{36},100},{"bright bass",.74f,.6f,0,{36},100},{"chord",.74f,.3f,0,{48,55,60,64},100},{"soft chord",.74f,.3f,0,{48,55,60,64},45},{"pluck",.95f,.5f,0,{48},100},{"high lead",.74f,.5f,0,{72},100}};
 float A[]={0,.05f,.1f,.15f,.2f,.3f,.4f,.5f,.7f,.85f,1}; int bad=0;
 const float vol=c>1?.25f:0; for(int t=0;t<kVDriveCount;t++){ printf("%s\namount     ",kVDriveNames[t]); for(float a:A)printf("%6.2f",a); printf("\n"); std::vector<double> mean(11);
  for(auto&s:S){ printf("%-11s",s.n); double base=0; for(int k=0;k<11;k++){ cx::Engine e; e.setSampleRate(SR); auto set=[&](uint32_t p,float v){e.p[p]=e.sm[p]=v;}; set(pVoiceMode,2); if(vol>0) set(pVolume,vol); set(pVSpread,0); set(pVAnalog,0); set(pBlend,1); set(pGateShape,s.gate); set(pCTimbre,s.timbre); set(pFxMix,0); set(pFx2Mix,0); set(pVelSens,1); set(pVolume,.4f); set(pVDrive,A[k]); set(pVDriveType,t);
    std::vector<float>L(SR*2),R(SR*2); for(int n:s.notes)e.noteOn(n,s.vel); for(size_t i=0;i<L.size();i+=64)e.render(nullptr,nullptr,&L[i],&R[i],64); double l=lufs(L,R); if(!k)base=l; mean[k]+=(l-base)/S.size(); printf("%6.1f",l-base);} printf("\n"); }
  printf("mean       "); for(double m:mean){printf("%6.1f",m); if(m>0.5)bad++;} printf("\n"); }
 printf(bad?"FAIL: louder when turned up\n":"PASS\n"); return bad; }
