// Aliasing, clicks, tuning and knob-to-sound time, measured on the engine.
#define PURR_IMPL
#include "../core/presets.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <complex>
using namespace purr; static Engine E; typedef std::vector<float> V;
static void fftc(std::vector<std::complex<double>>&a){size_t n=a.size();for(size_t i=1,j=0;i<n;i++){size_t b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j)swap(a[i],a[j]);}for(size_t l=2;l<=n;l<<=1){auto w=std::polar(1.0,-2*M_PI/l);for(size_t i=0;i<n;i+=l){std::complex<double>x=1;for(size_t k=0;k<l/2;k++){auto u=a[i+k],v=a[i+k+l/2]*x;a[i+k]=u+v;a[i+k+l/2]=u-v;x*=w;}}}}
static void base(){E.panic();V l(9600),r(9600);E.render(l.data(),r.data(),9600);E.P.init();float*p=E.P.p;p[GB+G_LIM]=0;p[P_RSND]=0;p[P_DRIFT]=0;p[P_VARI]=0;p[P_FLT]=0;p[P_ENV+2*EN_+E_SUS]=1;E.sync();E.service();}
static double alias(int note){int N=65536;V l(N+9600),r(l);E.noteOn(note,1);E.render(l.data(),r.data(),N+9600);std::vector<std::complex<double>>a(N);for(int i=0;i<N;i++)a[i]=l[i+9600]*(.42-.5*cos(2*M_PI*i/N)+.08*cos(4*M_PI*i/N));fftc(a);double f0=nhz(note),h=0,al=0;for(int k=20;k<N/2*.83;k++){double f=k*48000.0/N,m=std::norm(a[k]);double d=fabs(f-f0*round(f/f0));if(d<5&&f>f0*.5)h=fmax(h,m);else if(f>30)al=fmax(al,m);}return 10*log10(al/h);}
int main(){E.init(48000);float*p=E.P.p;int bad=0;const char*tn[4]={"classic","table","shaper","fm"};
 for(int ty=0;ty<4;ty++){double w=-200;int wi=0,wn=0;for(int k=0;k<(ty==0?10:ty==1?24:ty==2?12:16);k++)if(ty<3||k==0||k==1||k==3||k==6||k==10||k==11||k==14)for(int n:{60,84,96}){base();p[O_TYPE]=ty;p[O_WAVE]=k;p[O_SHAPE]=.5;p[O_TONE]=ty==0&&(k==6||k==7)?0:.5;E.sync();double a=alias(n);if(ty==3&&a>-45)printf("  fm %d note %d %.1f\n",k,n,a);if(a>w){w=a;wi=k;wn=n;}}printf("%s worst alias %.1f dB (wave %d note %d)\n",tn[ty],w,wi,wn);}
 {base();p[O_SYNC]=2;p[ON_+O_ON]=1;p[ON_+O_LVL]=0;p[O_SEMI]=7;E.sync();int N=65536;printf("hard sync alias %.1f dB\n",alias(72));}
 // every filter model: level at low and high resonance, nothing broken
 for(int f=0;f<NFT;f++)for(int r=0;r<3;r++){base();p[P_FLT]=1;p[P_FLT+F_TYPE]=f;p[P_FLT+F_CUT]=80;p[P_FLT+F_RES]=r*.5;p[P_FLT+F_MORPH]=.5;E.sync();E.noteOn(45,1);V l(48000),r_(l);E.render(l.data(),r_.data(),48000);double s=0,pk=0;for(int i=9600;i<48000;i++){s+=l[i]*l[i];pk=fmax(pk,fabs(l[i]));}double db=10*log10(s/38400+1e-12);if(db!=db||db>0||db<-45||pk>2.5){Str<28>n;nth(ftypes(),f,n);printf("filter %d %s res %.1f: %.1f dB peak %.2f\n",f,n.s,r*.5,db,pk);if(db!=db)bad++;}}
 // FM matrix: tuned, and how much it aliases
 {base();p[O_WAVE]=9;p[ON_+O_ON]=1;p[ON_+O_WAVE]=9;p[ON_+O_LVL]=0;p[ON_+O_RAT]=14;p[P_FMX+4]=.6;E.sync();printf("fm matrix alias %.1f dB\n",alias(72));}
 // tuning
 {base();V l(96000),r(l);E.noteOn(69,1);E.render(l.data(),r.data(),96000);int c=0;double a0=0,a1=0;for(int i=9600;i<95999;i++)if(l[i]<=0&&l[i+1]>0){double t=i+l[i]/(l[i]-l[i+1]);if(!c)a0=t;a1=t;c++;}double f=(c-1)*48000/(a1-a0);printf("A4 = %.3f Hz\n",f);if(fabs(f-440)>.2)bad++;}
 // clicks: sine through retrigger, steal, mono, release; compare biggest second difference with a held note
 {auto d2=[&](V&l,int a,int b){double m=0;for(int i=a+2;i<b;i++)m=fmax(m,fabs(l[i]-2*l[i-1]+l[i-2]));return m;};base();p[O_WAVE]=9;p[GB+G_POLY]=4;E.sync();V l(48000),r(l);E.noteOn(57,1);E.render(l.data(),r.data(),24000);double ref=d2(l,12000,24000);double w=0;for(int k=0;k<12;k++){E.noteOn(50+k,1);E.render(l.data(),r.data(),2400);w=fmax(w,d2(l,0,2400));}printf("steal click ratio %.1f\n",w/ref);E.panic();E.render(l.data(),r.data(),9600);E.noteOn(57,1);E.render(l.data(),r.data(),9600);w=0;E.noteOff(57);E.render(l.data(),r.data(),9600);w=d2(l,0,9600);printf("release click ratio %.1f\n",w/ref);
  E.noteOn(57,1);E.render(l.data(),r.data(),9600);E.set(P_ALVL,.1);E.render(l.data(),r.data(),4800);printf("level jump ratio %.1f\n",d2(l,0,4800)/ref);int t=0;E.set(P_ALVL,.8);V m(4800),q(4800);E.render(m.data(),q.data(),4800);}
 {base();V l(4800),r(4800);p[P_FLT]=1;p[P_FLT+F_CUT]=60;E.sync();E.noteOn(48,1);V x(48000),y(48000);E.render(x.data(),y.data(),48000);double e0=0;for(int i=43200;i<48000;i++)e0+=x[i]*x[i];E.set(P_FLT+F_CUT,130);E.render(l.data(),r.data(),4800);int t=-1;for(int i=0;i<4800-480;i++){double e=0;for(int k=0;k<480;k++)e+=pow(l[i+k]-l[i+k-(k+i>0)],2);if(t<0&&e>1e-3){t=i;}}printf("knob heard within %d samples window start\n",t);}
 // stress: random patches, extreme values
 {Rng g;V l(2400),r(2400);double pk=0;for(int k=0;k<400;k++){E.P.init();for(int i=0;i<NT;i++)if(g.u()<.5f)p[i]=toV(def(i),g.u()<.2f?(g.u()<.5f?0:1):g.u());p[P_LON]=1;p[GB+G_LIM]=1;for(int i=0;i<4;i++)if(rnd(p[P_FLT+F_TYPE])>=0)E.service();for(int i=0;i<4;i++)E.noteOn(20+g.n()%90,g.u()*.9f+.1f);E.render(l.data(),r.data(),2400);if(k%3==0)E.panic();for(float x:l){if(x!=x)bad++;pk=fmax(pk,fabs(x));}}printf("400 random patches: peak %.3f, bad %d\n",pk,bad);if(pk>1.0)bad++;}
 return bad;}
