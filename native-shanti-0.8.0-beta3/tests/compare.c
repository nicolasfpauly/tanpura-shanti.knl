#define main oldmain
#include "display.c"
#undef main
static void dump(void){
 uint32_t hash=2166136261u;
 for(int i=0;i<400*256;i++)hash=(hash^pixels[i])*16777619u;
 printf("%08x\n",hash);
}
int main(void){
 screen_init(0);
 for(int j=0;j<3;j++){
 width=(int[]){320,376,400}[j];set_panel(width);orbit_reset();
 int maxc=0,total=0,m=0;
 for(int i=0;i<256;i++)m=max(m,brush_n[i]);
 for(int b=0;b<KOLAM_SUPPORTS*7;b++)for(int k=0;k<recipe_counts[b];k++){
 memset(buf,0,sizeof pixels);assert(build_geometry(b*24+k));build_cache(0,&buf,0);
 maxc=max(maxc,cache_count);total++;last_value=total%100;value_dirty=1;
 for(int f=0;f<3;f++){
 if(f)memset(buf,0,sizeof pixels);
 clock_ms+=f==1?15:90;motion_sample[0]=total*89%16384-8192;motion_sample[1]=total*37%16384-8192;
 for(int v=0;v<256;v++)redpal[v]=tint(0xf9abu,v);
 present(0,&buf,32767-total%1600);dump();}
 }
 fprintf(stderr,"%d %d shapes, max cache %d, brush %d\n",width,total,maxc,m);
 for(int i=0;i<280;i++){
 memset(buf,0,sizeof pixels);for(int k=0;k<4;k++)knobs[k]=(i*(k*32+83))%32768;
 if(i%3)knobs[3]=32000;screen_update(0,56);dump();}
 }
}
