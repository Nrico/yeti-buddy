#pragma once
#include <stdint.h>
// Rotate a square RGB565 frame in place. The LCD window remains fixed.
static void rotateFrame(uint16_t* pixels, unsigned turns) {
  turns &= 3;
  if(!turns) return;
  if(turns==2) {
    for(int a=0;a<8192;++a) {uint16_t v=pixels[a];pixels[a]=pixels[16383-a];pixels[16383-a]=v;}
    return;
  }
  for(int y=0;y<64;++y) for(int x=y;x<127-y;++x) {
    int a=y*128+x, b=x*128+127-y, c=(127-y)*128+127-x, d=(127-x)*128+y;
    uint16_t v=pixels[a];
    if(turns==1) {pixels[a]=pixels[d];pixels[d]=pixels[c];pixels[c]=pixels[b];pixels[b]=v;}
    else {pixels[a]=pixels[b];pixels[b]=pixels[c];pixels[c]=pixels[d];pixels[d]=v;}
  }
}
