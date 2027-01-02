#include "rift_warden/art_catalog.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static FILE *open_binary_file(const char *path)
{
#ifdef _MSC_VER
 FILE *file=NULL;
 if(fopen_s(&file,path,"rb")!=0)return NULL;
 return file;
#else
 return fopen(path,"rb");
#endif
}
#define RW_ART_MAX_FILE_BYTES (16u*1024u*1024u)
#define RW_ART_MAX_IMAGE_DIMENSION 4096u
static const char *const kFiles[RW_ART_RUNTIME_IMAGE_COUNT]={
 "00_main_menu_keyart.bmp","01_the_last_hearth.bmp","02_bellfoundry_steps.bmp",
 "03_ash_orchard.bmp","04_drowned_gallery.bmp","05_tollkeepers_causeway.bmp",
 "06_oathbound_duelist.bmp","07_forge_companion.bmp","08_witch_chronicler.bmp",
 "09_hooded_cartographer.bmp","10_hearth_crest_messenger.bmp",
 "11_chapel_of_knotted_vows.bmp","12_crownless_court.bmp","13_the_last_gate.bmp",
 "14_rift_warden.bmp","15_dawn_after_the_rift.bmp"
};
static uint16_t u16le(const uint8_t *p){return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8u));}
static uint32_t u32le(const uint8_t *p){return (uint32_t)p[0]|((uint32_t)p[1]<<8u)|((uint32_t)p[2]<<16u)|((uint32_t)p[3]<<24u);}
RwArtStatus rw_art_bmp_decode_argb8888(const uint8_t *encoded,size_t encoded_bytes,
 uint32_t *output_pixels,size_t output_capacity_bytes,HyrImageInfo *out_info)
{
 uint32_t pixel_offset,dib_size,raw_width,raw_height,width,height,colors_used,palette_count;
 uint64_t palette_offset,palette_bytes,row_stride,output_bytes;
 uint16_t planes,bpp; uint32_t compression,y; int top_down;
 if(encoded==NULL||output_pixels==NULL||out_info==NULL)return RW_ART_INVALID_ARGUMENT;
 if(encoded_bytes<54u)return RW_ART_BUFFER_TOO_SMALL;
 if(encoded[0]!=(uint8_t)'B'||encoded[1]!=(uint8_t)'M')return RW_ART_BAD_BMP;
 pixel_offset=u32le(&encoded[10]); dib_size=u32le(&encoded[14]);
 raw_width=u32le(&encoded[18]); raw_height=u32le(&encoded[22]);
 planes=u16le(&encoded[26]); bpp=u16le(&encoded[28]); compression=u32le(&encoded[30]);
 colors_used=u32le(&encoded[46]);
 if(dib_size<40u||(uint64_t)14u+dib_size>encoded_bytes||raw_width==0u||
    raw_width>RW_ART_MAX_IMAGE_DIMENSION||raw_height==0u||raw_height==UINT32_C(0x80000000)||
    planes!=1u||bpp!=8u||compression!=0u)return RW_ART_UNSUPPORTED_BMP;
 top_down=(raw_height&UINT32_C(0x80000000))!=0u;
 width=raw_width;height=top_down!=0?(~raw_height+1u):raw_height;
 if(height==0u||height>RW_ART_MAX_IMAGE_DIMENSION)return RW_ART_BAD_BMP;
 palette_count=colors_used==0u?256u:colors_used;
 if(palette_count==0u||palette_count>256u)return RW_ART_BAD_BMP;
 palette_offset=UINT64_C(14)+dib_size;palette_bytes=(uint64_t)palette_count*4u;
 row_stride=((uint64_t)width+3u)&~UINT64_C(3);
 output_bytes=(uint64_t)width*height*sizeof(uint32_t);
 if(palette_offset>encoded_bytes||palette_bytes>(uint64_t)encoded_bytes-palette_offset||
    (uint64_t)pixel_offset<palette_offset+palette_bytes||(uint64_t)pixel_offset>encoded_bytes||
    row_stride*height>(uint64_t)encoded_bytes-pixel_offset)return RW_ART_BAD_BMP;
 if(output_bytes>SIZE_MAX||output_capacity_bytes<(size_t)output_bytes)return RW_ART_BUFFER_TOO_SMALL;
 for(y=0u;y<height;++y){
  uint32_t sy=top_down!=0?y:(height-1u-y);
  const uint8_t *row=encoded+(size_t)((uint64_t)pixel_offset+(uint64_t)sy*row_stride);
  uint32_t x;
  for(x=0u;x<width;++x){
   uint32_t index=row[x];const uint8_t *color;
   if(index>=palette_count)return RW_ART_BAD_BMP;
   color=encoded+(size_t)(palette_offset+(uint64_t)index*4u);
   output_pixels[(size_t)y*width+x]=UINT32_C(0xFF000000)|
    ((uint32_t)color[2]<<16u)|((uint32_t)color[1]<<8u)|(uint32_t)color[0];
  }
 }
 out_info->width=width;out_info->height=height;out_info->pitch_pixels=width;
 out_info->required_bytes=(size_t)output_bytes;return RW_ART_OK;
}
void rw_art_catalog_destroy(RwArtCatalog *catalog)
{
 unsigned i;if(catalog==NULL)return;
 for(i=0u;i<RW_ART_RUNTIME_IMAGE_COUNT;++i){free(catalog->images[i].pixels);memset(&catalog->images[i],0,sizeof(catalog->images[i]));}
 catalog->loaded_mask=0u;
}
static RwArtStatus load_image(RwArtImage *image,const char *path)
{
 FILE *f=open_binary_file(path);long length;uint8_t *encoded;uint32_t *pixels;
 uint64_t output_bytes;HyrImageInfo info;RwArtStatus status;
 if(f==NULL)return RW_ART_IO_ERROR;
 if(fseek(f,0L,SEEK_END)!=0){(void)fclose(f);return RW_ART_IO_ERROR;}
 length=ftell(f);
 if(length<=0L||(unsigned long)length>(unsigned long)RW_ART_MAX_FILE_BYTES||fseek(f,0L,SEEK_SET)!=0){
  (void)fclose(f);return RW_ART_IO_ERROR;
 }
 encoded=(uint8_t *)malloc((size_t)length);
 if(encoded==NULL){(void)fclose(f);return RW_ART_OUT_OF_MEMORY;}
 if(fread(encoded,1u,(size_t)length,f)!=(size_t)length){free(encoded);(void)fclose(f);return RW_ART_IO_ERROR;}
 (void)fclose(f);
 if((size_t)length<54u||u32le(&encoded[18])==0u||
    (u32le(&encoded[18])>RW_ART_MAX_IMAGE_DIMENSION)||
    u32le(&encoded[22])==0u||(u32le(&encoded[22])&UINT32_C(0x7FFFFFFF))>RW_ART_MAX_IMAGE_DIMENSION){
  free(encoded);return RW_ART_BAD_BMP;
 }
 output_bytes=(uint64_t)u32le(&encoded[18])*(uint64_t)(u32le(&encoded[22])&UINT32_C(0x7FFFFFFF))*sizeof(uint32_t);
 if(output_bytes>SIZE_MAX){free(encoded);return RW_ART_BUFFER_TOO_SMALL;}
 pixels=(uint32_t *)malloc((size_t)output_bytes);
 if(pixels==NULL){free(encoded);return RW_ART_OUT_OF_MEMORY;}
 status=rw_art_bmp_decode_argb8888(encoded,(size_t)length,pixels,(size_t)output_bytes,&info);
 free(encoded);
 if(status!=RW_ART_OK){free(pixels);return status;}
 image->pixels=pixels;image->pixel_bytes=info.required_bytes;
 image->texture.pixels=pixels;image->texture.buffer_bytes=info.required_bytes;
 image->texture.width=info.width;image->texture.height=info.height;image->texture.pitch_pixels=info.pitch_pixels;
 return RW_ART_OK;
}
RwArtStatus rw_art_catalog_load(RwArtCatalog *catalog,const char *asset_directory)
{
 char path[1024];const char *root=asset_directory;unsigned i;
 if(catalog==NULL)return RW_ART_INVALID_ARGUMENT;
 rw_art_catalog_destroy(catalog);
 if(root==NULL||root[0]=='\0'){
#ifdef RW_RUNTIME_ART_DIRECTORY
  root=RW_RUNTIME_ART_DIRECTORY;
#else
  root="assets/runtime-art";
#endif
 }
 for(i=0u;i<RW_ART_RUNTIME_IMAGE_COUNT;++i){
  int n=snprintf(path,sizeof(path),"%s/%s",root,kFiles[i]);RwArtStatus status;
  if(n<0||(size_t)n>=sizeof(path)){rw_art_catalog_destroy(catalog);return RW_ART_INVALID_ARGUMENT;}
  status=load_image(&catalog->images[i],path);
  if(status!=RW_ART_OK){rw_art_catalog_destroy(catalog);return status;}
  catalog->loaded_mask|=(uint32_t)1u<<i;
 }
 return rw_art_catalog_is_complete(catalog)!=0?RW_ART_OK:RW_ART_INCOMPLETE_CATALOG;
}
int rw_art_catalog_is_complete(const RwArtCatalog *catalog)
{
 const uint32_t mask=(UINT32_C(1)<<RW_ART_RUNTIME_IMAGE_COUNT)-1u;
 return catalog!=NULL&&catalog->loaded_mask==mask;
}
const HyrRenderTexture *rw_art_catalog_texture(const RwArtCatalog *catalog,RwArtImageId image)
{
 if(catalog==NULL||(unsigned)image>=RW_ART_RUNTIME_IMAGE_COUNT||
    (catalog->loaded_mask&((uint32_t)1u<<(unsigned)image))==0u)return NULL;
 return &catalog->images[(unsigned)image].texture;
}
const char *rw_art_status_name(RwArtStatus status)
{
 switch(status){
 case RW_ART_OK:return "ok";case RW_ART_INVALID_ARGUMENT:return "invalid argument";
 case RW_ART_IO_ERROR:return "runtime art file I/O failed";case RW_ART_BAD_BMP:return "invalid indexed BMP";
 case RW_ART_UNSUPPORTED_BMP:return "unsupported BMP encoding";case RW_ART_BUFFER_TOO_SMALL:return "art buffer too small";
 case RW_ART_OUT_OF_MEMORY:return "art catalog allocation failed";case RW_ART_INCOMPLETE_CATALOG:return "incomplete runtime art catalog";
 default:return "unknown art status";
 }
}
