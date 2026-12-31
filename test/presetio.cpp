// SPDX-License-Identifier: MPL-2.0
// Copyright (C) 2026 Sonomika
#include "../plugin/presets/Files.h"
#include <cassert>
int main(){
  std::vector<UserPreset> a; UserPreset u; u.name="Alpha"; u.vals.resize(kParamCount); for(uint32_t i=0;i<kParamCount;i++) u.vals[i]=P(i).def;
  u.vals[pCPitch]=0.25f; u.vals[pFxType]=18; u.vals[matParam(3,2)]=-0.4f; a.push_back(u); u.name="Beta"; u.vals[pVoiceMode]=2; a.push_back(u);
  assert(writePresetFile("/tmp/x.txt",a));
  // windows line endings + junk lines + out-of-range value must load cleanly
  FILE* f=fopen("/tmp/y.txt","wb"); fprintf(f,"#c0mpl3x-presets v4\r\nGamma|c_pitch=0.75,fx_type=99,unknown=3\r\n\r\nno bar here\r\n|empty name\r\n"); fclose(f);
  std::vector<UserPreset> b,c; assert(readPresetFile("/tmp/x.txt",b)); assert(readPresetFile("/tmp/y.txt",c));
  bool ok = b.size()==2 && b[0].name=="Alpha" && b[0].vals[pCPitch]==0.25f && b[0].vals[pFxType]==18 && std::fabs(b[0].vals[matParam(3,2)]+0.4f)<1e-6 && b[1].vals[pVoiceMode]==2
         && c.size()==1 && c[0].name=="Gamma" && c[0].vals[pCPitch]==0.75f && c[0].vals[pFxType]==P(pFxType).max && c[0].vals[pFx2Type]==P(pFx2Type).def && c[0].vals[pVolume]==P(pVolume).def;
  std::vector<UserPreset> d; bool missing = !readPresetFile("/tmp/does-not-exist.txt", d);
  printf("%s: export/import round trip, CRLF + junk lines, clamping, missing file\n", ok&&missing?"PASS":"FAIL"); return !(ok&&missing);
}
