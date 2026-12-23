#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <pthread.h>
typedef float F;typedef struct{F x,y,z;}V;
static inline V v(F x,F y,F z){V r={x,y,z};return r;}
static inline V add(V a,V b){return v(a.x+b.x,a.y+b.y,a.z+b.z);}static inline V sub(V a,V b){return v(a.x-b.x,a.y-b.y,a.z-b.z);}
static inline V mul(V a,F s){return v(a.x*s,a.y*s,a.z*s);}static inline V had(V a,V b){return v(a.x*b.x,a.y*b.y,a.z*b.z);}
static inline F dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}static inline V cross(V a,V b){return v(a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x);}
static inline V norm(V a){return mul(a,1/sqrtf(dot(a,a)));}
static inline V mix(V a,V b,F t){return add(mul(a,1-t),mul(b,t));}static inline F cl(F x){return x<0?0:x>1?1:x;}
static inline F ss(F a,F b,F x){x=cl((x-a)/(b-a));return x*x*(3-2*x);}
static __thread unsigned rs;static inline F rnd(){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return (rs>>8)*(1.f/16777216);}
static F hsh(int x,int y,int z){unsigned h=x*374761393u+y*668265263u+z*2147483647u*3u+z*1274126177u;h=(h^(h>>13))*1274126177u;return ((h^(h>>16))&0xffffff)/16777216.f;}
static F ns(F x,F y,F z){int a=floorf(x),b=floorf(y),c=floorf(z);x-=a;y-=b;z-=c;x=x*x*(3-2*x);y=y*y*(3-2*y);z=z*z*(3-2*z);F r=0;for(int i=0;i<8;i++){F w=((i&1)?x:1-x)*((i&2)?y:1-y)*((i&4)?z:1-z);r+=w*hsh(a+(i&1),b+((i>>1)&1),c+(i>>2));}return r;}
static F fbm(F x,F y,F z){return .5f*ns(x,y,z)+.25f*ns(2*x+7,2*y,2*z)+.125f*ns(4*x,4*y+3,4*z)+.0625f*ns(8*x,8*y,8*z+5);}
static V wood(F x,F z){F w=fbm(x*.12f,z*1.1f,3),g=fbm(x*.35f+w*2,z*9+w*9,1),st=.5f+.5f*sinf(z*7+w*26);F po=ns(x*2.2f,z*75,9);po=ss(.74f,.9f,po)*ss(.3f,.7f,ns(x*.5f,z*6,4));V c=mix(v(.075f,.027f,.015f),v(.27f,.105f,.05f),cl(g*1.25f*(.55f+.55f*st)));return mul(c,(1-.65f*po)*(.8f+.4f*ns(x*.3f,z*2,8)));}
static V pearl(V p,V d){F a=fbm(p.x*2.6f,p.y*2.6f+3,p.z*2.6f),b=fbm(p.x*5+a*6,p.z*5,p.y*5+a*3);F t=b*9+d.x*5+d.z*4;V c=v(.80f+.10f*sinf(t),.80f+.08f*sinf(t+2.1f),.80f+.11f*sinf(t+4.2f));return mul(c,.72f+.5f*b);}
/* scene */
typedef struct{V p,ax,ay,az;V col;int kind;}Obj; /* kind 0 pick,1 die */
static Obj ob[8];static int no;static int neck=1;static F FX[40];static int nf;static V planeC;static F bright=1;static F PY=-.9f;
static const F SR[6]={.082f,.066f,.052f,.040f,.032f,.026f};
static inline F smax(F a,F b,F k){F h=fmaxf(k-fabsf(a-b),0)/k;return fmaxf(a,b)+h*h*k*.25f;}
static F sdPick(V q){F x=fabsf(q.x),y=q.y;F s=sqrtf((x+3.05f)*(x+3.05f)+(y-1.25f)*(y-1.25f))-4.32f;F t=sqrtf(x*x+(y+2.35f)*(y+2.35f))-3.75f;F d=smax(s,t,.75f);d=smax(d,-y-1.62f,.5f);return smax(d,fabsf(q.z)-.055f,.07f)*.9f;}
static F sdDie(V q){V a=v(fabsf(q.x)-.62f,fabsf(q.y)-.62f,fabsf(q.z)-.62f);F o=sqrtf(powf(fmaxf(a.x,0),2)+powf(fmaxf(a.y,0),2)+powf(fmaxf(a.z,0),2))+fminf(fmaxf(a.x,fmaxf(a.y,a.z)),0)-.16f;return o;}
static int pip(V q){F a[3]={q.x,q.y,q.z};int m=0;for(int i=1;i<3;i++)if(fabsf(a[i])>fabsf(a[m]))m=i;F u=a[(m+1)%3],w=a[(m+2)%3];int n=m==0?1:m==1?2:3;if(a[m]<0)n=7-n;F g=.38f,r=.125f;F P[7][2]={{0,0},{g,g},{-g,-g},{g,-g},{-g,g},{g,0},{-g,0}};for(int i=0;i<7;i++){int on=i==0?n&1:i<3?n>1:i<5?n>3:n==6;if(on&&hypotf(u-P[i][0],w-P[i][1])<r)return 1;}return 0;}
static F sdo(Obj*o,V p){V d=sub(p,o->p);V q=v(dot(d,o->ax),dot(d,o->ay),dot(d,o->az));return o->kind?sdDie(q):sdPick(q);}
typedef struct{F t;V n;V alb;F f0;V sc;F ro;int metal;}Hit;
#define LN 3
static V LP[LN],LU[LN],LV[LN],LE[LN];
static int isect(V o,V d,Hit*h,int sh,F tm){F best=tm;int id=-1,ix=0;
 if(d.y<-1e-5f){F t=(PY-o.y)/d.y;if(t>1e-3f&&t<best){best=t;id=0;}}
 if(neck){ if(d.y<-1e-5f){F t=-o.y/d.y;if(t>1e-3f&&t<best){F z=o.z+t*d.z;if(fabsf(z)<2.6f){best=t;id=1;}}}
  for(int s=-1;s<2;s+=2)if(d.z*s<0){F t=(2.6f*s-o.z)/d.z;F y=o.y+t*d.y;if(t>1e-3f&&t<best&&y<0&&y>PY){best=t;id=2;ix=s;}}
  F A=d.y*d.y+d.z*d.z;if(A>1e-9f)for(int i=0;i<6;i++){F oy=o.y-.36f,oz=o.z-(-2.05f+i*.82f);F B=oy*d.y+oz*d.z,C=oy*oy+oz*oz-SR[i]*SR[i],D=B*B-A*C;if(D>0){F t=(-B-sqrtf(D))/A;if(t>1e-3f&&t<best){best=t;id=3;ix=i;}}}
  /* frets: ellipse y scale */
  F ta=1e-3f,tb=best;if(fabsf(d.y)>1e-6f){F t1=(.13f-o.y)/d.y,t2=(-.01f-o.y)/d.y;if(t1>t2){F q=t1;t1=t2;t2=q;}if(t1>ta)ta=t1;if(t2<tb)tb=t2;}else if(o.y>.13f)tb=-1;
  if(ta<=tb){F xa=o.x+ta*d.x,xb=o.x+tb*d.x;if(xa>xb){F q=xa;xa=xb;xb=q;}F dy=d.y*1.1f;F A2=d.x*d.x+dy*dy;for(int i=0;i<nf;i++){if(FX[i]<xa-.15f||FX[i]>xb+.15f)continue;F ox=o.x-FX[i],oy=o.y*1.1f;F B=ox*d.x+oy*dy,C=ox*ox+oy*oy-.0196f,D=B*B-A2*C;if(D>0){F t=(-B-sqrtf(D))/A2;if(t>1e-3f&&t<best&&fabsf(o.z+t*d.z)<2.57f){best=t;id=4;ix=i;}}}}}
 for(int i=0;i<no;i++){V c=sub(ob[i].p,o);F R=ob[i].kind?1.35f:2.1f,b=dot(c,d),D=b*b-dot(c,c)+R*R;if(D<0)continue;D=sqrtf(D);F t=fmaxf(b-D,1e-3f),te=fminf(b+D,best);for(int k=0;k<110&&t<te;k++){F q=sdo(&ob[i],add(o,mul(d,t)));if(q<.0012f){best=t;id=5;ix=i;break;}t+=q;}}
 if(id<0)return 0;if(sh)return 1;V p=add(o,mul(d,best));h->t=best;h->metal=0;h->f0=.04f;h->ro=.25f;h->sc=v(1,1,1);
 if(id==0){h->n=v(0,1,0);h->alb=planeC;F fl=ns(p.x*60,p.z*60,1);h->alb=mul(h->alb,.85f+.3f*fl);h->ro=.035f;h->f0=.05f;}
 else if(id==1){h->n=v(0,1,0);h->alb=wood(p.x,p.z);h->ro=.22f+.2f*ns(p.x*3,p.z*40,2);h->f0=.035f;F bz=(ns(p.x*2.2f,p.z*75,9)-.5f)*.12f;h->n=norm(v(0,1,bz));
  if(fabsf(p.z)>2.42f){h->alb=v(.74f,.66f,.5f);h->ro=.12f;}
  for(int i=1;i<nf;i++){int k=i%12;F m=(FX[i-1]+FX[i])*.5f;if(k==3||k==5||k==7||k==9){if(hypotf(p.x-m,p.z)<.33f){h->alb=pearl(p,d);h->n=v(0,1,0);h->ro=.05f;h->f0=.07f;}}if(k==0&&hypotf(p.x-m,fabsf(p.z)-1.25f)<.33f){h->alb=pearl(p,d);h->n=v(0,1,0);h->ro=.05f;h->f0=.07f;}}}
 else if(id==2){h->n=v(0,0,ix);h->alb=p.y>-.24f?v(.74f,.66f,.5f):mul(wood(p.x,p.y*2+9),2.1f);h->ro=.1f;}
 else if(id==3){F z=-2.05f+ix*.82f;V n=norm(v(0,p.y-.36f,p.z-z));h->metal=1;h->ro=.12f;h->sc=v(.80f,.78f,.75f);if(ix<3){F a=(p.x+.25f*SR[ix]*atan2f(n.y,n.z))*6.2832f/(SR[ix]*.62f);n=norm(v(.62f*sinf(a),n.y,n.z));h->sc=mul(v(.80f,.74f,.66f),.7f+.3f*cosf(a));h->ro=.2f;}h->n=n;}
 else if(id==4){h->n=norm(v(p.x-FX[ix],p.y*1.21f,0));h->metal=1;h->ro=.09f+.06f*ns(p.x*4,p.y*4,p.z*30);h->sc=v(.86f,.83f,.78f);}
 else{Obj*O=&ob[ix];F e=.002f;V n=v(sdo(O,add(p,v(e,0,0)))-sdo(O,add(p,v(-e,0,0))),sdo(O,add(p,v(0,e,0)))-sdo(O,add(p,v(0,-e,0))),sdo(O,add(p,v(0,0,e)))-sdo(O,add(p,v(0,0,-e))));h->n=norm(n);V D=sub(p,O->p);V q=v(dot(D,O->ax),dot(D,O->ay),dot(D,O->az));h->f0=.05f;h->ro=.05f;
  if(O->kind){h->alb=pip(q)?(O->col.x>.6f&&O->col.z>.5f?v(.02f,.02f,.03f):v(.86f,.84f,.8f)):O->col;}
  else{F a=fbm(q.x*.8f+3,q.y*.8f,q.z*.3f+O->col.x*9),b=fbm(q.x*1.15f+a*4,q.y*1.15f+a*5,5);F s=.5f+.5f*sinf(b*15+a*7+dot(d,O->ax)*3);h->alb=mix(mul(O->col,.5f),mix(O->col,v(.92f,.95f,.96f),.38f),s*s);}}
 return 1;}
