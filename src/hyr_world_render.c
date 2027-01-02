#include "rift_warden/hyr_world_render.h"
#include "rift_warden/campaign.h"
#include "rift_warden/hyr_visual_renderer.h"
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

typedef struct RwVec3 {float x,y,z;} RwVec3;
typedef struct RwPalette {uint32_t sky_top,sky_bottom,floor,wall,trim,accent,glow;} RwPalette;
static const RwPalette kPalettes[8]={
 {0xFF171A22u,0xFF43352Fu,0xFF655545u,0xFF55483Du,0xFFA88758u,0xFFBF9654u,0xFFFFC66Au},
 {0xFF131720u,0xFF553A2Bu,0xFF4F4B47u,0xFF39383Au,0xFF9A6A35u,0xFFBA7B34u,0xFFFFB957u},
 {0xFF18151Au,0xFF58353Au,0xFF484047u,0xFF403039u,0xFF70504Au,0xFF973F3Bu,0xFFFF784Cu},
 {0xFF101B29u,0xFF385B68u,0xFF3B5961u,0xFF344A55u,0xFF75969Au,0xFF4D8F9Au,0xFF9BE5E8u},
 {0xFF171B28u,0xFF394654u,0xFF52544Fu,0xFF41494Au,0xFF7A705Du,0xFF9A7845u,0xFFFFC66Au},
 {0xFF1C1621u,0xFF4D3342u,0xFF53464Au,0xFF483B43u,0xFF9C7774u,0xFFB66A57u,0xFFFFD28Eu},
 {0xFF141925u,0xFF3C4050u,0xFF4D4B4Du,0xFF363946u,0xFF8D7D70u,0xFF8A3D49u,0xFFFFB45Eu},
 {0xFF0D1020u,0xFF29283Fu,0xFF343342u,0xFF292B3Au,0xFF6D6680u,0xFF6650A1u,0xFFC2A8FFu}
};
static const uint32_t kAccentFrameIds[4]={0u,1u,2u,1u};
static const uint32_t kAccentFrameEvents[4]={0u,1u,2u,1u};
static const HyrAnimClip kAccentClip={kAccentFrameIds,kAccentFrameEvents,4u,12u,(uint8_t)HYR_ANIM_LOOP,0u};

