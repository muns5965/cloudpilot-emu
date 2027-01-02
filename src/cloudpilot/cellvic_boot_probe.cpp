#include <cstdio>
#include <fstream>
#include <iterator>
#include <vector>
#include <cstring>
#include "cellvic_core.h"

int main(int argc,char** argv) {
  if(argc<2) return 2;
  std::ifstream in(argv[1],std::ios::binary);
  std::vector<unsigned char> data((std::istreambuf_iterator<char>(in)),{});
    fprintf(stderr,"ROM %zu bytes\n",data.size());
  if(!cvBoot(data.data(),data.size())) {
    fprintf(stderr,"ROM rejected\n"); return 3;
  }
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
    if(int e=cvInstall(v,y))return e;
  }

  if(x==-1 && y>=0)cvRun(y);
  else if(x>=0 && x<160 && y>=0 && y<160)cvTap(x,y);
  }
}
