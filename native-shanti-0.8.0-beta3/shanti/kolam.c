/* Native stock lettering and vector UI; original procedural kolam topology.
 * Curves rasterise ON CHANGE at the actual device grid, never by enlarging a bitmap.
 * Shanti audio keeps six independent voices and the native T2 envelope. */
#include "tanpura.h"
#include "sine.h"
#include "native_ui.h"
#include "om.h"
#define MAX_NATIVE (400*200)
#define MAX_CACHE 21000
#define MAX_VALUE_CACHE 4096
static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
#include "geometry.h"
/* Finish painting the mask before capturing any pixels. Column boundaries
 * replace per-pixel 32-bit addresses. The value boxes fit in the left 128
 * columns, so their absolute screen coordinates fit in two bytes. */
typedef struct {
 uint16_t ink[MAX_CACHE], xy[MAX_VALUE_CACHE], value[MAX_VALUE_CACHE];
 uint8_t row[MAX_CACHE];
} PixelStore;
_Static_assert(sizeof(PixelStore)<=MAX_NATIVE,"cache exceeds mask");
static union { uint8_t mask[MAX_NATIVE]; PixelStore pixels; } layer;
#define coverage layer.mask
static uint16_t ends[400];
static int rebuild;
static unsigned value_count;
/* All 256 subpixel phases use at most nine taps on the three panels. */
static uint8_t brush_n[256],brush_v[256][9];
static int16_t brush_at[256][9],om_sx[400],om_sy[200];
static uint32_t column_at[400];
static uint16_t gray[256],blue[256],green[256],redpal[256];

static unsigned cache_count,geometry_builds,cache_builds,device_writes,record_skips;
static int panel_width=400,panel_height=198,scale=1280,xoff=0,yoff=0,map_width,map_height,last_id=-1,last_value=-1,last_red=-1;
static int screen_booted,clock_ms,optical_env,ui_number=-1,flow_last,grains_visible,current_shape,value_dirty=1;
static uint32_t gui_remainder,optical_serial[6];static int note_started[6];
static void *static_node,*live_node;static uint8_t *flame_rgba;
static int tilt_wind,tilt_rise;
#if defined(__bfin__) && !defined(RIT_RENDER_HOST)
/* R246's read-only ADXL345 sample, also used by Hundekraft's Aether.
 * X is positive with the left end up; Y is negative with the front edge up.
 * 16384 counts/g. Smoke drifts toward the raised side of the instrument. */
static const volatile int16_t *const motion_sample=(const volatile int16_t *)0xff801054u;
#else
static int16_t motion_sample[2];
#endif
static uint16_t tint(uint16_t c,int v){return (uint16_t)((((c>>11)*v/255)<<11)|((((c>>5)&63)*v/255)<<5)|((c&31)*v/255));}
static int pxq(int q){return q*scale/1024+xoff;}
static int pyq(int q){return q*scale/1024+yoff;}
static int source_x(int q){return (q-xoff)*1024/scale;}
static int source_y(int q){return (q-yoff)*1024/scale;}

