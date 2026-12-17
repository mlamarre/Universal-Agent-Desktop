// The Long Vigil. Offline terrain and radiance bake. Coordinates are in camera space;
// each column traces a vertical fan of rays from front to back through ruled dune fields.
#include <cmath>
#include <cstdio>
#include <vector>
#include <cstdlib>
#include <algorithm>
using namespace std;
using U=unsigned;
U hash32(U a){a^=a>>16;a*=0x7feb352d;a^=a>>15;a*=0x846ca68b;return a^(a>>16);}
float rand2(int x,int y){return hash32(3179573u*x+8917399u*y)*(1./4294967296.);}
float sat(float x){return clamp(x,0.f,1.f);}
float sq(float x){return x*x;}
float S(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
struct C{float r,g,b; C operator+(C a)const{return {r+a.r,g+a.g,b+a.b};} C operator*(float x)const{return {r*x,g*x,b*x};}};
template<class T>T mix(T a,T b,float f){return a*(1-f)+b*f;}
float noise(float x,float y){int i=floorf(x),j=floorf(y);float a=S(0,1,x-i),b=S(0,1,y-j);return mix(mix(rand2(i,j),rand2(i+1,j),a),mix(rand2(i,j+1),rand2(i+1,j+1),a),b)-.5f;}
float fb(float x,float y,int n=6,float gain=.52f){float f=0,a=1;for(int i=0;i<n;i++){f+=a*noise(x,y);float q=x*1.76f+y*.99f;y=y*1.76f-x*.99f;x=q;a*=gain;}return f;}
float gauss(float x){return expf(-x*x);}
float sun(float x,float y){return hypotf(x-.279f,(y-.249f)*.5625f);}
C atmosphere(float x,float y){
 float d=sun(x,y),k=expf(-d*3.4f);
 return C{223,158,105}+C{44,58,53}*k+C{29,33,30}*gauss(d*6);
}
C sky(float x,float y){
 float d=sun(x,y),h=.395f-y;
 float f=fb(x*4,y*7,9),g=fb(x*7+f,y*37+1.7f*f,8),w=fb(x*9+f,y*57+2*g,8);
 float vapor=.42f*f+.43f*g+.15f*w+.05f*fb(31*x+g,230*y+5*f,6,.66f);
 float stratus=S(.08f,.52f,vapor+.22f*fb(x*3,y*6,8))*S(.0f,.19f,h);
 float extinction=expf(-h*3.1f+.11f*vapor);
 C a=mix(C{13,37,53},C{255,174,109},extinction);
 a=a+C{56,37,19}*stratus+C{23,19,15}*vapor;
 a=a+C{-31,-17,-7}*gauss(h/.32f-1.34f)*S(.12f,.39f,h);
 a=a+C{123,97,56}*expf(-3.8f*d)+C{38,60,65}*expf(-9*d);
 a=mix(a,atmosphere(x,y),S(.18f,.415f,y)*.92f);
 a=a+C{19,21,24}*expf(-17*d)+C{25,26,24}*expf(-60*d);
 return mix(a,C{275,270,257},S(.0185f,.0178f,d+vapor*.0005f));
}
// Sedimentary escarpments. Nested fracture domains, scree fans, tilted bedding planes.
C ranges(float x,float y,float& depth){
 C c=sky(x,y); depth=0;
 for(int i=0;i<5;i++){
  float u=x+17*i, v=y+.02f*x;
  float high=gauss((x-.885f)*6)+.41f*gauss((x-.01f)*7);
  float cliff=i==3?S(.126f,.058f,abs(x-.901f))+.49f*S(.065f,.024f,abs(x-.778f)):0;
  float n=fb(u*14,22,8,.58f),m=fb(38*u,3,8,.62f);
  float top=.348f+.023f*i-(.089f*high+.026f)*(.65f+n*.67f+m*.34f)-cliff*.083f;
  if(i==3)top-=.064f*S(.054f,.014f,abs(x-.846f+.006f*m))+.034f*gauss((x-.812f)*154);
  if(i==4)top+=.032f*high-.016f;
  if(y<top)continue;
  float t=y-top;
  float strata=fb(u*5,v*150,6,.64f),j=fb(u*56,v*20,6);
  float q=u+(v-.4f)*(.077f+fb(u*12,3)*.34f)+.009f*j+.00068f*strata;
  float a=fb(q*81,v*15,7,.68f),b=fb(q*307,v*67,6,.58f);
  float ledge=fb(u*40,v*500+j*2,5,.57f);
  float facet=S(-.09f,.32f,a+.35f*b+.11f*strata+.15f*ledge+.25f*m);
  float talus=S(.352f,.438f,y-.037f*n+.023f*j-.037f*high);
  float lum=(.06f+.71f*facet+.21f*j+.17f*b+.22f*ledge+.14f*strata)*(.79f-.38f*m);
  lum+=.24f*fb(u*505,v*256,4,.66f)+.22f*S(.025f,0,t)*facet;
  lum*=.52f+.63f*S(-.25f,.25f,fb(q*36,v*7,4)+.25f*j);
  C rock=mix(C{39,29,32}+C{103,60,28}*lum,C{153,88,43},talus);
  float fog=expf(-(.17f+.45f*i)*expf(-max(0.f,y-.307f)*13.f)*(.78f+.24f*fabsf(x-.3f)+.2f*j));
  fog=mix(fog,1.f,S(.348f,.437f,y-.013f*j-.068f*high+.006f*strata));
  c=mix(rock,atmosphere(x,y),fog);
  depth=.02f+.016f*i;
 }
 return c;
}
struct Point{float py,z,off;};
// Position of the sand surface on the ray plane x, at longitudinal station t.
Point dune(float x,float t,int i){
 float z,py,off;
 if(!i){
  z=43*expf(-1.58f*t);
  float crest=.678f-.47f*t+.052f*sinf(6.283f*t)+.009f*sinf(11*t);
  float y=.526f+.519f*t*t+.014f*sinf(6*t);
  off=x-crest;
  float a=sqrtf(off*off+.00000032f);
  py=y+(off>0?.89f:.39f)*a*(1-.24f*S(0,.8f,a));
  py+=.003f*fb(crest*9,t*8,5)+.016f*fb(x*7,t*5,5)*min(1.f,a*7);
 }else{
  float size=powf(.765f,i-1),f=1/size,u=x*f+17*i-.22f*gauss((x-.74f)*6);
  float a=fb(u*2,11,3,.23f),b=fb(u*1.12f,63,3,.27f);
  z=(68+12*i)*f*expf(-.35f*t);
  float path=u+(.21f+.17f*sinf(i*4.f)+.24f*b)*t+.061f*sinf(t*6+i)+.29f*b;
  float flute=cosf(8.1f*path+i*5.31f);
  float side=sinf(8.1f*path+i*5.31f);
  off=(1-flute)*.025f;
  float crest=.396f+size*(.226f+.168f*b+.06f*a);
  if(i==1)crest=.601f+.078f*sinf(x*7+.3f)+.054f*b;
  if(i==2)crest=.52f-.035f*cosf(7*x-1.46f)+.041f*b;
  if(i==3)crest=.503f-.035f*cosf(10*x-6.4f)+.029f*b;
  py=crest+size*(.18f*t*t+(.068f+.047f*a)*sqrtf(.5f-.5f*flute+.00002f)*(1+.35f*side)+.003f*fb(u*9,t*3,3,.25f));
 }
 return {py,z,off};
}
struct Hit{float z,off,tx,ty;int i;};
// Trace the foremost visible point in each row. tx,ty are inverse depth gradients.
void trace(float x,int H,vector<Hit>& hits){
 int limit=H;
 for(int i=0;i<14;i++){
  int N=i==0?H*3:1600/(i+1)+110;
  float dt=2.f/N;
  Point p=dune(x,1.32f,i);
  for(int j=1;j<=N;j++){
   float t=1.32f-dt*j; Point q=dune(x,t,i);
   if(q.py*H<=limit-.5f && q.py<p.py){
    Point r=dune(x+.00006f,t,i);
    float beta=(q.z-p.z)/(q.py-p.py);
    float alpha=((r.z-q.z)-beta*(r.py-q.py))/.00006f;
    while(limit>0&&q.py*H<=limit-.5f){
     float w=sat(((limit-.5f)/H-q.py)/(p.py-q.py));
     hits[--limit]={mix(q.z,p.z,w),mix(q.off,p.off,w),alpha,beta,i};
    }
   }
   p=q;
  }
 }
}
C sand(float x,float y,Hit h,float& depth,float& mist){
 float z=h.z, X=(x-.5f)*z,Z=z*.97f;
 float a=h.tx/z,b=h.ty/z;
 float nx=-a*.5625f/b,nz=(1+a*(x-.5f)+b*(y-.38f))*.5625f/b;
 float magnitude=sqrtf(1+nx*nx+nz*nz);
 float light=(.115f-.65f*nx+.75f*nz)/magnitude;
 float detail=fb(X*.73f,Z*.78f,6,.58f);
 float drift=fb(X*.17f,Z*.47f,6),w=fb(X*.65f,Z*1.4f,5);
 // Interfering ripple trains turn with the slope; attenuate at grazing incidence.
 float coord=Z*.52f-X*.66f+.32f*drift+.092f*w+.025f*detail;
 float alternate=Z*.74f-X*.63f+.25f*drift+.074f*w;
 float phase=coord*35+3.4f*noise(X*.97f,Z*.65f);
 float secondary=alternate*31+3*noise(X*.94f,Z*.8f);
 float ripple=mix(sinf(phase)+.38f*sinf(2*phase+.8f),sinf(secondary)+.4f*sinf(2*secondary+.9f),S(-.25f,.28f,w+.3f*detail))*.78f;
 float relief=expf(-z*.021f)*S(-.15f,.92f,drift+.59f)*S(18,4,abs(b));
 if(!h.i) light=h.off>0?min(-.07f,light):.14f+.11f*light+.37f*expf(h.off*12)+.045f*w+.035f*drift;
 else light+=.055f; 
 float shade=S(-.088f,.106f,light);
 float diffuse=sqrtf(sat(light*1.7f));
 float rim=expf(-abs(h.off)*(h.i?67:512));
 if(!h.i)rim*=.8f+.76f*fb(X*3,Z*3,6,.69f);
 float bounce=.29f+.26f*nx+.082f*drift+.033f*w-.23f*S(.6f,1.f,y)+.16f*gauss((y-.64f)*6);
 C indirect=mix(C{23,20,26},C{147,64,28},sat(bounce));
 C direct=mix(C{148,63,21},C{271,202,111},diffuse);
 C c=mix(indirect,direct,shade);
 c=c+C{54,38,21}*(rim*(.55f+.45f*shade));
 if(!h.i){
  // Wind-softened depressions following the crest, alternating strides in metres.
  float step=(40.f-z)/.73f;
  float k=floorf(step+.5f),s=step-k;
  float shift=.19f+.11f*sinf(k*.36f)+.13f*(int(k)%2)+.039f*noise(k,17);
  float lateral=h.off*z+shift+s*.035f;
  if(k>=0 && abs(lateral)<.27f){
   float width=.07f+.012f*sinf(k*1.75f);
   float radius=sq(lateral/width)+sq(s/.18f)+.36f*fb(X*22,Z*17,3);
   float worn=.49f+.34f*noise(k,14)+.16f*w;
   float depression=S(1.38f,.15f,radius);
   c=c*(1+worn*(.18f*gauss((radius-1.52f)*1.7f)-depression*(.83f-4.3f*lateral)));
  }
  float streak=fb(1.2f*X+6*Z+.45f*w,1.2f*Z,6,.61f);
  c=c*(1+.096f*streak+.036f*fb(X*5,Z*6,5,.65f));
  if(h.off>0)relief*=S(.32f,.73f,drift+.22f*w+.31f);
 }
 c=c*(1+detail*.036f+drift*.05f+w*.02f+ripple*relief*(.15f+.22f*shade));
 float optical=powf(z*.0029f,.82f)*(.82f+.21f*fb(X*.027f,Z*.04f,5));
 float fog=1-expf(-optical);
 c=mix(c,atmosphere(x,y),fog);
 if(h.i){
  float valley=fb(x*8,y*49,7,.62f);
  float mineral=fb(X*1.35f,Z*2,6,.61f);
  float bands=fb(x*44,y*260+5*drift,5,.64f);
  c=c*(1+(.052f*bands+.044f*mineral+.052f*valley)*S(.42f,.57f,y));
  float air=S(.68f,.42f,y+.028f*valley);
  c=mix(c,atmosphere(x,y),.29f*air+.09f*valley);
  c=c+C{30,20,15}*(gauss((x-.28f)*4)*expf(-abs(y-.41f)*5));
  c=mix(c,C{251,186,118},.54f*gauss((x-.672f)*8)*gauss((y-.528f)*19));
  float filaments=fb(13*x,y*173+1.5f*valley,6,.65f);
  float veil=gauss((y-.476f-.073f*x-.033f*valley)*12)*S(.05f,.86f,filaments+.26f*valley);
  c=mix(c,C{255,204,142},.34f*veil);
  float cloud=gauss((x-.817f)*9)*gauss((y-.535f+.02f*valley)*24);
  c=mix(c,C{243,171,99},.48f*cloud);
  float foot=gauss((x-.915f)*7)+.51f*gauss(x*10);
  float apron=fb(x*28,y*55,7,.63f);
  float top=.405f+.045f*foot+.015f*fb(x*9,13,8,.62f)+.021f*foot*apron;
  if(y<top+.023f){
   float dust=S(top+.023f,top-.017f,y);
   float debris=fb(x*138,y*354,6,.6f);
   C far=mix(atmosphere(x,y),C{115,67,45},foot*(.38f+.15f*debris+.17f*apron)+.095f*valley);
   c=mix(c,far,dust);
   if(y<.433f){
    float dummy;
    float joint=S(.43f,.391f,y+.012f*apron);
    c=mix(c,ranges(x,y,dummy),joint);
   }
  }
 }
 depth=.105f+.895f*powf(min(1.f,9/z),.59f);
 mist=rim;
 return c;
}
int main(int argc,char**argv){
 int W=atoi(argv[1]),H=W*9/16;
 vector<unsigned char> pixels(W*H*5);
 #pragma omp parallel for schedule(dynamic,8)
 for(int i=0;i<W;i++){
  vector<Hit> hits(H);float x=(i+.5f)/W;
  trace(x,H,hits);
  for(int j=0;j<H;j++){
   float y=(j+.5f)/H,depth=0,mist=0;
   C c=hits[j].z?sand(x,y,hits[j],depth,mist):ranges(x,y,depth);
   float edge=sq(x-.5f)+.55f*sq(y-.4f);
   c=c*(1-.37f*edge);
   float grain=(rand2(i,j)+rand2(j+31,i)-1)*(4+25*depth);
   if(depth>.42f)grain+=powf(rand2(j+57,i),64.f)*62.f*depth;
   auto out=&pixels[(j*W+i)*5];int k=0;
   for(float f:{c.r+grain,c.g+grain,c.b+grain,255*depth,255*mist})out[k++]=clamp(f+.5f,0.f,255.f);
  }
 }
 fwrite(pixels.data(),1,pixels.size(),stdout);
}
