#include "gui_chrome.h"
enum { DESKTOP_WIDTH=640, DESKTOP_HEIGHT=400, WINDOW_X=160, WINDOW_Y=32, WINDOW_WIDTH=472, WINDOW_HEIGHT=304, TITLE_HEIGHT=48, TASKBAR_Y=368 };
static uint32_t rgb(asteros_renderer_t *r,uint8_t red,uint8_t green,uint8_t blue){return asteros_renderer_pack_rgb(r,red,green,blue);}
static void panel(asteros_renderer_t *r,int32_t x,int32_t y,uint32_t w,uint32_t h,uint32_t face,uint32_t light,uint32_t dark){
 asteros_renderer_fill_rect(r,x,y,w,h,face);
 asteros_renderer_fill_rect(r,x,y,w,2u,light);
 asteros_renderer_fill_rect(r,x,y+(int32_t)h-2,w,2u,dark);
 asteros_renderer_fill_rect(r,x,y,2u,h,light);
 asteros_renderer_fill_rect(r,x+(int32_t)w-2,y,2u,h,dark);
}
static void button(asteros_renderer_t *r,int32_t x,int32_t y,uint32_t w,const char *label,uint8_t selected){
 uint32_t face=rgb(r,selected?48u:190u,selected?83u:198u,selected?145u:211u);
 panel(r,x,y,w,24u,face,rgb(r,245u,248u,252u),rgb(r,73u,88u,108u));
 if(label)(void)asteros_renderer_draw_text(r,x+7,y+8,label,12u,rgb(r,20u,31u,48u));
}

static void desktop_icon(asteros_renderer_t *r,int32_t x,int32_t y,
                         uint8_t kind,const char *label) {
 uint32_t ink=rgb(r,239u,246u,255u);
 uint32_t blue=rgb(r,58u,139u,211u);
 uint32_t pale=rgb(r,219u,231u,243u);
 uint32_t gold=rgb(r,244u,190u,65u);
 uint32_t dark=rgb(r,28u,43u,61u);
 uint32_t accent=rgb(r,75u,190u,160u);
 panel(r,x,y,64u,80u,rgb(r,49u,70u,94u),
       rgb(r,106u,133u,160u),rgb(r,22u,35u,51u));
 if(kind==0u) {
  asteros_renderer_fill_rect(r,x+13,y+11,38u,27u,dark);
  asteros_renderer_fill_rect(r,x+16,y+14,32u,20u,blue);
  asteros_renderer_fill_rect(r,x+19,y+17,12u,2u,pale);
  asteros_renderer_fill_rect(r,x+19,y+22,22u,2u,pale);
  asteros_renderer_fill_rect(r,x+29,y+38,7u,5u,pale);
  asteros_renderer_fill_rect(r,x+23,y+43,19u,3u,pale);
 } else if(kind==1u) {
  asteros_renderer_fill_rect(r,x+12,y+17,19u,7u,gold);
  asteros_renderer_fill_rect(r,x+11,y+22,42u,25u,gold);
  asteros_renderer_fill_rect(r,x+14,y+25,36u,17u,
                             rgb(r,255u,218u,112u));
  asteros_renderer_fill_rect(r,x+17,y+29,25u,2u,
                             rgb(r,196u,133u,39u));
 } else if(kind==2u) {
  asteros_renderer_fill_rect(r,x+12,y+12,18u,17u,blue);
  asteros_renderer_fill_rect(r,x+34,y+12,18u,17u,
                             rgb(r,91u,177u,119u));
  asteros_renderer_fill_rect(r,x+12,y+33,18u,17u,
                             rgb(r,194u,113u,72u));
  asteros_renderer_fill_rect(r,x+34,y+33,18u,17u,
                             rgb(r,151u,126u,203u));
  asteros_renderer_fill_rect(r,x+15,y+16,12u,2u,pale);
  asteros_renderer_fill_rect(r,x+37,y+16,12u,2u,pale);
  asteros_renderer_fill_rect(r,x+15,y+37,12u,2u,pale);
  asteros_renderer_fill_rect(r,x+37,y+37,12u,2u,pale);
 } else if(kind==3u) {
  asteros_renderer_fill_rect(r,x+18,y+18,28u,29u,pale);
  asteros_renderer_fill_rect(r,x+15,y+14,34u,5u,
                             rgb(r,164u,181u,198u));
  asteros_renderer_fill_rect(r,x+22,y+23,3u,19u,
                             rgb(r,137u,157u,178u));
  asteros_renderer_fill_rect(r,x+30,y+23,3u,19u,
                             rgb(r,137u,157u,178u));
  asteros_renderer_fill_rect(r,x+38,y+23,3u,19u,
                             rgb(r,137u,157u,178u));
  asteros_renderer_fill_rect(r,x+26,y+10,12u,3u,accent);
 } else {
  asteros_renderer_fill_rect(r,x+18,y+10,29u,40u,pale);
  asteros_renderer_fill_rect(r,x+23,y+17,18u,3u,blue);
  asteros_renderer_fill_rect(r,x+23,y+25,18u,2u,
                             rgb(r,118u,139u,160u));
  asteros_renderer_fill_rect(r,x+23,y+31,14u,2u,
                             rgb(r,118u,139u,160u));
  asteros_renderer_fill_rect(r,x+23,y+39,5u,3u,accent);
  asteros_renderer_fill_rect(r,x+34,y+39,7u,3u,accent);
 }
 if(label)(void)asteros_renderer_draw_text(r,x+5,y+64,label,9u,ink);
}
static void desktop_icons(asteros_renderer_t *r,int32_t x,int32_t y) {
 static const char *const labels[5]={"Computer","Documents","Programs","Recycle","IDE"};
 static const int16_t positions[5]={184,264,344,424,504};
 uint8_t i;
 for(i=0u;i<5u;i++)desktop_icon(r,x+positions[i],y+104,i,labels[i]);
}