static void set_panel(int width){
 panel_width=width;panel_height=width==320?156:width==400?198:188;scale=width==400?1280:width==376?1203:1024;xoff=width==376?16:0;yoff=(panel_height*256-160*scale/4)/2;
 rt_identity[6]=0;rt_identity[7]=yoff*4096/scale;
#if RIT_NATIVE_UI
 if(static_node)op1_node_set_transform(static_node,rt_identity);if(live_node)op1_node_set_transform(live_node,rt_identity);
#endif
 int radius=scale*211/1024;
 for(int fy=0;fy<16;fy++)for(int fx=0;fx<16;fx++){
  int phase=fy*16+fx,n=0;
  for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){
   int vx=tabs(fx*16-(dx*256+128)),vy=tabs(fy*16-(dy*256+128));
   int v=tclamp(radius+128-max(vx,vy)-min(vx,vy)*3/8,0,255);
   if(v){brush_at[phase][n]=(int16_t)(dy*panel_width+dx);brush_v[phase][n++]=(uint8_t)v;}
  }brush_n[phase]=(uint8_t)n;
 }
 for(int x=0;x<width;x++){int q=source_x(x*256+128);om_sx[x]=(int16_t)((q-249*256)*128/44);column_at[x]=(unsigned)(width-1-x)*256u;}
 for(int y=0;y<panel_height;y++){int q=source_y(y*256+128);om_sy[y]=(int16_t)((q-60*256)*12800/4211);}
}
static void dab(int x,int y,int radius){
 (void)radius;int xx=x>>8,yy=y>>8,phase=((y>>4)&15)*16+((x>>4)&15),at=yy*panel_width+xx;
 const int16_t*offset=brush_at[phase];const uint8_t*value=brush_v[phase];
 if(xx>=2&&xx<panel_width-2&&yy>=2&&yy<panel_height-2){for(int i=0;i<brush_n[phase];i++){int k=at+offset[i],v=value[i];if(v>coverage[k])coverage[k]=(uint8_t)v;}}
 else for(int i=0;i<brush_n[phase];i++){int k=at+offset[i];if(k>=0&&k<panel_width*panel_height&&value[i]>coverage[k])coverage[k]=value[i];}
}
static void line(int x,int y,int xx,int yy,int radius){
 int dx=xx-x,dy=yy-y,n=max(tabs(dx),tabs(dy))/128+1;
 int qx=dx/n,qy=dy/n,rx=tabs(dx%n),ry=tabs(dy%n),ex=0,ey=0,sx=dx<0?-1:1,sy=dy<0?-1:1;
 for(int i=0;i<=n;i++){dab(x,y,radius);x+=qx;y+=qy;ex+=rx;ey+=ry;if(ex>=n){x+=sx;ex-=n;}if(ey>=n){y+=sy;ey-=n;}}
}
static int lerp(int a,int b,int t){return a+((b-a)*t>>10);}
static void draw_curve(const Span*s){
 int x=pxq(s->ax),y=pyq(s->ay),n=s->curve?12:1,radius=scale*211/1024;
 for(int i=1;i<=n;i++){int t=i*1024/n,xx,yy;
  if(s->curve){int a=lerp(s->ax,s->bx,t),b=lerp(s->bx,s->cx,t),c=lerp(s->cx,s->dx,t);xx=lerp(lerp(a,b,t),lerp(b,c,t),t);
   a=lerp(s->ay,s->by,t);b=lerp(s->by,s->cy,t);c=lerp(s->cy,s->dy,t);yy=lerp(lerp(a,b,t),lerp(b,c,t),t);
  }else{xx=s->dx;yy=s->dy;}xx=pxq(xx);yy=pyq(yy);line(x,y,xx,yy,radius);x=xx;y=yy;
 }
}
static void paint_disk(uint16_t*p,int x,int y,int radius,const uint16_t*pal){
 int xx=x>>8,yy=y>>8,r=(radius+255)/256+1;
 for(int dy=-r;dy<=r;dy++)for(int dx=-r;dx<=r;dx++){int a=xx+dx,b=yy+dy;if(a<0||a>=panel_width||b<0||b>=panel_height)continue;
  int vx=tabs(x-(a*256+128)),vy=tabs(y-(b*256+128)),d=max(vx,vy)+min(vx,vy)*3/8;
  int v=tclamp(radius+128-d,0,255);if(v)p[(panel_width-1-a)*256+b]=pal[v];
 }
}
static int build_geometry(int id){
 if(!generate_geometry(id))return 0;
 for(int i=0;i<panel_width*panel_height;i++)coverage[i]=0;
 for(int i=0;i<span_count;i++)draw_curve(&spans[i]);current_shape=id;geometry_builds++;return 1;
}
static void draw_grains(uint16_t*p,int number){
 /* The display is 0..99; the stationary pile has exactly that many grains. */
 grains_visible=0;
 for(int shell=0;shell<10;shell++)for(int row=0;row<=shell;row++){
  int x=shell-row;
  for(int sign=-1;sign<=1;sign+=2){if(!x&&sign==1)continue;if(grains_visible>=number)return;
   int px=14362+sign*x*374,py=15526-row*499;
   paint_disk(p,pxq(px),pyq(py),max(80,scale*95/1024),blue);grains_visible++;
  }
 }
}
static void text_init(void){
 rt_ctor(native_text[0],50*1024,85,10,rt_green);rt_set(native_text[0],"harmony");
 rt_ctor(native_text[1],271*1024,25,11,rt_black);rt_set(native_text[1],"peace");
 rt_ctor(native_text[2],50*1024,104,44,rt_blue);ui_number=-1;
}
static void text_draw(void*r,int number){
 if(ui_number!=number){char t[3];int n=0;if(number>=10)t[n++]=(char)('0'+number/10);t[n++]=(char)('0'+number%10);t[n]=0;rt_set(native_text[2],t);ui_number=number;}
 rt_draw(native_text[2],r,rt_identity);
}
static void build_cache(void*scr,void*r,int number){
 uint16_t*p=*(uint16_t**)r;cache_count=0;
#if RIT_NATIVE_UI
 if(static_node)op1_node_set_visible(static_node,1);if(live_node)op1_node_set_visible(live_node,0);op1_screen_draw(scr,0);
#endif
 (void)number;for(int i=0;i<2;i++)rt_draw(native_text[i],r,rt_identity);
 for(int i=0;i<panel_width*panel_height;i++)if(coverage[i]){int y=i/panel_width,x=i-y*panel_width;p[(panel_width-1-x)*256+y]=gray[coverage[i]];}
 for(int row=0;row<9;row++)for(int col=0;col<9;col++){
  int sx=96+col*16,sy=16+row*16,active=0;
  for(int d=0;d<dot_count;d++)if(dot_x[d]==sx&&dot_y[d]==sy)active=1;
  if(!active)paint_disk(p,pxq(sx*256),pyq(sy*256),scale*205/1024,blue);
 }
 for(int i=0;i<dot_count;i++)paint_disk(p,pxq(dot_x[i]*256),pyq(dot_y[i]*256),scale*325/1024,green);
 rebuild=0;
 value_dirty=1;
 int l=pxq(244*256)/256,h=pxq(299*256)/256,t=pyq(22*256)/256,b=pyq(41*256)/256;
 for(int x=0;x<panel_width;x++){
  for(int y=0;y<panel_height;y++){
   uint16_t c=p[column_at[x]+y];
   if(!c && !(x>=l&&x<h&&y>=t&&y<b))continue;
   /* If new artwork outgrows the cache, retain this complete raster
    * and paint afresh next frame instead of clipping the picture. */
   if(cache_count>=MAX_CACHE){rebuild=1;break;}
   layer.pixels.row[cache_count]=y;
   layer.pixels.ink[cache_count++]=c;
  }
  ends[x]=cache_count;
  if(rebuild)break;
 }
#if RIT_NATIVE_UI
 if(static_node)op1_node_set_visible(static_node,0);if(live_node)op1_node_set_visible(live_node,1);
#endif
 cache_builds++;
}
static void value_cache(void*r,int number){
 uint16_t*p=*(uint16_t**)r;value_count=0;text_draw(r,number);draw_grains(p,number);
 const int box[2][4]={{18,102,84,154},{40,40,73,63}};
 for(int b=0;b<2;b++)for(int x=max(0,pxq(box[b][0]*256)/256);x<min(panel_width,(pxq(box[b][2]*256)+255)/256);x++)
  for(int y=max(0,pyq(box[b][1]*256)/256);y<min(panel_height,(pyq(box[b][3]*256)+255)/256);y++){
   unsigned at=(unsigned)(panel_width-1-x)*256u+(unsigned)y;uint16_t color=p[at];
   if(color&&value_count<MAX_VALUE_CACHE){layer.pixels.xy[value_count]=(x<<8)|y;layer.pixels.value[value_count++]=color;}
  }
 value_dirty=0;
}
static int om_sample(int x,int y){
 if(x<0||x>=128*256||y<0||y>=128*256)return 0;int ix=x>>8,iy=y>>8,fx=x&255,fy=y&255;
 int a=om_at(96+ix,16+iy),b=om_at(97+ix,16+iy),c=om_at(96+ix,17+iy),d=om_at(97+ix,17+iy);
 return ((a*(256-fx)+b*fx)*(256-fy)+(c*(256-fx)+d*fx)*fy)>>16;
}
/* Sample the antialiased Om once per panel size. */
static uint8_t om_alpha[56][55];
static int om_width,om_left,om_top,om_w,om_h;
static void draw_om(uint16_t*p,int gain){
 (void)gain;
 if(om_width!=panel_width){
  om_width=panel_width;
  om_left=pxq(249*256)>>8;om_top=pyq(60*256)>>8;
  om_w=((pxq(293*256)+255)>>8)-om_left;
  om_h=((pyq(103*256)+255)>>8)-om_top;
  for(int x=0;x<om_w;x++)for(int y=0;y<om_h;y++)
   om_alpha[x][y]=om_sample(om_sx[om_left+x],om_sy[om_top+y]);
 }
 for(int x=0;x<om_w;x++){
  uint16_t *col=p+column_at[om_left+x]+om_top;
  for(int y=0;y<om_h;y++){int a=om_alpha[x][y];if(a)col[y]=redpal[a];}
 }
}
/* ORBITE. Half-resolution RGB565 feedback, column-major like the panel.
 * Only the trail is downsampled. Never touch lit native pixels or the
 * black type inside the peace badge. No state is shared with the DSP. */