static V bgA,bgB;
static V sky(V d){return mul(mix(bgA,bgB,ss(-.1f,.9f,d.y)),1);}
static F lightHit(V o,V d,F tm,V*e){for(int i=0;i<LN;i++){V n=cross(LU[i],LV[i]);F dn=dot(d,n);if(dn<=0)continue;F t=dot(sub(LP[i],o),n)/dn;if(t<1e-3f||t>tm)continue;V p=sub(add(o,mul(d,t)),LP[i]);F a=dot(p,LU[i])/dot(LU[i],LU[i]),b=dot(p,LV[i])/dot(LV[i],LV[i]);if(fabsf(a)<1&&fabsf(b)<1){*e=mul(LE[i],ss(1,.75f,fabsf(a))*ss(1,.75f,fabsf(b)));return t;}}return 0;}
static V trace(V o,V d){V L=v(0,0,0),T=v(1,1,1);int spec=0;for(int b=0;b<5;b++){Hit h;int ok=isect(o,d,&h,0,1e4f);V e;if(spec&&lightHit(o,d,ok?h.t:1e4f,&e)){V c=had(T,e);F m=fmaxf(c.x,fmaxf(c.y,c.z));if(m>9)c=mul(c,9/m);return add(L,c);}
 if(!ok)return add(L,had(T,sky(d)));V p=add(o,mul(d,h.t));V n=h.n;F c=-dot(n,d);if(c<0.02f)c=.02f;F fr=powf(1-cl(c),5);V r=add(d,mul(n,2*c));int sp;
 if(h.metal){sp=1;T=had(T,mix(h.sc,v(1,1,1),fr));}else{F f=h.f0+(1-h.f0)*fr*(1-h.ro);F P=f<.15f?.15f:f>.9f?.9f:f;if(rnd()<P){sp=1;T=mul(T,f/P);}else{sp=0;T=mul(T,(1-f)/(1-P));}}
 V rv;do rv=v(2*rnd()-1,2*rnd()-1,2*rnd()-1);while(dot(rv,rv)>1);
 if(sp){d=norm(add(norm(r),mul(rv,h.ro)));if(dot(d,n)<=0)d=norm(r);spec=1;}
 else{T=had(T,h.alb);int i=rnd()*LN;if(i>=LN)i=LN-1;F a=2*rnd()-1,q=2*rnd()-1;V lp=add(LP[i],add(mul(LU[i],a),mul(LV[i],q)));V w=sub(lp,p);F D2=dot(w,w),D=sqrtf(D2);w=mul(w,1/D);V ln=cross(LU[i],LV[i]);F ar=4*sqrtf(dot(ln,ln));ln=norm(ln);F cs=dot(w,n),cl_=dot(w,ln);if(cs>0&&cl_>0){Hit x;V po=add(p,mul(n,2e-3f));if(!isect(po,w,&x,1,D-.01f))L=add(L,had(T,mul(LE[i],ss(1,.75f,fabsf(a))*ss(1,.75f,fabsf(q))*cs*cl_*ar*LN/(3.14159f*D2))));}
  d=norm(add(n,mul(norm(rv),.999f)));spec=0;}
 o=add(p,mul(n,2e-3f));if(b>2){F m=fmaxf(T.x,fmaxf(T.y,T.z));if(m<.05f)break;}}return L;}
