#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include "gui_chrome.h"
#define WIDTH 640u
#define HEIGHT 400u
#define PITCH (WIDTH*4u+16u)
#define BYTES (PITCH*HEIGHT)
static uint8_t pixels[BYTES];
static asteros_framebuffer_info_t make_info(void){
 asteros_framebuffer_info_t v;
 v.address=0x100000u;v.pitch=PITCH;v.width=WIDTH;v.height=HEIGHT;v.byte_length=BYTES;
 v.bits_per_pixel=32u;v.bytes_per_pixel=4u;v.red_position=16u;v.red_mask_size=8u;
 v.green_position=8u;v.green_mask_size=8u;v.blue_position=0u;v.blue_mask_size=8u;return v;
}
static uint32_t pixel(uint32_t x,uint32_t y){uint32_t o=y*PITCH+x*4u;return (uint32_t)pixels[o]|((uint32_t)pixels[o+1u]<<8)|((uint32_t)pixels[o+2u]<<16)|((uint32_t)pixels[o+3u]<<24);}
static void test_draw(void){
 asteros_framebuffer_info_t info=make_info();asteros_renderer_t renderer;uint32_t i;
 for(i=0;i<BYTES;i++)pixels[i]=0xA5u;
 assert(asteros_renderer_init(&renderer,&info,pixels)==ASTEROS_RENDERER_OK);
 asteros_gui_chrome_draw(&renderer,0u,0u,5,"IDE",0u);
 assert(pixel(170u,35u)!=0xA5A5A5A5u);
 assert(pixel(170u,90u)==0xA5A5A5A5u);
 assert(pixel(10u,370u)!=0xA5A5A5A5u);
 assert(pixel(639u,399u)!=0xA5A5A5A5u);
 for(i=WIDTH*4u;i<PITCH;i++)assert(pixels[(HEIGHT-1u)*PITCH+i]==0xA5u);
}
static void test_pixel_pointer_shapes_and_clipping(void){
 asteros_framebuffer_info_t info=make_info();asteros_renderer_t renderer;uint32_t i;
 assert(asteros_renderer_init(&renderer,&info,pixels)==ASTEROS_RENDERER_OK);
 for(i=0;i<BYTES;i++)pixels[i]=0xA5u;
 asteros_gui_pointer_draw(&renderer,100,100,3u,0u);
 assert(pixel(100u,100u)!=0xA5A5A5A5u);
 assert(pixel(108u,115u)!=0xA5A5A5A5u);
 asteros_gui_pointer_erase(&renderer);
 assert(pixel(100u,100u)==0xA5A5A5A5u);
 assert(pixel(108u,115u)==0xA5A5A5A5u);
 for(i=0;i<BYTES;i++)pixels[i]=0xA5u;
 asteros_gui_pointer_draw(&renderer,100,100,1u,1u);
 assert(pixel(100u,96u)!=0xA5A5A5A5u);
 assert(pixel(96u,100u)!=0xA5A5A5A5u);
 for(i=0;i<BYTES;i++)pixels[i]=0xA5u;
 asteros_gui_pointer_draw(&renderer,0,0,0u,2u);
 assert(pixel(0u,0u)!=0xA5A5A5A5u);
 for(i=0;i<BYTES;i++)pixels[i]=0xA5u;
 asteros_gui_pointer_draw(&renderer,100,100,3u,0u);
 assert(pixel(100u,100u)!=0xA5A5A5A5u);
 asteros_gui_pointer_draw(&renderer,100,100,4u,0u);
 /* Invalid shape must leave the already visible pointer intact. */
 assert(pixel(100u,100u)!=0xA5A5A5A5u);
 asteros_gui_pointer_erase(&renderer);
 assert(pixel(100u,100u)==0xA5A5A5A5u);
 for(i=WIDTH*4u;i<PITCH;i++)assert(pixels[(HEIGHT-1u)*PITCH+i]==0xA5u);
}
static void test_hits(void){
 assert(asteros_gui_chrome_hit_test(10,380,-1,0u)==ASTEROS_GUI_CHROME_HIT_START);
 assert(asteros_gui_chrome_hit_test(110,380,-1,0u)==0);
 assert(asteros_gui_chrome_hit_test(185,380,-1,0u)==1);
 assert(asteros_gui_chrome_hit_test(250,380,-1,0u)==2);
 assert(asteros_gui_chrome_hit_test(330,380,-1,0u)==3);
 assert(asteros_gui_chrome_hit_test(390,380,-1,0u)==4);
 assert(asteros_gui_chrome_hit_test(460,380,-1,0u)==5);
 assert(asteros_gui_chrome_hit_test(620,52,5,0u)==ASTEROS_GUI_CHROME_HIT_CLOSE);
 assert(asteros_gui_chrome_hit_test(620,52,-1,0u)==ASTEROS_GUI_CHROME_HIT_NONE);
 assert(asteros_gui_chrome_hit_test(200,200,5,0u)==ASTEROS_GUI_CHROME_HIT_NONE);
 assert(asteros_gui_chrome_hit_test(-1,380,-1,0u)==ASTEROS_GUI_CHROME_HIT_NONE);
}

static void test_desktop_icons_draw_only_when_desktop_is_visible(void){
 asteros_framebuffer_info_t info=make_info();asteros_renderer_t renderer;uint32_t i;
 for(i=0;i<BYTES;i++)pixels[i]=0xA5u;
 assert(asteros_renderer_init(&renderer,&info,pixels)==ASTEROS_RENDERER_OK);
 asteros_gui_chrome_draw(&renderer,0u,0u,-1,"AsterOS Desktop",1u);
 assert(pixel(190u,115u)!=0xA5A5A5A5u);
 assert(pixel(200u,150u)!=0xA5A5A5A5u);
 assert(pixel(250u,120u)==0xA5A5A5A5u);
 for(i=0;i<BYTES;i++)pixels[i]=0xA5u;
 asteros_gui_chrome_draw(&renderer,0u,0u,-1,"AsterOS Desktop",0u);
 assert(pixel(190u,115u)==0xA5A5A5A5u);
}
static void test_desktop_icon_pixel_hit_testing(void){
 assert(asteros_gui_chrome_hit_test(216,140,-1,1u)==1);
 assert(asteros_gui_chrome_hit_test(296,140,-1,1u)==1);
 assert(asteros_gui_chrome_hit_test(376,140,-1,1u)==2);
 assert(asteros_gui_chrome_hit_test(456,140,-1,1u)==1);
 assert(asteros_gui_chrome_hit_test(536,140,-1,1u)==5);
 assert(asteros_gui_chrome_hit_test(183,140,-1,1u)==ASTEROS_GUI_CHROME_HIT_NONE);
 assert(asteros_gui_chrome_hit_test(216,184,-1,1u)==ASTEROS_GUI_CHROME_HIT_NONE);
 assert(asteros_gui_chrome_hit_test(216,140,0,1u)==ASTEROS_GUI_CHROME_HIT_NONE);
 assert(asteros_gui_chrome_hit_test(216,140,-1,0u)==ASTEROS_GUI_CHROME_HIT_NONE);
}

int main(void){test_draw();test_pixel_pointer_shapes_and_clipping();test_hits();test_desktop_icons_draw_only_when_desktop_is_visible();test_desktop_icon_pixel_hit_testing();puts("pixel-native GUI chrome tests passed");return 0;}
