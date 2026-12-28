#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "op1_plugin.h"
int host_slot;
volatile uint32_t tan_plucks,tan_frames,tan_note_serial[6],tan_voice_frame[6];
volatile int16_t tan_controls[4],tan_voice_level[6];
static int width=320;
static uint16_t pixels[400*256],*buf=pixels;
static int16_t knobs[4]={25000,25000,13000,32767};
void op1_synth_knobs_live(int a,int16_t*p){memcpy(p,knobs,sizeof knobs);}
void*op1_raster(void){return &buf;}
int op1_panel_rows(const void*p){return width;}
int op1_raster_live(const void*p){return 1;}
void op1_screen_hash(void*p,uint32_t h){}
#include "../shanti/kolam.c"
int main(int argc,char**argv){
 screen_init(0);tan_voice_level[0]=32767;
 for(int j=0;j<3;j++){
 width=(int[]){320,376,400}[j];
 for(int f=0;f<96;f++){
 memset(buf,0,sizeof pixels);
 if(!j&&!f&&argc>1){
 FILE*a=fopen(argv[1],"rb");assert(a);
 for(int y=-2;y<158;y++)for(int x=0;x<320;x++){
 int r=getc(a),g=getc(a),b=getc(a);assert(b>=0);
 if(y>=0&&y<156)pixels[(319-x)*256+y]=(r>>3<<11)|(g>>2<<5)|(b>>3);}
 fclose(a);}
 if(f==80)knobs[3]=0;
 if(f==81)knobs[3]=32767;
 screen_update(0,56);
 if(f==79){assert(has_history>0);assert(cache_count>0);}
 if(f==80)assert(!has_history);
 for(int x=0;x<width;x++)for(int y=panel_height;y<256;y++)assert(!pixels[x*256+y]);
 if(!j&&f<80&&argc>1)for(int y=0;y<160;y++)for(int x=0;x<320;x++){
 int c=(y<2||y>=158)?0:pixels[(319-x)*256+y-2];
 putchar(c>>11<<3);putchar((c>>5&63)<<2);putchar((c&31)<<3);}
 }}
 return 0;
}
