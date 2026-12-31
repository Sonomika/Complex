// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
// every voice drive type: distinct, finite, ends with the note, mix lines up with the clean voice, tone tilts, no DC, headroom
#include "../plugin/Dsp.h"
#include <cstdio>
#include <memory>
#include <vector>
#include <complex>
typedef std::vector<float> V; int bad=0; void ck(bool ok,const char*f,double a,double b){ printf(ok?"PASS ":"FAIL "); printf(f,a,b); puts(""); bad+=!ok; }
V run(int type,float amt,float tone,float mix,int note,float timbre=.3f,float tail=0){ std::unique_ptr<cx::Engine> q(new cx::Engine); auto&e=*q; e.setSampleRate(48000); auto set=[&](uint32_t p,float v){e.base[p]=e.p[p]=e.sm[p]=v;}; set(pVAnalog,0); set(pVSpread,0); set(pGateShape,.62f); set(pVDrive,amt); set(pVDriveType,type); set(pVDriveTone,tone); set(pVDriveMix,mix); set(pCTimbre,timbre); set(pLpgMode,2); e.noteOn(note,100); V o; float L[64],R[64]; for(int i=0;i<750;i++){e.render(0,0,L,R,64);o.insert(o.end(),L,L+64);} if(tail>0){ e.noteOff(note); o.clear(); for(int i=0;i<tail*750;i++){e.render(0,0,L,R,64);o.insert(o.end(),L,L+64);} } return o; }
double band(const V&x,double f0,double f1){ double s=0; int n=8192,o=24000; for(double f=f0;f<f1;f*=1.06){ std::complex<double> c=0; for(int i=0;i<n;i++) c+=(double)x[o+i]*std::polar(.5-.5*cos(2*M_PI*i/n),-2*M_PI*f*i/48000); s+=std::norm(c);} return 10*log10(s+1e-12);}
int main(){ std::vector<V> all; for(int t=0;t<kVDriveCount;t++){ V o=run(t,.6f,.5f,1,48); double dc=0,pk=0; bool fin=true; for(size_t i=24000;i<o.size();i++){dc+=o[i];pk=std::max(pk,(double)fabs(o[i]));fin&=std::isfinite(o[i]);} dc/=o.size()-24000; printf("%s\n",kVDriveNames[t]); ck(fin&&pk<.95&&fabs(dc)<.01,"  peak %.2f, dc %.4f",pk,dc);
  V end=run(t,.8f,.5f,1,48,.3f,3); double m=0; for(size_t i=end.size()-9600;i<end.size();i++) m=std::max(m,(double)fabs(end[i])); ck(m<1e-3,"  after the note: %.5f",m,0);
  double lo=band(run(t,.6f,0,1,48),2500,9000),mid=band(o,2500,9000),hi=band(run(t,.6f,1,1,48),2500,9000); ck(lo<mid-4&&hi>mid+3,"  tone: treble %.1f dB dark, %+.1f dB bright",lo-mid,hi-mid);
  V c=run(t,0,.5f,1,48),z=run(t,.6f,.5f,0,48); double e2=0,s2=0; int best=0; double be=1e9; for(int d=0;d<12;d++){ double q=0,w=0; for(int i=24000;i<40000;i++){q+=pow(z[i+d]-c[i],2);w+=c[i]*c[i];} if(q/w<be){be=q/w;best=d;} } ck(be<.02,"  mix 0 = the clean voice (error %.4f, %g samples late)",be,best);
  all.push_back(o);} for(int a=0;a<kVDriveCount;a++) for(int b=a+1;b<kVDriveCount;b++){ double d=0,w=0; for(size_t i=24000;i<48000;i++){d+=pow(all[a][i]-all[b][i],2);w+=pow(all[a][i],2)+pow(all[b][i],2);} if(d/w<.01){ printf("FAIL %s and %s sound the same %.4f\n",kVDriveNames[a],kVDriveNames[b],d/w); bad++; } }
 puts(bad?"FAIL":"PASS all"); return bad; }