static int W=1600,H=900,SP=16,TH=2;static float*img;static V ce,ct;static F fov,ap,fd;static int next;static pthread_mutex_t mu=PTHREAD_MUTEX_INITIALIZER;
static void*work(void*a){V f=norm(sub(ct,ce)),r=norm(cross(f,v(0,1,0))),u=cross(r,f);F tn=tanf(fov*.00872665f);for(;;){pthread_mutex_lock(&mu);int y=next++;pthread_mutex_unlock(&mu);if(y>=H)return 0;rs=y*7919u+12345u;for(int x=0;x<W;x++){V s=v(0,0,0);for(int k=0;k<SP;k++){F px=(2*(x+rnd())/W-1)*tn*W/H,py=(1-2*(y+rnd())/H)*tn;V d=norm(add(f,add(mul(r,px),mul(u,py))));V fp=add(ce,mul(d,fd/dot(d,f)));F q=6.2832f*rnd(),m=ap*sqrtf(rnd());V o=add(ce,add(mul(r,m*cosf(q)),mul(u,m*sinf(q))));V c=trace(o,norm(sub(fp,o)));F M=fmaxf(c.x,fmaxf(c.y,c.z));if(M>12)c=mul(c,12/M);if(M==M)s=add(s,c);}
 F*o=img+3*(y*W+x);o[0]=s.x/SP;o[1]=s.y/SP;o[2]=s.z/SP;}}}