static uint32_t shade_material(uint32_t argb,RwVec3 normal,float roughness,float metallic)
{
 const Hyr3DVec3 n={normal.x,normal.y,normal.z},view={0.0f,0.7071f,0.7071f},light={-0.4082f,0.8165f,0.4082f};
 const Hyr3DVec3 albedo={(float)((argb>>16u)&0xFFu)/255.0f,(float)((argb>>8u)&0xFFu)/255.0f,(float)(argb&0xFFu)/255.0f};
 Hyr3DVec3 lit;uint32_t result=argb;
 if(hyr3d_ggx_lighting(n,view,light,albedo,roughness,metallic,&lit)==HYR_RENDER_OK)(void)hyr3d_tonemap_aces(lit,1.25f,&result);
 return result;
}
static uint32_t depth_for(RwVec3 p){float d=0.5f+(p.x+p.z)*0.018f;if(d<0.05f)d=0.05f;if(d>0.95f)d=0.95f;return 1u+(uint32_t)(d*16777214.0f);}
static Hyr3DVertex project_vertex(Hyr3DTarget t,RwVec3 p,uint32_t c)
{
 const float smaller=(float)(t.width<t.height?t.width:t.height),scale=smaller/18.0f;
 const float sx=(float)t.width*0.5f+(p.x-p.z)*0.7071067f*scale,sy=(float)t.height*0.72f+((p.x+p.z)*0.34f-p.y)*scale*0.78f;
 Hyr3DVertex v;v.x_q8=(int32_t)(sx*256.0f);v.y_q8=(int32_t)(sy*256.0f);v.depth24=depth_for(p);v.reciprocal_w=1.0f;v.color_argb=c;return v;
}
static int draw_triangle(Hyr3DTarget t,RwVec3 a,RwVec3 b,RwVec3 c,uint32_t color,RwVec3 normal,float rough,float metal)
{
 uint32_t material=shade_material(color,normal,rough,metal);
 return hyr3d_raster_triangle(t,project_vertex(t,a,material),project_vertex(t,b,material),project_vertex(t,c,material))==HYR_RENDER_OK;
}
static int draw_box(Hyr3DTarget t,float x,float y,float z,float hx,float hy,float hz,uint32_t color,float rough,float metal)
{
 static const uint8_t tri[12][3]={{0,2,1},{0,3,2},{4,5,6},{4,6,7},{0,4,7},{0,7,3},{1,2,6},{1,6,5},{0,1,5},{0,5,4},{3,7,6},{3,6,2}};
 static const RwVec3 normals[6]={{0,0,-1},{0,0,1},{-1,0,0},{1,0,0},{0,-1,0},{0,1,0}};
 RwVec3 v[8];unsigned f,k;
 v[0]=(RwVec3){x-hx,y-hy,z-hz};v[1]=(RwVec3){x+hx,y-hy,z-hz};v[2]=(RwVec3){x+hx,y+hy,z-hz};v[3]=(RwVec3){x-hx,y+hy,z-hz};
 v[4]=(RwVec3){x-hx,y-hy,z+hz};v[5]=(RwVec3){x+hx,y-hy,z+hz};v[6]=(RwVec3){x+hx,y+hy,z+hz};v[7]=(RwVec3){x-hx,y+hy,z+hz};
 for(f=0;f<6u;++f)for(k=0;k<2u;++k){const uint8_t *q=tri[f*2u+k];if(!draw_triangle(t,v[q[0]],v[q[1]],v[q[2]],color,normals[f],rough,metal))return 0;}
 return 1;
}
static int draw_flame(Hyr3DTarget t,float x,float y,float z,uint32_t glow,uint32_t frame)
{float h=0.16f+(float)frame*0.055f,half=0.08f+(float)frame*0.012f;return draw_box(t,x,y+h,z,half,h,half,glow,0.38f,0.0f);}
static int draw_arch(Hyr3DTarget t,const RwPalette *p)
{return draw_box(t,-5.4f,3,-4,0.55f,3,0.55f,p->trim,0.8f,0.05f)&&draw_box(t,5.4f,3,-4,0.55f,3,0.55f,p->trim,0.8f,0.05f)&&draw_box(t,0,6,-4,5.9f,0.55f,0.65f,p->trim,0.75f,0.08f);}
static int draw_hub(Hyr3DTarget t,const RwPalette *p,uint32_t frame)
{return draw_box(t,-4.2f,1.2f,-2.9f,1.1f,1.15f,0.55f,p->trim,0.85f,0.05f)&&draw_box(t,-4.2f,0.6f,-2.25f,0.55f,0.45f,0.12f,p->glow,0.4f,0)&&draw_box(t,0.1f,0.75f,0.9f,1.55f,0.75f,0.9f,p->wall,0.9f,0)&&draw_box(t,0.1f,1.55f,0.9f,1.65f,0.1f,1,p->trim,0.8f,0.05f)&&draw_box(t,4.5f,0.65f,-1.8f,1.1f,0.65f,0.9f,p->wall,0.9f,0)&&draw_box(t,4.5f,1.42f,-1.8f,1.2f,0.12f,1,p->trim,0.8f,0.05f)&&draw_flame(t,-4.2f,2.4f,-2.1f,p->glow,frame);}
static int draw_room_props(Hyr3DTarget t,uint8_t room,const RwPalette *p,uint32_t frame)
{
 switch((RwRoomId)room){
 case RW_ROOM_BELLFOUNDRY:return draw_box(t,0,4,-2.7f,1.25f,1,1,p->accent,0.28f,0.72f)&&draw_box(t,0,5.7f,-2.7f,0.22f,0.85f,0.22f,p->trim,0.55f,0.45f)&&draw_box(t,-3.6f,2.2f,-3.7f,0.55f,2.2f,0.55f,p->wall,0.8f,0.05f)&&draw_box(t,3.6f,2.2f,-3.7f,0.55f,2.2f,0.55f,p->wall,0.8f,0.05f)&&draw_flame(t,-5.1f,0,-2.6f,p->glow,frame);
 case RW_ROOM_ASH_ORCHARD:{static const float tx[3]={-3.7f,0,3.8f};unsigned i;for(i=0;i<3u;++i)if(!draw_box(t,tx[i],1.65f,-2.5f+(float)(i%2u),0.34f,1.65f,0.34f,p->wall,0.95f,0)||!draw_box(t,tx[i],3.35f,-2.5f+(float)(i%2u),1.05f,0.85f,1,p->accent,0.92f,0))return 0;return draw_flame(t,4.9f,0,1.1f,p->glow,frame);}
 case RW_ROOM_DROWNED_GALLERY:return draw_box(t,-4,2.5f,-3,0.55f,2.5f,0.55f,p->trim,0.18f,0.22f)&&draw_box(t,4,2.5f,-3,0.55f,2.5f,0.55f,p->trim,0.18f,0.22f)&&draw_box(t,-4,2.5f,2,0.55f,2.5f,0.55f,p->trim,0.18f,0.22f)&&draw_box(t,4,2.5f,2,0.55f,2.5f,0.55f,p->trim,0.18f,0.22f)&&draw_box(t,0,0.45f,-0.5f,1.4f,0.45f,1.1f,p->accent,0.22f,0.28f)&&draw_flame(t,-5,0,-3,p->glow,frame);
 case RW_ROOM_TOLLKEEPERS_CAUSEWAY:return draw_box(t,-5.8f,0.65f,0,0.28f,0.65f,4.6f,p->trim,0.85f,0)&&draw_box(t,5.8f,0.65f,0,0.28f,0.65f,4.6f,p->trim,0.85f,0)&&draw_box(t,4.2f,1.15f,-2.4f,1.35f,1.15f,1,p->wall,0.9f,0)&&draw_box(t,4.2f,2.35f,-2.4f,1.5f,0.12f,1.1f,p->accent,0.8f,0.05f)&&draw_flame(t,-5.7f,1.1f,-2.8f,p->glow,frame);
 case RW_ROOM_KNOTTED_VOWS_CHAPEL:return draw_box(t,0,0.9f,-2.8f,1.5f,0.9f,0.9f,p->trim,0.75f,0.05f)&&draw_box(t,-3.3f,1.4f,0.2f,0.28f,1.4f,0.28f,p->wall,0.85f,0)&&draw_box(t,3.3f,1.4f,0.2f,0.28f,1.4f,0.28f,p->wall,0.85f,0)&&draw_flame(t,-1.8f,0,-1.3f,p->glow,frame)&&draw_flame(t,1.8f,0,-1.3f,p->glow,frame);
 case RW_ROOM_CROWNLESS_COURT:return draw_box(t,0,0.75f,-3,1.8f,0.75f,0.9f,p->trim,0.75f,0.05f)&&draw_box(t,0,2,-3,1,1.25f,0.55f,p->wall,0.85f,0)&&draw_box(t,-4.7f,2.2f,-3.9f,0.45f,2.2f,0.45f,p->trim,0.8f,0.05f)&&draw_box(t,4.7f,2.2f,-3.9f,0.45f,2.2f,0.45f,p->trim,0.8f,0.05f)&&draw_flame(t,-5.1f,0,-1.8f,p->glow,frame);
 case RW_ROOM_LAST_GATE:return draw_box(t,-2.7f,3,-3.3f,0.32f,3,0.42f,p->trim,0.36f,0.25f)&&draw_box(t,2.7f,3,-3.3f,0.32f,3,0.42f,p->trim,0.36f,0.25f)&&draw_box(t,0,5.9f,-3.3f,3,0.32f,0.48f,p->accent,0.3f,0.4f)&&draw_box(t,0,2.9f,-3.55f,1.7f,2.6f,0.12f,p->glow,0.3f,0)&&draw_flame(t,-4.6f,0,-2.7f,p->glow,frame);
 default:return 0;
 }
}
static int draw_character(Hyr3DTarget t,const RwState *duel,int boss,uint8_t room)
{
 const float q=1.0f/32767.0f,scale=boss!=0?1.18f:1.0f;
 const float rx=boss!=0?(float)duel->boss_root_q16[0]:(float)duel->player_root_q16[0];
 const float ry=boss!=0?(float)duel->boss_root_q16[1]:(float)duel->player_root_q16[1];
 const float rz=boss!=0?(float)duel->boss_root_q16[2]:(float)duel->player_root_q16[2];
 const float root_x=rx/(float)RW_Q16_ONE,root_y=ry/(float)RW_Q16_ONE,root_z=rz/(float)RW_Q16_ONE;
 const float stance=(float)duel->stance_bias_x_q15*q*0.18f,twist=(float)duel->torso_twist_q15*q*0.22f;
 const float dip=(float)duel->shoulder_dip_q15*q*0.12f,head=(float)duel->head_lean_q15*q*0.12f;
 const float weight=(float)duel->weight_shift_q15*q*0.13f,x=root_x+stance+(boss!=0?0:weight),z=root_z;
 uint32_t armour=boss!=0?0xFF282936u:0xFF3A414Du,cloth=boss!=0?0xFF663D59u:0xFF883D43u;
 uint32_t metal=boss!=0?0xFF99815Cu:0xFFB1A18Au,weapon=boss!=0?0xFF8270B5u:0xFFD0D2D5u;
 if(boss!=0){switch((RwRoomId)room){
 case RW_ROOM_BELLFOUNDRY:armour=0xFF66513Bu;cloth=0xFF8F4D30u;metal=0xFFB58B4Eu;weapon=0xFFC39A56u;break;
 case RW_ROOM_ASH_ORCHARD:armour=0xFF38372Fu;cloth=0xFF713A35u;metal=0xFF8E7650u;weapon=0xFF9D533Au;break;
 case RW_ROOM_DROWNED_GALLERY:armour=0xFF29464Au;cloth=0xFF365D68u;metal=0xFF87B0AEu;weapon=0xFF72BFC5u;break;
 case RW_ROOM_TOLLKEEPERS_CAUSEWAY:armour=0xFF363C40u;cloth=0xFF665C49u;metal=0xFF9A8B70u;weapon=0xFFB2A58Du;break;
 case RW_ROOM_KNOTTED_VOWS_CHAPEL:armour=0xFF544347u;cloth=0xFF803C48u;metal=0xFFC1A27Au;weapon=0xFFD0B48Du;break;
 case RW_ROOM_CROWNLESS_COURT:armour=0xFF343746u;cloth=0xFF733B4Au;metal=0xFFB39A6Cu;weapon=0xFFC5A66Fu;break;
 case RW_ROOM_LAST_GATE:armour=0xFF242433u;cloth=0xFF57385Fu;metal=0xFF8C7AAFu;weapon=0xFFA78DE5u;break;default:break;}}
 {
  const float torso=root_y+1.42f*scale-dip,shoulder=x+twist,head_y=root_y+2.48f*scale+head;
  if(!draw_box(t,x,root_y+0.42f*scale,z,0.18f*scale,0.43f*scale,0.20f*scale,armour,0.68f,0.22f)||
   !draw_box(t,x-0.19f*scale,root_y+0.43f*scale,z,0.14f*scale,0.43f*scale,0.18f*scale,armour,0.72f,0.12f)||
   !draw_box(t,x+0.19f*scale,root_y+0.43f*scale,z,0.14f*scale,0.43f*scale,0.18f*scale,armour,0.72f,0.12f)||
   !draw_box(t,x,torso,z,0.42f*scale,0.65f*scale,0.30f*scale,armour,0.55f,0.28f)||
   !draw_box(t,x-0.03f*scale,torso-0.06f*scale,z+0.31f*scale,0.33f*scale,0.51f*scale,0.08f*scale,cloth,0.9f,0)||
   !draw_box(t,shoulder-0.52f*scale,torso+0.05f*scale,z,0.16f*scale,0.49f*scale,0.17f*scale,armour,0.6f,0.22f)||
   !draw_box(t,shoulder+0.52f*scale,torso+0.08f*scale,z,0.16f*scale,(0.45f-dip)*scale,0.17f*scale,armour,0.6f,0.22f)||
   !draw_box(t,x,head_y,z,0.28f*scale,0.31f*scale,0.26f*scale,metal,0.48f,0.24f)||
   !draw_box(t,x,root_y+1.0f*scale,z,0.37f*scale,0.09f*scale,0.31f*scale,metal,0.42f,0.38f))return 0;
  if(boss!=0){uint32_t crown=duel->phase==RW_PHASE_LAST_WARDEN?0xFF9C75D8u:metal;return draw_box(t,x,root_y+2.84f*scale,z,0.34f*scale,0.11f*scale,0.31f*scale,crown,0.35f,0.55f)&&draw_box(t,x-0.82f*scale,root_y+1.25f*scale,z-0.12f,0.09f*scale,0.95f*scale,0.10f*scale,weapon,0.28f,0.65f);}
  return draw_box(t,x+0.78f*scale+twist,root_y+1.27f*scale,z-0.12f,0.065f*scale,0.78f*scale,0.07f*scale,weapon,0.32f,0.68f);
 }
}
static int target_valid(Hyr3DTarget t)
{
 size_t px,bytes;if(t.color_argb==NULL||t.depth24==NULL||t.width==0u||t.height==0u||t.width>HYR_RENDER_MAX_DIMENSION||t.height>HYR_RENDER_MAX_DIMENSION||t.pitch_pixels<t.width)return 0;
 if((size_t)t.pitch_pixels>SIZE_MAX/(size_t)t.height)return 0;px=(size_t)t.pitch_pixels*t.height;if(px>SIZE_MAX/sizeof(uint32_t))return 0;bytes=px*sizeof(uint32_t);return t.color_bytes>=bytes&&t.depth_bytes>=bytes;
}
static int advance_accent(RwWorldRenderState *s,uint8_t room,uint64_t tick,uint32_t *frame)
{
 uint64_t elapsed;size_t count=0u;HyrAnimEvent events[16];HyrAnimStatus status;
 if(s->initialized==0u||s->current_room!=room||tick<s->last_tick){if(hyr_anim_player_init(&kAccentClip,&s->accent_animation)!=HYR_ANIM_OK)return 0;s->current_room=room;s->last_tick=tick;s->initialized=1u;}
 else{elapsed=tick-s->last_tick;if(elapsed>HYR_ANIM_MAX_ADVANCE_TICKS)elapsed%=(uint64_t)(kAccentClip.frame_count*kAccentClip.frame_duration_ticks);status=hyr_anim_advance(&kAccentClip,&s->accent_animation,(uint32_t)elapsed,events,16u,&count);if(status!=HYR_ANIM_OK&&status!=HYR_ANIM_FINISHED)return 0;s->last_tick=tick;}
 *frame=hyr_anim_current_frame_id(&kAccentClip,&s->accent_animation);return 1;
}
static RwArtImageId bg_id(uint8_t room)
{
 if(room==RW_WORLD_MAIN_MENU)return RW_ART_MAIN_MENU_KEYART;
 if(room==RW_WORLD_ENDING_SCREEN)return RW_ART_DAWN_AFTER_RIFT;
 if(room==RW_WORLD_HOME_HUB)return RW_ART_LAST_HEARTH;
 switch((RwRoomId)room){case RW_ROOM_BELLFOUNDRY:return RW_ART_BELLFOUNDRY;case RW_ROOM_ASH_ORCHARD:return RW_ART_ASH_ORCHARD;
 case RW_ROOM_DROWNED_GALLERY:return RW_ART_DROWNED_GALLERY;case RW_ROOM_TOLLKEEPERS_CAUSEWAY:return RW_ART_TOLLKEEPERS_CAUSEWAY;
 case RW_ROOM_KNOTTED_VOWS_CHAPEL:return RW_ART_KNOTTED_VOWS_CHAPEL;case RW_ROOM_CROWNLESS_COURT:return RW_ART_CROWNLESS_COURT;case RW_ROOM_LAST_GATE:return RW_ART_LAST_GATE;default:return RW_ART_LAST_HEARTH;}
}
static int blit_art(HyrRenderSurface dst,const RwArtCatalog *art,RwArtImageId id,Hyr2DRect target)
{
 const HyrRenderTexture *src=rw_art_catalog_texture(art,id);Hyr2DRect rect;
 if(src==NULL)return 0;rect=(Hyr2DRect){0,0,(int32_t)src->width,(int32_t)src->height};
 return hyr2d_blit_bilinear(dst,src,rect,target)==HYR_RENDER_OK;
}
static int portrait(HyrRenderSurface dst,const RwArtCatalog *art,RwArtImageId id,int32_t x,int32_t y,int32_t size)
{
 Hyr2DRect frame={x-3,y-3,size+6,size+6},rect={x,y,size,size};
 return hyr2d_clear_rect(dst,frame,UINT32_C(0xFF17151A))==HYR_RENDER_OK&&blit_art(dst,art,id,rect);
}
static int hub_portraits(HyrRenderSurface dst,const RwArtCatalog *art)
{
 int32_t size=(int32_t)dst.height/4,gap=size+8,total=gap*4-8;
 int32_t start=(int32_t)dst.width>total+16?(int32_t)dst.width-total-8:8,y=(int32_t)dst.height-size-8;
 return portrait(dst,art,RW_ART_FORGE_COMPANION,start,y,size)&&portrait(dst,art,RW_ART_WITCH_CHRONICLER,start+gap,y,size)&&
 portrait(dst,art,RW_ART_HOODED_CARTOGRAPHER,start+gap*2,y,size)&&portrait(dst,art,RW_ART_HEARTH_CREST_MESSENGER,start+gap*3,y,size);
}
static int combat_hud(HyrRenderSurface surface,const RwState *duel)
{
    const int32_t margin=12;
    const int32_t bar_height=surface.height<360u?8:14;
    const int32_t bar_width=(int32_t)surface.width/3;
    const int32_t right_x=(int32_t)surface.width-margin-bar_width;
    const int32_t y=margin;
    const int32_t player_fill=duel->player_max_health==0u?0:
        (int32_t)(((uint64_t)(uint32_t)bar_width*duel->player_health)/duel->player_max_health);
    const int32_t boss_fill=duel->boss_max_health==0u?0:
        (int32_t)(((uint64_t)(uint32_t)bar_width*duel->boss_health)/duel->boss_max_health);
    const Hyr2DRect player_border={margin-2,y-2,bar_width+4,bar_height+4};
    const Hyr2DRect boss_border={right_x-2,y-2,bar_width+4,bar_height+4};
    const Hyr2DRect player_back={margin,y,bar_width,bar_height};
    const Hyr2DRect boss_back={right_x,y,bar_width,bar_height};
    const Hyr2DRect player_value={margin,y,player_fill,bar_height};
    const Hyr2DRect boss_value={right_x,y,boss_fill,bar_height};
    const int32_t phase_width=16;
    const int32_t phase_gap=6;
    const int32_t phase_total=phase_width*3+phase_gap*2;
    const int32_t phase_x=((int32_t)surface.width-phase_total)/2;
    const int32_t phase_y=y+bar_height+12;
    const int32_t tell_size=surface.height<360u?12:22;
    const int32_t tell_x=((int32_t)surface.width-tell_size)/2;
    const int32_t tell_y=phase_y+12;
    uint32_t tell_color=UINT32_C(0xFF5C626B);
    Hyr2DRect tell_border={tell_x-3,tell_y-3,tell_size+6,tell_size+6};
    Hyr2DRect tell_rect={tell_x,tell_y,tell_size,tell_size};
    unsigned i;

    if(hyr2d_clear_rect(surface,player_border,UINT32_C(0xFFC4A66C))!=HYR_RENDER_OK ||
       hyr2d_clear_rect(surface,boss_border,UINT32_C(0xFFC4A66C))!=HYR_RENDER_OK ||
       hyr2d_clear_rect(surface,player_back,UINT32_C(0xFF17151A))!=HYR_RENDER_OK ||
       hyr2d_clear_rect(surface,boss_back,UINT32_C(0xFF17151A))!=HYR_RENDER_OK) return 0;
    if(player_fill>0 && hyr2d_clear_rect(surface,player_value,UINT32_C(0xFFB94943))!=HYR_RENDER_OK) return 0;
    if(boss_fill>0 && hyr2d_clear_rect(surface,boss_value,UINT32_C(0xFF8060BA))!=HYR_RENDER_OK) return 0;

    for(i=0u;i<3u;++i){
        const Hyr2DRect segment={phase_x+(int32_t)i*(phase_width+phase_gap),phase_y,phase_width,6};
        const uint32_t color=(uint8_t)(i+1u)==duel->phase?
            UINT32_C(0xFFFFC66A):UINT32_C(0xFF39343D);
        if(hyr2d_clear_rect(surface,segment,color)!=HYR_RENDER_OK) return 0;
    }

    switch((RwAttackShape)duel->boss_attack_shape){
    case RW_ATTACK_SHAPE_HIGH:tell_color=UINT32_C(0xFFE4B75F);break;
    case RW_ATTACK_SHAPE_THRUST:tell_color=UINT32_C(0xFFCF5C52);break;
    case RW_ATTACK_SHAPE_SWEEP:tell_color=UINT32_C(0xFFD48D48);break;
    case RW_ATTACK_SHAPE_PROJECTILE:tell_color=UINT32_C(0xFF5FADC4);break;
    case RW_ATTACK_SHAPE_UNBLOCKABLE:tell_color=UINT32_C(0xFFB66CE0);break;
    case RW_ATTACK_SHAPE_BAIT:tell_color=UINT32_C(0xFF9B9B9B);break;
    default:break;
    }
    if(duel->boss_mode==RW_BOSS_TELEGRAPH){
        if(hyr2d_clear_rect(surface,tell_border,UINT32_C(0xFFD9C18D))!=HYR_RENDER_OK ||
           hyr2d_clear_rect(surface,tell_rect,tell_color)!=HYR_RENDER_OK) return 0;
    }
    return 1;
}

