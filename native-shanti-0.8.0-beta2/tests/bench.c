#include <stdio.h>
#include <time.h>
#include <math.h>
#include "op1_plugin.h"
int32_t host_pitch[128];int16_t host_env[128];uint32_t host_voices[6][9];int host_slot;
#include SHANTI_DSP
int main(){
 for(int n=4;n<=6;n+=2)for(int w=0;w<4;w++){
 int16_t p[]={16384,23756,5734,13926},out[128];
 if(w==1)p[3]=0;
 if(w==2)p[2]=32767;
 if(w==3)p[2]=21900;
 for(int i=0;i<n;i++)note_on(host_voices[i],p);
 clock_t t=clock();unsigned sum=0;
 for(int b=0;b<25000;b++)for(int i=0;i<n;i++){
 for(int j=0;j<128;j++)host_pitch[j]=6350000+1234567*i;
 if(w==3)p[2]=22000+(b%7000);
 render(host_voices[i],out,p);
 sum+=out[b&127];
 }
 printf("%d %d %.2f %u\n",n,w,1e6*(clock()-t)/CLOCKS_PER_SEC/25000,sum);
 }}