static void frame(Obj*o,V n,V up){o->az=norm(n);o->ax=norm(cross(up,o->az));o->ay=cross(o->az,o->ax);}
static void light(int i,V p,V to,F w,F h,V e){V n=norm(sub(p,to));V u=norm(cross(fabsf(n.y)>.95f?v(1,0,0):v(0,1,0),n));V q=cross(n,u);LP[i]=p;LU[i]=mul(u,w);LV[i]=mul(q,h);LE[i]=e;if(dot(cross(LU[i],LV[i]),n)<0)LV[i]=mul(LV[i],-1);}
int main(int c,char**a){char*S=a[1];W=atoi(a[2]);H=atoi(a[3]);SP=atoi(a[4]);
 if(!strcmp(S,"wood")){FILE*f=fopen("wood.raw","wb");for(int y=0;y<H;y++)for(int x=0;x<W;x++){V q=wood(x*32.f/W+40,y*5.2f/H*1.f-2.6f);F o[3]={q.x*.85f,q.y*.8f,q.z*.8f};fwrite(o,4,3,f);}fclose(f);return 0;}
 img=malloc(12L*W*H);F x=-24;for(nf=0;nf<22;nf++){FX[nf]=x;x+=3.4f*powf(.965f,nf);}
 bgA=v(.02f,.018f,.02f);bgB=v(.10f,.10f,.12f);
 light(0,v(-9,11,-7),v(0,0,0),5,2.2f,v(15,13.6f,12));light(1,v(13,7,9),v(0,0,0),1.2f,6,v(8,9.5f,12));light(2,v(6,14,-10),v(2,0,0),7,.8f,v(13,12.6f,12));
 V blue=v(.05f,.42f,.62f),red=v(.72f,.035f,.03f),yel=v(.95f,.52f,.02f);
 if(!strcmp(S,"hero")){planeC=v(.52f,.014f,.012f);ob[0].p=v(3.1f,1.55f,.35f);ob[0].col=blue;frame(&ob[0],v(-.72f,.42f,.42f),v(.22f,.95f,-.18f));no=1;ce=v(-7.5f,4.3f,8.2f);ct=v(.3f,.35f,-.6f);fov=34;ap=.11f;fd=11.6f;}
 if(!strcmp(S,"macro")){planeC=v(.02f,.20f,.30f);ob[0].p=v(.6f,1.75f,.2f);ob[0].col=red;frame(&ob[0],v(-.8f,.25f,.5f),v(.10f,.95f,-.28f));no=1;ce=v(-6.4f,2.6f,5.6f);ct=v(.5f,.8f,-.5f);fov=31;ap=.10f;fd=8.9f;}
 if(!strcmp(S,"picks")){neck=0;planeC=v(.80f,.36f,.012f);V cs[5]={blue,red,v(.86f,.84f,.78f),v(.16f,.05f,.30f),v(.02f,.30f,.16f)};F px[5]={-4.4f,-1.5f,1.2f,3.9f,6.3f},pz[5]={.4f,-1.0f,.9f,-.9f,.7f},an[5]={.3f,-.5f,2.6f,.9f,-.2f};for(int i=0;i<5;i++){ob[i].p=v(px[i],PY+.1f,pz[i]);ob[i].col=cs[i];frame(&ob[i],v(.03f*(i-2),1,.02f),v(sinf(an[i]),0,-cosf(an[i])));}no=5;ce=v(-.6f,9.0f,10.5f);ct=v(1.0f,-.9f,-.55f);fov=19.5f;ap=.08f;fd=14.2f;light(0,v(-9,11,5),v(0,0,0),4,2.2f,v(17,15.5f,13.5f));light(2,v(3,12,-26),v(1,0,0),9,.6f,v(9,9,9));}
 if(!strcmp(S,"dice")){planeC=v(.02f,.018f,.022f);V cs[3]={red,v(.85f,.82f,.74f),v(.03f,.34f,.52f)};V ps[3]={v(-.9f,1.2f,-.7f),v(1.7f,1.2f,.75f),v(5.6f,1.2f,-.9f)};F r[3]={.5f,1.1f,.2f};for(int i=0;i<3;i++){ob[i].kind=1;ob[i].col=cs[i];ob[i].p=ps[i];frame(&ob[i],v(sinf(r[i]),0,cosf(r[i])),v(0,1,0));}no=3;ce=v(-6.5f,5.2f,8.0f);ct=v(.4f,.5f,-.2f);fov=36;ap=.1f;fd=11;}
 if(!strcmp(S,"pk")){neck=0;planeC=v(0,0,0);PY=-50;bgA=bgB=v(.05f,.05f,.06f);ob[0].p=v(0,0,0);ob[0].col=blue;frame(&ob[0],v(0,.02f,1),v(0,1,0));no=1;ce=v(0,0,40);ct=v(0,0,0);fov=5.3f;ap=0;fd=40;light(0,v(-5,7,9),v(0,0,0),4,3,v(9,9,9));light(1,v(7,-2,8),v(0,0,0),1.5f,5,v(5,6,7));light(2,v(0,12,4),v(0,0,0),6,1.5f,v(9,9,9));}
 if(!strcmp(S,"neck")){planeC=v(.03f,.027f,.032f);no=0;ce=v(-7.5f,4.3f,8.2f);ct=v(.3f,.2f,-.4f);fov=33;ap=.13f;fd=10.5f;}
 pthread_t t[8];for(int i=0;i<TH;i++)pthread_create(t+i,0,work,0);for(int i=0;i<TH;i++)pthread_join(t[i],0);
 char n[64];sprintf(n,"%s.raw",S);FILE*f=fopen(n,"wb");fwrite(img,4,3L*W*H,f);fclose(f);
 if(!strcmp(S,"pk")){f=fopen("pk.a","wb");F tn=tanf(fov*.00872665f)*40;for(int y=0;y<H;y++)for(int x=0;x<W;x++){int k=0;for(int j=0;j<16;j++){V q=v((2*(x+(j%4+.5f)/4)/W-1)*tn*W/H,(1-2*(y+(j/4+.5f)/4)/H)*tn,0);k+=sdPick(q)<0;}unsigned char b=k*255/16;fwrite(&b,1,1,f);}fclose(f);}
}