static int combat_portraits(HyrRenderSurface dst,const RwArtCatalog *art,uint8_t room)
{
 int32_t size=(int32_t)dst.height/4,y=(int32_t)dst.height-size-8,right=(int32_t)dst.width-size-8;
 RwArtImageId enemy=room==(uint8_t)RW_ROOM_LAST_GATE?RW_ART_RIFT_WARDEN:RW_ART_HEARTH_CREST_MESSENGER;
 return portrait(dst,art,RW_ART_OATHBOUND_DUELIST,8,y,size)&&portrait(dst,art,enemy,right,y,size);
}
static void matrix_identity(float matrix[16])
{
    static const float identity[16] = {
        1.0f,0.0f,0.0f,0.0f,
        0.0f,1.0f,0.0f,0.0f,
        0.0f,0.0f,1.0f,0.0f,
        0.0f,0.0f,0.0f,1.0f
    };
    memcpy(matrix, identity, sizeof(identity));
}

static int render_authored_duel(
    Hyr3DTarget target,
    uint8_t room,
    const RwState *duel,
    const RwWorldVisualAssets *assets)
{
    RwVisualCamera camera;
    RwVisualRenderStyle arena_style, hero_style, boss_style;
    RwVisualRenderStats stats;
    float view_projection[16];
    float arena_world[16], hero_world[16], boss_world[16];
    float player_x = (float)duel->player_root_q16[0] / (float)RW_Q16_ONE;
    float player_y = (float)duel->player_root_q16[1] / (float)RW_Q16_ONE;
    float player_z = (float)duel->player_root_q16[2] / (float)RW_Q16_ONE;
    float boss_x = (float)duel->boss_root_q16[0] / (float)RW_Q16_ONE;
    float boss_y = (float)duel->boss_root_q16[1] / (float)RW_Q16_ONE;
    float boss_z = (float)duel->boss_root_q16[2] / (float)RW_Q16_ONE;

    if (!rw_world_visual_assets_ready(assets)) return 0;
    /* An oblique shoulder view keeps the fixed duel lane clear of the
       central entrance pillar in the authored arena mesh. */
    camera.position = (Hyr3DVec3){5.2f, 5.5f, 10.8f};
    camera.target = (Hyr3DVec3){0.0f, 1.30f, -1.8f};
    camera.up = (Hyr3DVec3){0.0f, 1.0f, 0.0f};
    camera.vertical_fov_degrees = 49.0f;
    camera.near_plane = 0.1f;
    camera.far_plane = 80.0f;
    if (rw_visual_camera_build_view_projection(&camera, target.width, target.height,
            view_projection) != RW_VISUAL_OK) return 0;

    matrix_identity(arena_world);
    matrix_identity(hero_world);
    matrix_identity(boss_world);
    hero_world[0] = -0.78f;
    hero_world[5] = 0.78f;
    hero_world[10] = -0.78f;
    hero_world[12] = player_x;
    hero_world[13] = player_y;
    hero_world[14] = player_z;
    boss_world[0] = 0.92f;
    boss_world[5] = 0.92f;
    boss_world[10] = 0.92f;
    boss_world[12] = boss_x;
    boss_world[13] = boss_y;
    boss_world[14] = boss_z;

    rw_visual_render_style_default(&arena_style);
    arena_style.camera_position = camera.position;
    arena_style.ambient_strength = 0.40f;
    arena_style.ambient_intensity = 0.40f;
    arena_style.ambient_color = (Hyr3DVec3){0.40f, 0.34f, 0.27f};
    arena_style.diffuse_strength = 0.76f;

    rw_visual_render_style_default(&hero_style);
    hero_style.camera_position = camera.position;
    hero_style.ambient_strength = 0.48f;
    hero_style.ambient_intensity = 0.48f;
    hero_style.ambient_color = (Hyr3DVec3){0.46f, 0.39f, 0.31f};
    hero_style.diffuse_strength = 0.82f;
    hero_style.tint_argb = UINT32_C(0xFFF2E8D8);

    rw_visual_render_style_default(&boss_style);
    boss_style.camera_position = camera.position;
    boss_style.ambient_strength = 0.34f;
    boss_style.ambient_intensity = 0.34f;
    boss_style.ambient_color = (Hyr3DVec3){0.27f, 0.34f, 0.43f};
    boss_style.diffuse_strength = 0.90f;
    switch ((RwPhase)duel->phase) {
    case RW_PHASE_EXAMINATION: boss_style.tint_argb = UINT32_C(0xFFE5E8EC); break;
    case RW_PHASE_FRACTURE: boss_style.tint_argb = UINT32_C(0xFFB3C4D4); break;
    case RW_PHASE_LAST_WARDEN: boss_style.tint_argb = UINT32_C(0xFFFFC7A2); break;
    default: boss_style.tint_argb = UINT32_C(0xFFFFFFFF); break;
    }
    if ((RwRoomId)room == RW_ROOM_DROWNED_GALLERY)
        arena_style.tint_argb = UINT32_C(0xFFB8D0D7);
    else if ((RwRoomId)room == RW_ROOM_ASH_ORCHARD)
        arena_style.tint_argb = UINT32_C(0xFFD7B3A0);
    else
        arena_style.tint_argb = UINT32_C(0xFFE2D5C2);

    if (rw_hyr_render_mesh(assets->arena, arena_world, view_projection, target,
            &arena_style, &stats) != RW_VISUAL_OK) return 0;
    if (rw_hyr_render_mesh(assets->hero, hero_world, view_projection, target,
            &hero_style, &stats) != RW_VISUAL_OK) return 0;
    if (rw_hyr_render_mesh(assets->warden, boss_world, view_projection, target,
            &boss_style, &stats) != RW_VISUAL_OK) return 0;
    return 1;
}

