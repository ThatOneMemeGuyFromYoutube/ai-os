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
void asteros_gui_chrome_draw(asteros_renderer_t *r,uint16_t ox,uint16_t oy,int8_t active,const char *title){
 static const char *const labels[6]={"Terminal","Files","Programs","About","Settings","IDE"};
 static const int16_t positions[6]={96,176,232,312,368,448};
 static const uint16_t widths[6]={64u,48u,72u,48u,72u,48u};
 uint32_t navy,edge,title_color,white,i; int32_t x=ox,y=oy;
 if(!r||!r->pixels||!title||r->width<(uint32_t)ox+DESKTOP_WIDTH||r->height<(uint32_t)oy+DESKTOP_HEIGHT)return;
 navy=rgb(r,24u,39u,62u); edge=rgb(r,89u,111u,139u); title_color=rgb(r,42u,91u,151u); white=rgb(r,255u,255u,255u);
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
int8_t asteros_gui_chrome_hit_test(int16_t x,int16_t y,int8_t active){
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