#define ORBIT_MIN 31129
#define ORBIT_MS 80
static void orbit_reset(void){
 has_history=0;
 tilt_wind=tilt_rise=0;
}
/* Split RGB565 into lanes separated by 5 spare bits for Q5 lerp. */
static inline uint32_t spread565(unsigned c){
 return (c | (c<<16))&0x07e0f81fu;
}
static inline uint32_t lerp565(uint32_t a,uint32_t b,unsigned f){
 return (a+(((b-a)*f)>>5))&0x07e0f81fu;
}
static inline uint16_t pack565(uint32_t c){return (uint16_t)(c|(c>>16));}
static inline uint16_t mean565(unsigned a,unsigned b){
 return (uint16_t)((a&b)+(((a^b)&0xf7deu)>>1));
}
static inline uint32_t sample_history(const uint16_t *src,int u,int v,int w,int h){
 int x=u>>12,y=v>>12;
 if((unsigned)x>=(unsigned)(w-1)||(unsigned)y>=(unsigned)(h-1))return 0;
 const uint16_t*q=src+x*STRIDE+y;
 unsigned fy=(v>>7)&31,fx=(u>>7)&31;
 return lerp565(lerp565(spread565(q[0]),spread565(q[1]),fy),
                lerp565(spread565(q[STRIDE]),spread565(q[STRIDE+1]),fy),fx);
}
static void orbit(uint16_t*p,int red){
 if(red<ORBIT_MIN){orbit_reset();return;}
 int w=panel_width/2,h=panel_height/2;
 int depth=1+(red-ORBIT_MIN)*255/(32767-ORBIT_MIN);
 int tick=!has_history||clock_ms/ORBIT_MS!=flow_last;
 if(tick){
  flow_last=clock_ms/ORBIT_MS;
  /* Positive sensor X raises the left edge. Negative Y raises the front.
   * Filter both axes, then translate the history towards that edge. */
  tilt_wind+=(-tclamp(motion_sample[0],-8192,8192)-tilt_wind)/3;
  tilt_rise+=(-tclamp(motion_sample[1],-8192,8192)-tilt_rise)/3;
 }
 int dx=tilt_wind*depth>>7,dy=tilt_rise*depth>>7;
 /* Inverse map in screen coordinates. A right-hand pixel travels up. */
 int sn=(157*depth)>>8,cs=4096-((sn*sn+4096)>>13);
 int opacity=1+((depth*26)>>8);
 int decay=25+((depth*6)>>8);
 const uint16_t *src=history[front].pixels;
 uint16_t *dst=history[front^tick].pixels;
 int left=pxq(243*256)>>8,right=pxq(300*256)>>8;
 int top=pyq(21*256)>>8,bottom=pyq(42*256)>>8;
 for(int x=0;x<w;x++){
  uint16_t *a=p+column_at[2*x],*b=p+column_at[2*x+1];
  int u=(w-1)*2048+((2*x+1-w)*cs+(h-1)*sn)/2-dx;
  int v=(h-1)*2048+((2*x+1-w)*sn-(h-1)*cs)/2-dy;
  for(int y=0;y<h;y++,u-=sn,v+=cs,a+=2,b+=2){
   int at=x*STRIDE+y;
   uint16_t c;
   if(tick){
    uint32_t trail=has_history?sample_history(src,u,v,w,h):0;
    trail=lerp565(0,trail,decay);
    if(a[0]|a[1]|b[0]|b[1]){
     uint16_t ink=max(max(a[0],a[1]),max(b[0],b[1]));
     trail=lerp565(trail,spread565(ink),18);
    }
    dst[at]=c=pack565(trail);
   }else c=dst[at];
   if(!c||(2*x>=left&&2*x<right&&2*y>=top&&2*y<bottom))continue;
   uint16_t glow=pack565(lerp565(0,spread565(c),opacity));
   if(!a[0])a[0]=glow;
   if(!a[1])a[1]=glow;
   if(!b[0])b[0]=glow;
   if(!b[1])b[1]=glow;
  }
 }
 front^=tick;has_history=1;
}
static void present(void*scr,void*r,int red){
 uint16_t*p=*(uint16_t**)r;device_writes=0;
 if(!rebuild){
  unsigned i=0;
  for(int x=0;x<panel_width;x++){
   uint16_t *col=p+column_at[x];
   for(;i<ends[x];i++)col[layer.pixels.row[i]]=layer.pixels.ink[i];
  }
  device_writes+=cache_count;
 }
 if(value_dirty)value_cache(r,last_value);
 for(unsigned i=0;i<value_count;i++){
  unsigned xy=layer.pixels.xy[i];
  p[column_at[xy>>8]+(xy&255)]=layer.pixels.value[i];
 }
 device_writes+=value_count;
 draw_om(p,255);
#if RIT_NATIVE_UI
 if(flame_rgba)flame_rgba[3]=(uint8_t)(red?170+(optical_env*85/32767):100);op1_screen_draw(scr,0);
#endif
 orbit(p,red);
}
static void screen_init(void*scr){
#if RIT_NATIVE_UI
 static_node=op1_find_node(scr,"static-art");live_node=op1_find_node(scr,"live-art");flame_rgba=op1_node_fill_rgba(scr,"flame-fill");
#endif
 if(screen_booted){
#if RIT_NATIVE_UI
  if(static_node)op1_node_set_visible(static_node,0);if(live_node)op1_node_set_visible(live_node,1);
#endif
  return;
 }screen_booted=1;clock_ms=flow_last=0;gui_remainder=0;last_id=last_value=-1;
 for(int v=0;v<256;v++){gray[v]=tint(0xffffu,v);blue[v]=tint(0x543au,v);green[v]=tint(0x1ed1u,v);redpal[v]=tint(0xf9abu,v);}
 for(int v=0;v<6;v++)note_started[v]=-20000;text_init();
}
static void screen_update(void*scr,int dt){
 int16_t k[4];op1_synth_knobs_live(OP1_SCREEN_SLOT,k);for(int i=0;i<4;i++)tan_controls[i]=k[i];
 uint32_t elapsed=(uint32_t)tclamp(dt,0,6890)*64000u+gui_remainder;clock_ms+=(int)(elapsed/44100u);gui_remainder=elapsed%44100u;
 int target=0;for(int v=0;v<6;v++){if(optical_serial[v]!=tan_note_serial[v]){optical_serial[v]=tan_note_serial[v];note_started[v]=clock_ms;}if((uint32_t)(tan_frames-tan_voice_frame[v])<256u)target=max(target,tan_voice_level[v]);}optical_env+=(target-optical_env)/4;
 int id=kolam_id(k),value=((int)k[0]*99+16383)/32767;void*r=op1_raster();int width=op1_panel_rows(r);if(width!=320&&width!=376&&width!=400)return;
 op1_screen_hash(scr,(uint32_t)id+1);op1_screen_hash(scr,(uint32_t)value);op1_screen_hash(scr,(uint32_t)width);op1_screen_hash(scr,(uint32_t)k[3]);op1_screen_hash(scr,k[3]>=ORBIT_MIN?(uint32_t)(clock_ms/ORBIT_MS):(uint32_t)(optical_env>>11));op1_screen_hash(scr,tan_plucks);
 if(!op1_raster_live(r)){record_skips++;return;}
 int remap=map_width!=width,changed=id!=last_id||remap||rebuild;if(remap){set_panel(width);map_width=width;map_height=panel_height;orbit_reset();}
 if(changed){if(!build_geometry(id))return;build_cache(scr,r,value);last_id=id;}
 if(value!=last_value||remap)value_dirty=1;last_value=value;
 if(last_red!=k[3]){for(int v=0;v<256;v++)redpal[v]=tint(0xf9abu,v*(23+232*(int)k[3]/32767)/255);last_red=k[3];}
 present(scr,r,k[3]);
}
const op1_screen_t SCREEN_tanpura={screen_init,screen_update};