void asteros_gui_chrome_draw(asteros_renderer_t *r,uint16_t ox,uint16_t oy,int8_t active,const char *title,uint8_t show_icons){
 static const char *const labels[6]={"Terminal","Files","Programs","About","Settings","IDE"};
 static const int16_t positions[6]={96,176,232,312,368,448};
 static const uint16_t widths[6]={64u,48u,72u,48u,72u,48u};
 uint32_t navy,edge,title_color,white,i; int32_t x=ox,y=oy;
 if(!r||!r->pixels||!title||r->width<(uint32_t)ox+DESKTOP_WIDTH||r->height<(uint32_t)oy+DESKTOP_HEIGHT)return;
 navy=rgb(r,24u,39u,62u); edge=rgb(r,89u,111u,139u); title_color=rgb(r,42u,91u,151u); white=rgb(r,255u,255u,255u);
 if(show_icons&&active<0)desktop_icons(r,x,y);
 if(active>=0&&active<6){
  asteros_renderer_fill_rect(r,x+WINDOW_X,y+WINDOW_Y,WINDOW_WIDTH,TITLE_HEIGHT,title_color);
  asteros_renderer_fill_rect(r,x+WINDOW_X,y+WINDOW_Y,WINDOW_WIDTH,2u,white);
  asteros_renderer_fill_rect(r,x+WINDOW_X,y+WINDOW_Y,2u,WINDOW_HEIGHT,white);
  asteros_renderer_fill_rect(r,x+WINDOW_X+WINDOW_WIDTH-2,y+WINDOW_Y,2u,WINDOW_HEIGHT,edge);
  asteros_renderer_fill_rect(r,x+WINDOW_X,y+WINDOW_Y+WINDOW_HEIGHT-2,WINDOW_WIDTH,2u,edge);
  if(title[0])(void)asteros_renderer_draw_text(r,x+WINDOW_X+12,y+WINDOW_Y+20,title,40u,white);
  button(r,x+WINDOW_X+WINDOW_WIDTH-27,y+WINDOW_Y+12,20u,"X",0u);
 }
 asteros_renderer_fill_rect(r,x,y+TASKBAR_Y,DESKTOP_WIDTH,32u,navy);
 asteros_renderer_fill_rect(r,x,y+TASKBAR_Y,DESKTOP_WIDTH,2u,white);
 button(r,x+8,y+TASKBAR_Y+4,72u,"Start",1u);
 for(i=0u;i<6u;i++)button(r,x+positions[i],y+TASKBAR_Y+4,widths[i],labels[i],(uint8_t)(active==(int8_t)i));
 (void)asteros_renderer_draw_text(r,x+536,y+TASKBAR_Y+12,"ASTEROS",8u,rgb(r,219u,231u,245u));
}
int8_t asteros_gui_chrome_hit_test(int16_t x,int16_t y,int8_t active,uint8_t show_icons){
 if(show_icons&&active<0&&y>=104&&y<184){
  if(x>=184&&x<248)return 1;
  if(x>=264&&x<328)return 1;
  if(x>=344&&x<408)return 2;
  if(x>=424&&x<488)return 1;
  if(x>=504&&x<568)return 5;
 }
 if(active>=0&&active<6&&x>=608&&x<632&&y>=44&&y<68)return ASTEROS_GUI_CHROME_HIT_CLOSE;
 if(y>=368&&y<400){
  if(x>=8&&x<80)return ASTEROS_GUI_CHROME_HIT_START;
  if(x>=96&&x<160)return 0;
  if(x>=176&&x<224)return 1;
  if(x>=232&&x<304)return 2;
  if(x>=312&&x<360)return 3;
  if(x>=368&&x<440)return 4;
  if(x>=448&&x<496)return 5;
 }
 return ASTEROS_GUI_CHROME_HIT_NONE;
}

