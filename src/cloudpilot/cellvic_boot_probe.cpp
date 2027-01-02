#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstring>
#include "EmSession.h"
#include "EmCPU68K.h"
#include "EmDevice.h"
#include "EmHAL.h"
#include "EmMemory.h"
#include "Frame.h"
#include <cstdlib>
#include "CellVicProbe.h"

// Experimental PDXK 1.5I configuration. The Palm Vx backend supplies EZ and 8 MiB.
static void configureCellVic() {
  for (auto key : {"CELLVIC_RAW","CELLVIC_RAM_ALIAS","CELLVIC_GPIO","CELLVIC_REMAP",
                   "CELLVIC_ADC","CELLVIC_PEN","CELLVIC_NORMAL","CELLVIC_EXTRA_ROM",
                   "CELLVIC_EMPTY_EXTRA_TABLE"}) setenv(key,"1",1);
  setenv("CELLVIC_BOOT_MARKER","0a520052",1);
}
int main(int argc,char** argv) {
  if(argc<2) return 2;
  std::ifstream in(argv[1],std::ios::binary);
  std::vector<unsigned char> data((std::istreambuf_iterator<char>(in)),{});
  if(data.size()!=1037950 || memcmp(data.data()+8,"JTEL",4)) return 2;
  configureCellVic();
  auto* rom=new uint8[data.size()];
  memcpy(rom,data.data(),data.size());
  fprintf(stderr,"ROM %zu bytes\n",data.size());
  if(!gSession->Initialize(new EmDevice("PalmVx"),rom,data.size())) {
    fprintf(stderr,"ROM rejected\n"); return 3;
  }
  fprintf(stderr,"Initialized PC=%08x\n",gCPU68K->GetPC());
  auto run=[](int steps) {
    for(int i=0;i<steps;i++) gSession->RunEmulation(10000);
  };
  auto tap=[&](int x,int y){
    cvProbeRawX=170+(x-15)*660/130;
    cvProbeRawY=125+(y-15)*650/130;
    cvProbePenDown=cvProbePenChanged=true;
    run(120);
    cvProbePenDown=false;
    cvProbePenChanged=true;
    run(180);
  };
  run(2300);
  tap(15,15); tap(145,15); tap(15,145); tap(145,145);
  bool installed=false;
  for(;;){
  uint32 a=EmMemGet32(0xfffffa00); unsigned w=EmMemGet16(0xfffffa08), h=EmMemGet16(0xfffffa0a)+1;
  unsigned bpp=1<<(EmMemGet8(0xfffffa20)&3), pitch=EmMemGet8(0xfffffa05)*2;
  if(a && w<=320 && h<=320 && pitch>=w*bpp/8 && bpp<=4) {
    FILE* out=fopen("lcd.pgm","wb");
    if(!out)return 5;
    fprintf(out,"P5\n%u %u\n255\n",w,h);
    unsigned hist[16]={};
    for(unsigned y=0;y<h;y++) for(unsigned x=0;x<w;x++) {
      unsigned v=EmMemGet8(a+y*pitch+x*bpp/8);
      v=(v>>(8-bpp-(x*bpp%8)))&((1<<bpp)-1); hist[v]++;
      fputc(255-v*255/((1<<bpp)-1),out);
    }
    fclose(out);
    fprintf(stderr,"Actual framebuffer %ux%u %u bpp pitch=%u histogram",w,h,bpp,pitch);
    for(unsigned i=0;i<(1u<<bpp);i++) {fprintf(stderr," %u",hist[i]);} fprintf(stderr,"\n");
  }

  fprintf(stderr,"pc=%08x mask=%08x pend=%08x t=%04x cnt=%04x tick=%08x\n",gCPU68K->GetPC(),EmMemGet32(0xfffff304),EmMemGet32(0xfffff310),EmMemGet16(0xfffff600),EmMemGet16(0xfffff608),EmMemGet32(0x8242));
  puts("ready"); fflush(stdout);
  int x,y;
  if(scanf("%d%d",&x,&y)!=2)break;
  if(x==-3 && argc==3 && !installed){
    installed=true;
    std::ifstream f(argv[2],std::ios::binary);
    std::vector<unsigned char> v((std::istreambuf_iterator<char>(f)),{});
    if(v.size()<48||v.size()>65536)return 4;
    const unsigned base=0x7c0000, stub=0x7e0000;
    for(unsigned j=0;j<v.size();j++)EmMemPut8(base+j,v[j]);
    unsigned app=EmMemGet32(base), rdb;
    unsigned code=EmMemGet32(base+20);
    if(code<48 || code>v.size() || EmMemGet32(base+28)>65536-code ||
       EmMemGet32(base+40)!=0x9c4db2f3 || EmMemGet32(base+44)!=0x01020304)return 4;
    // Scratch space in guest RAM, not reserved by the OS. One app per boot.
    // Save SR + D0-A6, call TRAP #7 via JSR (AppInstall / ChangeToApplication),
    // record D0, restore context and return to the interrupted instruction.
    rdb=base+EmMemGet32(base+20);
    auto call=[&](bool launch){
      unsigned p=stub;
      fprintf(stderr,"entry %08x sr=%04x sp=%08x\n",gCPU68K->GetPC(),gCPU68K->GetRegister(e68KRegID_SR),gCPU68K->GetSP());
      auto word=[&](unsigned val){ EmMemPut16(p,val);p+=2; };
      auto lng=[&](unsigned val){word(val>>16);word(val);};
      word(0x40e7); word(0x48e7);word(0xfffe);
      if(launch){word(0x42a7);word(0x42a7);}
      else{word(0x2f3c);lng(rdb);}
      word(0x2f3c);lng(launch?app:base);
      word(0x4eb9);lng(stub+80);
      word(0x4fef);word(launch?12:8);
      word(0x23c0);lng(stub+100);
      word(0x4cdf);word(0x7fff);word(0x46df);
      word(0x4ef9);lng(gCPU68K->GetPC());
      p=stub+80;word(launch?0x703e:0x7035);word(0x4e47);word(0x4e75);
      EmMemPut32(stub+100,0xdeadbeef);
      gCPU68K->SetPC(stub);
      run(500);
      fprintf(stderr,"CVX %08x launch=%d status=%08x pc=%08x\n",app,launch,EmMemGet32(stub+100),gCPU68K->GetPC());
    };
    call(false);
    if(EmMemGet16(stub+102)!=0)return 6;
    if(y)call(true);
    if(EmMemGet16(stub+102)!=0)return 7;
  }

  if(x==-1 && y>=0)run(y);
  else if(x>=0 && x<160 && y>=0 && y<160)tap(x,y);
  }
}
