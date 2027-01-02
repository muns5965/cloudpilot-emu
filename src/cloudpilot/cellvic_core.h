// CellVic PDXK 1.5I on the Palm Vx backend (EZ, 8 MiB): what the PC probe and
// the web page share.
#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>
#include "EmSession.h"
#include "EmCPU68K.h"
#include "EmDevice.h"
#include "EmHAL.h"
#include "EmMemory.h"
#include "Frame.h"
#include "CellVicProbe.h"

// finds the font table of that file; false if this is not such a file
inline bool cvFont(const uint8* data, size_t size) {
  static const uint16 dim[7][2] = {{10, 12}, {8, 10}, {10, 12}, {12, 12}, {12, 9}, {12, 11}};
  auto be = [&](size_t o, int n) {
    uint32 v = 0;
    while (n--) v = v << 8 | data[o++];
    return v;
  };
  if (size < 0x10000 || memcmp(data + 8, "JTEL", 4)) return false;
  // entries of 10 bytes: address (the file is at 0x00a00000), number, width, height
  for (size_t t = 0; t + 120 <= size; t += 2) {
    int i = 0;
    while (i < 12 && be(t + 10 * i + 4, 2) == uint32(i)) i++;
    if (i < 12) continue;
    for (i = 6; i < 12; i++)
      if (be(t + 10 * i + 6, 2) != dim[i - 6][0] || be(t + 10 * i + 8, 2) != dim[i - 6][1]) break;
    if (i < 12) continue;
    // number and bytes of each font: Hangul, small and large symbols, then the
    // two proportional ones (9 is empty)
    static const struct { int id; size_t bytes; } take[] = {
        {6, 2350 * 24}, {7, 376 * 10}, {8, 376 * 24}, {10, 952}, {11, 1200}};
    std::vector<uint8> out;
    for (auto f : take) {
      size_t from = size_t(be(t + 10 * f.id, 4)) - 0xa00000;
      if (from >= size || f.bytes > size - from) return false;
      out.insert(out.end(), data + from, data + from + f.bytes);
    }
    cvFontFile = std::move(out);
    return true;
  }
  return false;
}

inline void cvRun(int steps) {
  for (int i = 0; i < steps; i++) gSession->RunEmulation(10000);
}

// pen position in screen pixels; y below 160 is the silkscreen
inline void cvPen(bool down, int x, int y) {
  if (down) {
    cvProbeRawX = 170 + (x - 15) * 660 / 130;
    cvProbeRawY = 125 + (y - 15) * 650 / 130;
  }
  cvProbePenDown = down;
  cvProbePenChanged = true;
}

inline void cvTap(int x, int y) {
  cvPen(true, x, y);
  cvRun(120);
  cvPen(false, x, y);
  cvRun(180);
}

// boots to the end of the first calibration; false if the image is not the ROM
inline bool cvBoot(const uint8* data, size_t size) {
  if (size != 1037950 || memcmp(data + 8, "JTEL", 4)) return false;
  auto* rom = new uint8[size];
  memcpy(rom, data, size);
  if (!gSession->Initialize(new EmDevice("PalmVx"), rom, size)) return false;
  cvRun(2300);
  cvTap(15, 15);
  cvTap(145, 15);
  cvTap(15, 145);
  cvTap(145, 145);
  return true;
}

// installs an application in guest memory and optionally starts it; one per boot.
// Returns 0, or the step that failed.
inline int cvInstall(const std::vector<unsigned char>& v, bool start) {
  if (v.size() < 48 || v.size() > 0x1c0000) return 4;
    const unsigned base=0x600000, stub=0x7e0000;
    for(unsigned j=0;j<v.size();j++)EmMemPut8(base+j,v[j]);
    unsigned app=EmMemGet32(base), rdb;
    unsigned code=EmMemGet32(base+20);
    if(code<48 || code>v.size() || EmMemGet32(base+28)>0x10000 ||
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
      cvRun(500);
      fprintf(stderr,"CVX %08x launch=%d status=%08x pc=%08x\n",app,launch,EmMemGet32(stub+100),gCPU68K->GetPC());
    };
    call(false);
    if(EmMemGet16(stub+102)!=0)return 6;
    cvApiLog = getenv("CELLVIC_APILOG") != nullptr;
    if(start)call(true);
    if(EmMemGet16(stub+102)!=0)return 7;
  return 0;
}
