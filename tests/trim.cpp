// Levels every factory sound: renders a phrase, measures the loudest 400 ms, writes core/trims.h. Also flags silence, NaN and bad ids.
#define PURR_IMPL
#include "../core/presets.h"
#include <cstdio>
#include <vector>
#include <cmath>
#include <string>
#include <cstring>
using namespace purr; static Engine E; static Patch P;
int main(int c,char**v){E.init(48000);std::vector<float>tr;int bad=0;
 for(int i=0;i<NFACT;i++){std::string f=FACT[i];size_t p=f.find('|',f.find('|')+1)+1;bool g=false;while(p<f.size()){size_t e=f.find(' ',p);if(e==std::string::npos)e=f.size();std::string t=f.substr(p,e-p);p=e+1;if(t.size()==2&&t[1]==':'){g=t[0]=='G';continue;}if(t.empty()||t[0]=='#'||t[0]=='@'||t[0]=='~')continue;std::string id;if(t[0]=='>'){size_t a=t.find(','),b=t.find(',',a+1);id=t.substr(a+1,b-a-1);if(findL(id.c_str())<0||!tab().d[findL(id.c_str())].mod){printf("BAD MOD %s in %s\n",id.c_str(),P.name.s);bad++;}continue;}id=t.substr(0,t.find('='));if((g?findG(id.c_str()):findL(id.c_str()))<0){printf("BAD ID %s (%.20s)\n",id.c_str(),FACT[i]);bad++;}}
  loadFactory(i,P);E.panic();std::vector<float>L(48000*4),R(L);E.render(L.data(),R.data(),24000);E.load(P);E.service();E.P.p[GB+G_LIM]=0;E.render(L.data(),R.data(),48000);bool lo=seq(P.cat.s,"Bass")||seq(P.cat.s,"Raw");int k[4]={lo?36:60,lo?36:63,lo?36:67,lo?36:72};for(int j=0;j<(lo?1:4);j++)E.noteOn(k[j],.8f);int n=(seq(P.cat.s,"FX")||seq(P.cat.s,"Pad")||3)*48000;E.render(L.data(),R.data(),n);double b=0,pk=0;bool nan=false;for(int a=0;a+19200<=n;a+=4800){double s=0;for(int x=a;x<a+19200;x++){s+=L[x]*L[x]+R[x]*R[x];pk=fmax(pk,fabs(L[x]));if(L[x]!=L[x])nan=true;}b=fmax(b,s/38400);}double db=10*log10(b+1e-20);
  double t=pow(10,((lo?-15:-17)-db)/20)*TRIM[i];if(pk*t/TRIM[i]>1.25)t=1.25*TRIM[i]/pk;tr.push_back(t);printf("%-24s %6.1f dB pk %.2f trim %.2f%s\n",P.name.s,db,pk,t,nan||db<-50?"  <<<<":"");}
 if(c>1){FILE*o=fopen(v[1],"w");fprintf(o,"static const float TRIM[NFACT] = { ");for(size_t i=0;i<tr.size();i++)fprintf(o,"%s%.3ff",i?", ":"",tr[i]);fprintf(o," };\n");fclose(o);}return bad;}