/* Static title/hub/ending tableau: reuse the authored PBR meshes without
 * creating or mutating campaign/combat state. */
static int render_authored_tableau(
    Hyr3DTarget target,
    uint8_t room,
    const RwWorldVisualAssets *assets)
{
    RwState tableau;
    uint8_t visual_room = RW_ROOM_BELLFOUNDRY;

    if (!rw_world_visual_assets_ready(assets)) return 0;
    if (room == RW_WORLD_ENDING_SCREEN) {
        visual_room = RW_ROOM_LAST_GATE;
    } else if (room == RW_WORLD_HOME_HUB) {
        visual_room = RW_ROOM_ASH_ORCHARD;
    }
    if (rw_init(&tableau, NULL) != RW_OK) return 0;

    tableau.phase = room == RW_WORLD_ENDING_SCREEN
        ? RW_PHASE_LAST_WARDEN
        : (room == RW_WORLD_HOME_HUB
            ? RW_PHASE_FRACTURE
            : RW_PHASE_EXAMINATION);

    return render_authored_duel(target, visual_room, &tableau, assets);
}

RwWorldRenderStatus rw_hyr_world_render_with_assets(Hyr3DTarget target,uint8_t room,const RwState *duel,uint64_t tick,const RwArtCatalog *art,const RwWorldVisualAssets *visual_assets,RwWorldRenderState *state)
{
 HyrRenderSurface surface;Hyr2DRect full;const RwPalette *palette;size_t count;uint32_t frame,palette_index=0u;
 int menu=room==RW_WORLD_MAIN_MENU,ending=room==RW_WORLD_ENDING_SCREEN,hub=room==RW_WORLD_HOME_HUB,combat=room<RW_CAMPAIGN_ROOM_COUNT;
 int art_ready=rw_art_catalog_is_complete(art);
 if(!target_valid(target)||state==NULL||(!menu&&!ending&&!hub&&!combat)||((menu||ending||hub)&&duel!=NULL)||(combat&&duel==NULL)||(duel!=NULL&&rw_validate_state(duel)!=RW_OK))return RW_WORLD_RENDER_INVALID_ARGUMENT;
 if(combat)palette_index=(uint32_t)room+1u;palette=&kPalettes[palette_index];
 if(!advance_accent(state,room,tick,&frame))return RW_WORLD_RENDER_ENGINE_ERROR;
 surface=(HyrRenderSurface){target.color_argb,target.color_bytes,target.width,target.height,target.pitch_pixels};
 full=(Hyr2DRect){0,0,(int32_t)target.width,(int32_t)target.height};
 if(art_ready!=0){if(!blit_art(surface,art,bg_id(room),full))return RW_WORLD_RENDER_ENGINE_ERROR;}
 else if(hyr2d_fill_gradient_v(surface,full,palette->sky_top,palette->sky_bottom)!=HYR_RENDER_OK)return RW_WORLD_RENDER_ENGINE_ERROR;
 count=(size_t)target.pitch_pixels*target.height;memset(target.depth24,0,count*sizeof(uint32_t));
 if(art_ready!=0){
  if(combat){
   if(rw_world_visual_assets_ready(visual_assets)!=0){
    if(!render_authored_duel(target,room,duel,visual_assets))return RW_WORLD_RENDER_ENGINE_ERROR;
   }else if(!draw_character(target,duel,0,room)||!draw_character(target,duel,1,room))return RW_WORLD_RENDER_ENGINE_ERROR;
   if(!combat_portraits(surface,art,room)||!combat_hud(surface,duel))return RW_WORLD_RENDER_ENGINE_ERROR;
  }
  else if(hub){if(!hub_portraits(surface,art))return RW_WORLD_RENDER_ENGINE_ERROR;}
  else if(ending){int32_t sz=(int32_t)surface.height/4,y=(int32_t)surface.height-sz-8;if(!portrait(surface,art,RW_ART_OATHBOUND_DUELIST,8,y,sz)||!portrait(surface,art,RW_ART_HEARTH_CREST_MESSENGER,(int32_t)surface.width-sz-8,y,sz))return RW_WORLD_RENDER_ENGINE_ERROR;}
  return RW_WORLD_RENDER_OK;
 }
 if(rw_world_visual_assets_ready(visual_assets)!=0){
  if(combat){
   if(!render_authored_duel(target,room,duel,visual_assets))return RW_WORLD_RENDER_ENGINE_ERROR;
   return RW_WORLD_RENDER_OK;
  }
  if(menu||hub||ending){
   if(!render_authored_tableau(target,room,visual_assets))return RW_WORLD_RENDER_ENGINE_ERROR;
   return RW_WORLD_RENDER_OK;
  }
 }
 if(!draw_box(target,0,-0.25f,0,7,0.25f,5.2f,palette->floor,0.92f,0)||!draw_box(target,0,3.1f,-5,7,3.1f,0.25f,palette->wall,0.9f,0)||
    !draw_box(target,-7,2.6f,0,0.25f,2.6f,5,palette->wall,0.9f,0)||!draw_box(target,7,2.6f,0,0.25f,2.6f,5,palette->wall,0.9f,0)||
    !draw_arch(target,palette))return RW_WORLD_RENDER_ENGINE_ERROR;
 if(hub){if(!draw_hub(target,palette,frame))return RW_WORLD_RENDER_ENGINE_ERROR;}
 else if(combat&&!draw_room_props(target,room,palette,frame))return RW_WORLD_RENDER_ENGINE_ERROR;
 if(combat&&!draw_character(target,duel,0,room))return RW_WORLD_RENDER_ENGINE_ERROR;
 if(combat&&!draw_character(target,duel,1,room))return RW_WORLD_RENDER_ENGINE_ERROR;
 return RW_WORLD_RENDER_OK;
}

RwWorldRenderStatus rw_hyr_world_render(Hyr3DTarget target,uint8_t room,const RwState *duel,uint64_t tick,const RwArtCatalog *art,RwWorldRenderState *state)
{
    return rw_hyr_world_render_with_assets(target,room,duel,tick,art,NULL,state);
}