static uint32_t pointer_saved[17u*23u];
static uint8_t pointer_saved_valid[17u*23u];
static volatile uint8_t *pointer_surface;
static uint32_t pointer_pitch;
static int16_t pointer_origin_x,pointer_origin_y;
static uint8_t pointer_active;
void asteros_gui_pointer_erase(asteros_renderer_t *r) {
 uint8_t row,column;
 if(!pointer_active)return;
 if(r&&r->pixels==pointer_surface&&r->pitch==pointer_pitch) {
  for(row=0u;row<23u;row++)for(column=0u;column<17u;column++) {
   uint16_t i=(uint16_t)row*17u+column;
   if(pointer_saved_valid[i])
    asteros_renderer_put_pixel(r,pointer_origin_x+column,
        pointer_origin_y+row,pointer_saved[i]);
  }
 }
 pointer_active=0u;
}
static void pointer_capture(asteros_renderer_t *r,int16_t x,int16_t y) {
 uint8_t row,column;
 pointer_origin_x=(int16_t)(x-6);pointer_origin_y=(int16_t)(y-6);
 pointer_surface=r->pixels;pointer_pitch=r->pitch;
 for(row=0u;row<23u;row++)for(column=0u;column<17u;column++) {
  int32_t px=(int32_t)pointer_origin_x+column;
  int32_t py=(int32_t)pointer_origin_y+row;
  uint16_t i=(uint16_t)row*17u+column;
  pointer_saved_valid[i]=(uint8_t)(px>=0&&py>=0&&
      (uint32_t)px<r->width&&(uint32_t)py<r->height);
  if(pointer_saved_valid[i]) {
   uint32_t offset=(uint32_t)py*r->pitch+(uint32_t)px*4u;
   pointer_saved[i]=(uint32_t)r->pixels[offset]|
       ((uint32_t)r->pixels[offset+1u]<<8)|
       ((uint32_t)r->pixels[offset+2u]<<16)|
       ((uint32_t)r->pixels[offset+3u]<<24);
  }
 }
 pointer_active=1u;
}
void asteros_gui_pointer_draw(asteros_renderer_t *r,int16_t x,int16_t y,
                              uint8_t shape,uint8_t color) {
 static const uint8_t inks[5][3]={{255u,255u,255u},{255u,220u,40u},
  {40u,235u,255u},{255u,72u,72u},{255u,96u,230u}};
 uint32_t ink,outline;
 if(!r||!r->pixels||shape>3u||color>4u)return;
 /* Reject malformed requests before erasing the current pointer. A bad
    settings value must not make a valid, visible pointer disappear. */
 asteros_gui_pointer_erase(r);
 pointer_capture(r,x,y);
 ink=rgb(r,inks[color][0],inks[color][1],inks[color][2]);
 outline=rgb(r,18u,27u,39u);
 /* A dark one-pixel outline keeps the pointer visible on both bright and
    dark desktop surfaces. All primitives are clipped by the shared renderer. */
 if(shape==3u) {
  (void)asteros_renderer_draw_line(r,x,y,x,y+13,outline);
  (void)asteros_renderer_draw_line(r,x,y,x+9,y+9,outline);
  (void)asteros_renderer_draw_line(r,x+9,y+9,x+5,y+10,outline);
  (void)asteros_renderer_draw_line(r,x+5,y+10,x+8,y+15,outline);
  (void)asteros_renderer_draw_line(r,x+8,y+15,x+5,y+16,outline);
  (void)asteros_renderer_draw_line(r,x+5,y+16,x+2,y+11,outline);
  (void)asteros_renderer_draw_line(r,x+2,y+11,x,y+13,outline);
  (void)asteros_renderer_draw_line(r,x,y,x,y+13,ink);
  (void)asteros_renderer_draw_line(r,x+1,y+2,x+7,y+9,ink);
  (void)asteros_renderer_draw_line(r,x+7,y+9,x+4,y+9,ink);
  (void)asteros_renderer_draw_line(r,x+4,y+9,x+6,y+14,ink);
  return;
 }
 if(shape==1u||shape==0u) {
  asteros_renderer_fill_rect(r,x-1,y-5,3u,11u,outline);
  asteros_renderer_fill_rect(r,x-5,y-1,11u,3u,outline);
  asteros_renderer_fill_rect(r,x,y-4,1u,9u,ink);
  asteros_renderer_fill_rect(r,x-4,y,9u,1u,ink);
 }
 if(shape==2u||shape==0u) {
  (void)asteros_renderer_draw_line(r,x-5,y-5,x+5,y+5,outline);
  (void)asteros_renderer_draw_line(r,x-5,y+5,x+5,y-5,outline);
  (void)asteros_renderer_draw_line(r,x-4,y-4,x+4,y+4,ink);
  (void)asteros_renderer_draw_line(r,x-4,y+4,x+4,y-4,ink);
 }
 if(shape==0u) {
  asteros_renderer_fill_rect(r,x-1,y-1,3u,3u,ink);
 }
}
