#define PURR_IMPL
#include "../core/engine.h"
#include <cstdio>
#include <cmath>
#include <chrono>
#include <vector>
using namespace purr; static Engine E;
double rms(std::vector<float>&v,int a,int b){double s=0;for(int i=a;i<b;i++)s+=v[i]*v[i];return 10*log10(s/(b-a)+1e-20);}
int main(){auto t0=std::chrono::steady_clock::now();E.init(48000);printf("init %.0f ms sizeof E %zu\n",std::chrono::duration<double>(std::chrono::steady_clock::now()-t0).count()*1e3,sizeof(E));
 auto play=[&](int n,std::vector<float>&o){E.panic();std::vector<float>l(24000),r(24000);E.render(l.data(),r.data(),4800);E.noteOn(n,.8f);E.render(l.data(),r.data(),24000);o=l;E.noteOff(n);};
 std::vector<float>o; float*p=E.P.p; p[GB+G_LIM]=0; p[P_RSND]=0; p[P_ADRV]=0;
 for(int ty=0;ty<3;ty++){int n=ty==0?11:ty==1?24:12;printf("type %d:",ty);for(int w=0;w<n;w++){p[O_TYPE]=ty;p[O_WAVE]=w;p[O_SHAPE]=.4;play(48,o);double pk=0,dc=0;for(int i=4800;i<24000;i++){pk=fmax(pk,fabs(o[i]));dc+=o[i];}printf(" %.1f/%.2f%s",rms(o,4800,24000),pk,fabs(dc/19200)>.01?"DC":"");}puts("");}
 p[O_TYPE]=0;p[O_WAVE]=0;p[O_SHAPE]=0;printf("filters:");for(int f=0;f<16;f++)for(float r:{0.f,1.f}){p[P_FLT+F_TYPE]=f;p[P_FLT+F_RES]=r;p[P_FLT+F_CUT]=70;play(48,o);printf(" %d:%.1f",f,rms(o,4800,24000));}puts("");
 for(int c=0;c<3;c++){E.P.init();p[GB+G_POLY]=64;if(c>0)for(int i=0;i<4;i++)p[i*ON_+O_ON]=1;if(c>1){p[P_FLT+FN_+F_ON]=1;for(int i=0;i<4;i++)p[i*ON_+O_PAN]=.3*(i-1);}E.sync();std::vector<float>l(48000),r(48000);for(int i=0;i<16;i++)E.noteOn(40+i*2,.8);auto a=std::chrono::steady_clock::now();E.render(l.data(),r.data(),48000);printf("16 voices case %d: %.1f%% core\n",c,std::chrono::duration<double>(std::chrono::steady_clock::now()-a).count()*100);E.panic();}
}
