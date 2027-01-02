#include "rift_warden/art_catalog.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
static void put16(uint8_t *b,size_t o,uint16_t v){b[o]=(uint8_t)v;b[o+1u]=(uint8_t)(v>>8u);}
static void put32(uint8_t *b,size_t o,uint32_t v){b[o]=(uint8_t)v;b[o+1u]=(uint8_t)(v>>8u);b[o+2u]=(uint8_t)(v>>16u);b[o+3u]=(uint8_t)(v>>24u);}
static void make_bmp(uint8_t b[1086]){
 unsigned i;memset(b,0,1086u);b[0]='B';b[1]='M';put32(b,2u,1086u);put32(b,10u,1078u);put32(b,14u,40u);
 put32(b,18u,2u);put32(b,22u,2u);put16(b,26u,1u);put16(b,28u,8u);put32(b,34u,8u);put32(b,46u,256u);
 for(i=0;i<256u;++i){b[54u+i*4u]=(uint8_t)i;b[55u+i*4u]=(uint8_t)i;b[56u+i*4u]=(uint8_t)i;}
 b[1078]=2u;b[1079]=3u;b[1082]=0u;b[1083]=1u;
}
int main(void){
 uint8_t bmp[1086];uint32_t pixels[4]={0};HyrImageInfo info={0};
 make_bmp(bmp);assert(rw_art_bmp_decode_argb8888(bmp,sizeof(bmp),pixels,sizeof(pixels),&info)==RW_ART_OK);
 assert(info.width==2u&&info.height==2u&&info.pitch_pixels==2u);
 assert(pixels[0]==UINT32_C(0xFF000000)&&pixels[1]==UINT32_C(0xFF010101));
 assert(pixels[2]==UINT32_C(0xFF020202)&&pixels[3]==UINT32_C(0xFF030303));
 assert(rw_art_bmp_decode_argb8888(bmp,sizeof(bmp),pixels,sizeof(uint32_t),&info)==RW_ART_BUFFER_TOO_SMALL);
 bmp[0]='X';assert(rw_art_bmp_decode_argb8888(bmp,sizeof(bmp),pixels,sizeof(pixels),&info)==RW_ART_BAD_BMP);
 puts("Rift Warden runtime art catalog tests passed.");return 0;
}
