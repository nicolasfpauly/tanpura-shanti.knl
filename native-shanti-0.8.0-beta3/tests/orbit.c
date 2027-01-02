#define main panel_test
#include "display.c"
#undef main
static uint16_t base[400*256];
static void advance(int r){clock_ms+=81;orbit(buf,r);}
static void probe(int x,int y,int dx,int dy){
 orbit_reset();memset(buf,0,sizeof pixels);
 for(int i=0;i<2;i++)for(int j=0;j<2;j++)buf[column_at[x+i]+y+j]=65535;
 motion_sample[0]=dx;motion_sample[1]=dy;
 advance(32767);memset(buf,0,sizeof pixels);advance(32767);
 long sx=0,sy=0,n=0;
 for(int i=0;i<width;i++)for(int j=0;j<panel_height;j++){
 int weight=buf[column_at[i]+j]&31;
 sx+=weight*(i-x);sy+=weight*(j-y);n+=weight;
 }
 assert(n);
 if(!dx&&!dy)assert(sy<0);
 if(dx)assert(sx*dx<0);
 if(dy)assert(sy*dy<0);
 motion_sample[0]=motion_sample[1]=0;
}
int main(){
 screen_init(0);
 for(int j=0;j<3;j++){
 width=(int[]){320,376,400}[j];set_panel(width);
 probe(width/2+80,80,0,0);
 probe(width/2,80,8192,0);probe(width/2,80,-8192,0);
 probe(width/2,80,0,8192);probe(width/2,80,0,-8192);
 for(int i=0;i<400*256;i++)base[i]=(i%7)?0:(uint16_t)i;
 memcpy(buf,base,sizeof base);
 advance(31128);assert(!has_history&&!memcmp(buf,base,sizeof base));
 for(int r=31129;r<=32767;r+=13){
 memcpy(buf,base,sizeof base);advance(r);assert(has_history);
 for(int i=0;i<400*256;i++)if(base[i]||i>=width*256||i%256>=panel_height)assert(buf[i]==base[i]);
 }
 printf("%d: threshold, CCW, tilt, bounds and foreground passed\n",width);
 }
 return panel_test(0,NULL);
}
