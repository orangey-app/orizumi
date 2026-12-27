// Looks for new Master puzzles: random 5-fold shapes that no 4 folds reach, with at least two folds that leave
// no edge in the outline and an edge that was mirrored three times or more.
// Build:  gcc -O3 -march=native -ffast-math -fno-finite-math-only -fopenmp -w generate.c -o generate -lm
// Run:    OMP_STACKSIZE=64M ./generate 1000 new.txt known.txt      (after ulimit -s unlimited; needs about 1 GB)
// known.txt lists the puzzles to avoid, as levels.py --list prints them. Each line of new.txt is one puzzle:
// five folds, each as a b c side for the line a*x + b*y = c, which Code.write in src/codec.js turns into letters.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <omp.h>
#define E 1e-7
#define MV 14
#define MP 40
typedef struct{double x,y;}P; typedef struct{int n;P v[MV];int8_t lab[MV],dep[MV];}Poly; typedef struct{int m;Poly p[MP];}Shape; typedef struct{P a,b;}Seg;
static double LN[140][3],LH[140];static int NL=0;
static int gcd(int a,int b){return b?gcd(b,a%b):abs(a);}
static int lineidx(int a,int b,int c){for(int i=0;i<NL;i++)if(LN[i][0]==a&&LN[i][1]==b&&LN[i][2]==c)return i;return -1;}
static void mk(int px,int py,int qx,int qy,int*o){int a=qy-py,b=px-qx,g=gcd(a,b);a/=g;b/=g;if(a<0||(a==0&&b<0)){a=-a;b=-b;}o[0]=a;o[1]=b;o[2]=a*px+b*py;}
static double area(const Poly*p){double s=0;for(int i=0;i<p->n;i++){P a=p->v[i],b=p->v[(i+1)%p->n];s+=a.x*b.y-b.x*a.y;}return s/2;}
// label of the edge leaving vertex i: -1..-4 sheet sides, 0.. crease number; dep: reflections since it was made
static int clip(const Poly*p,int l,int s,Poly*o,int step){double d[MV];int n=p->n;for(int i=0;i<n;i++){double v=s*(LN[l][0]*p->v[i].x+LN[l][1]*p->v[i].y-LN[l][2])/LH[l];d[i]=fabs(v)<E?0:v;}o->n=0;
 for(int i=0;i<n;i++){int j=(i+1)%n;if(d[i]>=0){o->v[o->n]=p->v[i];if(d[i]==0&&d[j]<0){o->lab[o->n]=step;o->dep[o->n]=0;}else{o->lab[o->n]=p->lab[i];o->dep[o->n]=p->dep[i];}o->n++;}
  if((d[i]>0&&d[j]<0)||(d[i]<0&&d[j]>0)){double t=d[i]/(d[i]-d[j]);P q={p->v[i].x+t*(p->v[j].x-p->v[i].x),p->v[i].y+t*(p->v[j].y-p->v[i].y)};o->v[o->n]=q;if(d[i]>0){o->lab[o->n]=step;o->dep[o->n]=0;}else{o->lab[o->n]=p->lab[i];o->dep[o->n]=p->dep[i];}o->n++;}}
 return o->n>=3&&area(o)>E;}
static void refl(Poly*p,int l){double nn=LH[l]*LH[l];Poly q;q.n=p->n;for(int i=0;i<p->n;i++){int j=p->n-1-i;double k=2*(LN[l][0]*p->v[i].x+LN[l][1]*p->v[i].y-LN[l][2])/nn;q.v[j].x=p->v[i].x-k*LN[l][0];q.v[j].y=p->v[i].y-k*LN[l][1];}
 for(int i=0;i<p->n;i++){int j=(p->n-2-i+p->n)%p->n;q.lab[j]=p->lab[i];q.dep[j]=p->dep[i]+1;}*p=q;}
static int inside(P p,const Poly*q){for(int i=0;i<q->n;i++){P a=q->v[i],b=q->v[(i+1)%q->n];if((b.x-a.x)*(p.y-a.y)-(b.y-a.y)*(p.x-a.x)<-4*E)return 0;}return 1;}
static int fold(const Shape*S,int f,Shape*o,int step,int prune){int l=f/2,s=f&1?-1:1;Poly t;double nn=LH[l]*LH[l];int hk=0,hf=0;
 for(int i=0;i<S->m;i++)for(int j=0;j<S->p[i].n;j++){P v=S->p[i].v[j];double d=LN[l][0]*v.x+LN[l][1]*v.y-LN[l][2];if(d*s>E*LH[l]){hf=1;double x=v.x-2*d*LN[l][0]/nn,y=v.y-2*d*LN[l][1]/nn;if(x<-E||x>4+E||y<-E||y>4+E)return 0;}else if(d*s<-E*LH[l])hk=1;}
 if(!hk||!hf)return 0;o->m=0;int k=0;for(int i=0;i<S->m;i++)if(clip(&S->p[i],l,-s,&t,step))o->p[o->m++]=t,k++;int fl=0;for(int i=0;i<S->m;i++)if(clip(&S->p[i],l,s,&t,step)){refl(&t,l);if(step>=0)for(int q=0;q<t.n;q++)if(t.lab[q]==step)t.dep[q]=0;o->p[o->m++]=t;fl++;}
 if(!k||!fl)return 0;
 if(prune){double A[MP];int id[MP];for(int i=0;i<o->m;i++){A[i]=area(&o->p[i]);id[i]=i;}for(int i=1;i<o->m;i++)for(int j=i;j>0&&A[id[j]]>A[id[j-1]];j--){int z=id[j];id[j]=id[j-1];id[j-1]=z;}
  Shape q;q.m=0;for(int i=0;i<o->m;i++){Poly*c=&o->p[id[i]];int in=0;for(int j=0;j<q.m&&!in;j++){int a=1;for(int v=0;v<c->n&&a;v++)a=inside(c->v[v],&q.p[j]);in=a;}if(!in)q.p[q.m++]=*c;}
  o->m=q.m;memcpy(o->p,q.p,sizeof(Poly)*q.m);}
 return 1;}
static int cover(P a,double ux,double uy,double L,const Poly*Q,double*c){double lo=0,hi=L;for(int i=0;i<Q->n;i++){P p=Q->v[i],q=Q->v[(i+1)%Q->n];double ex=q.x-p.x,ey=q.y-p.y,h=sqrt(ex*ex+ey*ey);if(h<E)continue;double d0=(ex*(a.y-p.y)-ey*(a.x-p.x))/h,dd=(ex*uy-ey*ux)/h;
  if(fabs(dd)<1e-9){if(d0<-E)return 0;if(d0<E&&ex*ux+ey*uy>0)return 0;}else{double t=-d0/dd;if(dd>0){if(t>lo)lo=t;}else if(t<hi)hi=t;}if(hi-lo<E)return 0;}c[0]=lo;c[1]=hi;return 1;}
static int outline(const Shape*S,Seg*out){struct{double ux,uy,off,a,b;}v[400];int n=0;for(int i=0;i<S->m;i++){const Poly*p=&S->p[i];for(int e=0;e<p->n;e++){P a=p->v[e],b=p->v[(e+1)%p->n];double dx=b.x-a.x,dy=b.y-a.y,L=sqrt(dx*dx+dy*dy);if(L<E)continue;double ux=dx/L,uy=dy/L,iv[40][2];int k=1;iv[0][0]=0;iv[0][1]=L;
   for(int j=0;j<S->m&&k;j++)if(j!=i){double c[2];if(!cover(a,ux,uy,L,&S->p[j],c))continue;double w[40][2];int m=0;for(int z=0;z<k;z++){double x=iv[z][0],y=iv[z][1];if(c[0]-x>E){w[m][0]=x;w[m++][1]=y<c[0]?y:c[0];}if(y-c[1]>E){w[m][0]=x>c[1]?x:c[1];w[m++][1]=y;}}memcpy(iv,w,sizeof(double)*2*m);k=m;}
   double off=ux*a.y-uy*a.x,t0=ux*a.x+uy*a.y;for(int z=0;z<k&&n<400;z++){v[n].ux=ux;v[n].uy=uy;v[n].off=off;v[n].a=t0+iv[z][0];v[n++].b=t0+iv[z][1];}}}
 char u[400]={0};int m=0;for(int i=0;i<n;i++){if(u[i])continue;int g[400],k=0;for(int j=i;j<n;j++)if(!u[j]&&fabs(v[j].ux-v[i].ux)<1e-6&&fabs(v[j].uy-v[i].uy)<1e-6&&fabs(v[j].off-v[i].off)<1e-6){u[j]=1;int z=k++;while(z>0&&v[g[z-1]].a>v[j].a){g[z]=g[z-1];z--;}g[z]=j;}
  double A=v[g[0]].a,B=v[g[0]].b,ux=v[i].ux,uy=v[i].uy,of=v[i].off;for(int z=1;z<=k;z++){if(z<k&&v[g[z]].a<=B+1e-6){if(v[g[z]].b>B)B=v[g[z]].b;continue;}out[m].a.x=ux*A-uy*of;out[m].a.y=uy*A+ux*of;out[m].b.x=ux*B-uy*of;out[m++].b.y=uy*B+ux*of;if(z<k){A=v[g[z]].a;B=v[g[z]].b;}}}
 return m;}
static inline uint64_t mix(uint64_t x){x^=x>>30;x*=0xbf58476d1ce4e5b9ULL;x^=x>>27;x*=0x94d049bb133111ebULL;return x^(x>>31);}
#define RR(v) ((uint64_t)llround(((v)+.0123)*123456.789))
// hashes of the outline under the 8 symmetries (same order as SYM in engine.js)
static void hash8(const Seg*s,int n,uint64_t*h){memset(h,0,64);for(int i=0;i<n;i++){uint64_t ax=RR(s[i].a.x),ay=RR(s[i].a.y),bx=RR(s[i].b.x),by=RR(s[i].b.y),Ax=RR(4-s[i].a.x),Ay=RR(4-s[i].a.y),Bx=RR(4-s[i].b.x),By=RR(4-s[i].b.y);
  uint64_t q[8][4]={{ax,ay,bx,by},{Ay,ax,By,bx},{Ax,Ay,Bx,By},{ay,Ax,by,Bx},{Ax,ay,Bx,by},{ax,Ay,bx,By},{ay,ax,by,bx},{Ay,Ax,By,Bx}};
  for(int g=0;g<8;g++){uint64_t u=mix(q[g][0]<<24^q[g][1]),v=mix(q[g][2]<<24^q[g][3]);h[g]+=mix(u+v)+mix((u^v)*0x9E3779B97F4A7C15ULL);}}}
static uint64_t mn(const uint64_t*h){uint64_t m=h[0];for(int i=1;i<8;i++)if(h[i]<m)m=h[i];return m;}
static P sym(P p,int g){double x=p.x,y=p.y;switch(g){case 1:return(P){4-y,x};case 2:return(P){4-x,4-y};case 3:return(P){y,4-x};case 4:return(P){4-x,y};case 5:return(P){x,4-y};case 6:return(P){y,x};case 7:return(P){4-y,4-x};}return p;}
static int SF[8][280];
static void symfolds(){for(int g=0;g<8;g++)for(int l=0;l<140;l++){int pt[25][2],k=0;for(int i=0;i<25;i++)if(LN[l][0]*(i%5)+LN[l][1]*(i/5)==LN[l][2]){pt[k][0]=i%5;pt[k++][1]=i/5;}P a=sym((P){pt[0][0],pt[0][1]},g),b=sym((P){pt[1][0],pt[1][1]},g);int o[3];mk(lround(a.x),lround(a.y),lround(b.x),lround(b.y),o);int m=lineidx(o[0],o[1],o[2]);P c=sym((P){pt[0][0]+LN[l][0],pt[0][1]+LN[l][1]},g);int pos=LN[m][0]*c.x+LN[m][1]*c.y>LN[m][2];SF[g][l*2]=m*2+!pos;SF[g][l*2+1]=m*2+pos;}}
static const Shape SQ={1,{{4,{{0,0},{4,0},{4,4},{0,4}},{-1,-2,-3,-4},{0,0,0,0}}}};
static void build(const uint16_t*f,int n,Shape*S){Shape t;*S=SQ;for(int i=0;i<n;i++){if(!fold(S,f[i],&t,-9,1)){fprintf(stderr,"bad path\n");exit(1);}*S=t;}}
// classes
typedef struct{uint64_t h;uint16_t f[4];uint8_t d;}Cls;static Cls*C;static int NC=0;static int*HT;static const int HM=(1<<23)-1;
static int look(uint64_t h){int i=h&HM;while(HT[i]>=0){if(C[HT[i]].h==h)return HT[i];i=(i+1)&HM;}return -1;}
static void put(uint64_t h,int c){int i=h&HM;while(HT[i]>=0)i=(i+1)&HM;HT[i]=c;}
typedef struct{int c,p;uint16_t f;}Edge;static Edge*ED;static size_t NE=0;static int*first;
static int ecmp(const void*a,const void*b){const Edge*x=a,*y=b;return x->c!=y->c?(x->c>y->c)-(x->c<y->c):x->p!=y->p?(x->p>y->p)-(x->p<y->p):x->f-y->f;}
#define CAP 3000
typedef struct{uint16_t f[5];}Path;
static int addp(Path*o,int n,const Path*q,int len){for(int i=0;i<n;i++)if(!memcmp(o[i].f,q->f,2*len))return n;if(n<CAP)o[n++]=*q;return n;}
static int paths(int c,Path*o){int d=C[c].d;if(d==0)return 1;Shape R,X,Y;build(C[c].f,d,&R);Seg s[200];uint64_t hr[8],h[8];hash8(s,outline(&R,s),hr);int n=0;Path*q=malloc(sizeof(Path)*CAP);
 for(int e=first[c];e<(int)NE&&ED[e].c==c;e++){int p=ED[e].p,k;if(d==1){k=1;memset(q,0,sizeof(Path));}else k=paths(p,q);build(C[p].f,d-1,&X);fold(&X,ED[e].f,&Y,-9,1);hash8(s,outline(&Y,s),h);
  for(int g=0;g<8;g++)if(h[g]==hr[0])for(int i=0;i<k;i++){Path z;for(int j=0;j<d-1;j++)z.f[j]=SF[g][q[i].f[j]];z.f[d-1]=SF[g][ED[e].f];n=addp(o,n,&z,d);}}
 free(q);return n;}
#define G 40
static void mask(const Shape*S,uint8_t*m){memset(m,0,G*G);for(int i=0;i<S->m;i++){const Poly*p=&S->p[i];for(int a=0;a<G;a++)for(int b=0;b<G;b++){if(m[a*G+b])continue;double x=(a+.5)*4/G,y=(b+.5)*4/G;int ok=1;for(int e=0;e<p->n&&ok;e++){P u=p->v[e],v=p->v[(e+1)%p->n];ok=(v.x-u.x)*(y-u.y)-(v.y-u.y)*(x-u.x)>=0;}m[a*G+b]=ok;}}}
static double shared(const Seg*A,int na,const Seg*T,int nt){double s=0;for(int i=0;i<nt;i++){double dx=T[i].b.x-T[i].a.x,dy=T[i].b.y-T[i].a.y,L=sqrt(dx*dx+dy*dy),ux=dx/L,uy=dy/L;for(int j=0;j<na;j++){P a=A[j].a,b=A[j].b;if(fabs(ux*(a.y-T[i].a.y)-uy*(a.x-T[i].a.x))>1e-6||fabs(ux*(b.y-T[i].a.y)-uy*(b.x-T[i].a.x))>1e-6)continue;double lo=ux*(a.x-T[i].a.x)+uy*(a.y-T[i].a.y),hi=ux*(b.x-T[i].a.x)+uy*(b.y-T[i].a.y);if(lo<0)lo=0;if(hi>L)hi=L;if(hi-lo>1e-3)s+=hi-lo;}}return s;}
static int onl(int l,P p){return fabs(LN[l][0]*p.x+LN[l][1]*p.y-LN[l][2])<1e-6;}
typedef struct{uint64_t h;float r[280];}Rk;
int main(int ac,char**av){for(int i=0;i<25;i++)for(int j=i+1;j<25;j++){int o[3];mk(i%5,i/5,j%5,j/5,o);if(lineidx(o[0],o[1],o[2])<0){LN[NL][0]=o[0];LN[NL][1]=o[1];LN[NL][2]=o[2];LH[NL++]=hypot(o[0],o[1]);}}symfolds();
 C=malloc(sizeof(Cls)*2100000);HT=malloc(sizeof(int)*(HM+1));memset(HT,255,sizeof(int)*(size_t)(HM+1));ED=malloc(sizeof(Edge)*9000000);
 {Seg s[200];uint64_t h[8];hash8(s,outline(&SQ,s),h);C[0].h=mn(h);C[0].d=0;put(C[0].h,0);NC=1;}
 int a=0,b=1;for(int d=1;d<=4;d++){for(int p=a;p<b;p++){Shape S,X;build(C[p].f,d-1,&S);for(int f=0;f<280;f++){if(!fold(&S,f,&X,-9,1))continue;Seg s[200];uint64_t h[8];hash8(s,outline(&X,s),h);uint64_t m=mn(h);int c=look(m);if(c<0){c=NC++;C[c].h=m;C[c].d=d;memcpy(C[c].f,C[p].f,2*(d-1));C[c].f[d-1]=f;put(m,c);}if(C[c].d==d){ED[NE].c=c;ED[NE].p=p;ED[NE++].f=f;}}}a=b;b=NC;fprintf(stderr,"%d folds: %d shapes\n",d,b-a);}

 // random 5-fold shapes that pass the same looks filter as before, are not reachable in 4 folds, and whose edges were mirrored 3 times or more
 int want=atoi(av[1]);uint64_t*got=calloc(1<<20,8);int ng=0;FILE*out=fopen(av[2],"w");
 FILE*old=fopen(av[3],"r");char kk;int ii;char cc[16];while(fscanf(old," %c %d %15s",&kk,&ii,cc)==3)if(strlen(cc)==10){Shape S=SQ,X;for(int k=0;k<5;k++){int p=cc[2*k]-65,q=cc[2*k+1]-65,o[3];mk(p%5,p/5,q%5,q/5,o);int l=lineidx(o[0],o[1],o[2]);double v=LN[l][0]*(p/5-q/5)+LN[l][1]*(q%5-p%5);fold(&S,l*2+(v>0?0:1),&X,-9,1);S=X;}Seg s[200];uint64_t h[8];hash8(s,outline(&S,s),h);uint64_t m=mn(h);int k=m&1048575;while(got[k]&&got[k]!=m)k=(k+1)&1048575;got[k]=m;}
 #pragma omp parallel
 {uint64_t r=mix(omp_get_thread_num()*7919+20261219);
 while(ng<want){Shape S=SQ,X;uint16_t f[5];int n=0;while(n<5){r=mix(r+0x9E3779B97F4A7C15ULL);int c=r%280;if(fold(&S,c,&X,-9,1)){f[n++]=c;S=X;}}
  Seg s[200];int m=outline(&S,s);if(m>12||m<5)continue;double A=0;int bad=0,refl_=0,used=0;P ord[14];int cur=0;char u[200]={0};
  for(int k=0;k<m&&!bad;k++){ord[k]=s[cur].a;u[cur]=1;used++;double L=hypot(s[cur].b.x-s[cur].a.x,s[cur].b.y-s[cur].a.y);if(L<.4)bad=1;A+=(s[cur].a.x*s[cur].b.y-s[cur].b.x*s[cur].a.y)/2;int nx=-1,c=0;for(int j=0;j<m;j++)if(hypot(s[j].a.x-s[cur].b.x,s[j].a.y-s[cur].b.y)<1e-4){nx=j;c++;}if(c!=1){bad=1;break;}if(k<m-1&&u[nx]){bad=1;break;}if(k==m-1&&nx!=0)bad=1;cur=nx;}
  if(bad||A<2)continue;for(int k=0;k<m;k++){P a=ord[k],b=ord[(k+1)%m],c=ord[(k+2)%m];double ux=b.x-a.x,uy=b.y-a.y,vx=c.x-b.x,vy=c.y-b.y,cr=ux*vy-uy*vx;if(cr<0)refl_++;if(M_PI-fabs(atan2(cr,ux*vx+uy*vy))<.4)bad=1;}
  if(bad||refl_<2)continue;P q[14],h_[30];memcpy(q,ord,sizeof(P)*m);for(int i=1;i<m;i++)for(int j=i;j>0&&(q[j].x<q[j-1].x||(q[j].x==q[j-1].x&&q[j].y<q[j-1].y));j--){P t=q[j];q[j]=q[j-1];q[j-1]=t;}
  #define CR(o,a,b) ((a.x-o.x)*(b.y-o.y)-(a.y-o.y)*(b.x-o.x))
  int k=0;for(int i=0;i<m;i++){while(k>1&&CR(h_[k-2],h_[k-1],q[i])<=0)k--;h_[k++]=q[i];}for(int i=m-2,t=k+1;i>=0;i--){while(k>=t&&CR(h_[k-2],h_[k-1],q[i])<=0)k--;h_[k++]=q[i];}double H=0;for(int i=0;i<k-1;i++)H+=(h_[i].x*h_[i+1].y-h_[i+1].x*h_[i].y)/2;if(H-A<.4)continue;
  // how often the most-moved visible edge was mirrored, in this solution
  Shape L=SQ;for(int v=0;v<5;v++){fold(&L,f[v],&X,v,0);L=X;}int mx=0,hid=0;for(int v=0;v<5;v++){int e=0;for(int j=0;j<m;j++)if(onl(f[v]/2,s[j].a)&&onl(f[v]/2,s[j].b))e=1;hid+=!e;}
  for(int j=0;j<m;j++){P a=s[j].a,b=s[j].b,c={(a.x+b.x)/2+(b.x-a.x)*.013,(a.y+b.y)/2+(b.y-a.y)*.013};double dx=b.x-a.x,dy=b.y-a.y,len=hypot(dx,dy);int best=99;for(int p=0;p<L.m;p++)for(int e=0;e<L.p[p].n;e++){P u1=L.p[p].v[e],v1=L.p[p].v[(e+1)%L.p[p].n];double ex=v1.x-u1.x,ey=v1.y-u1.y,el=hypot(ex,ey);if(el<1e-6||fabs(ex*(c.y-u1.y)-ey*(c.x-u1.x))/el>1e-6)continue;double t=(ex*(c.x-u1.x)+ey*(c.y-u1.y))/el/el;if(t<-1e-6||t>1+1e-6||fabs(ex*dy-ey*dx)/el/len>1e-6)continue;if(L.p[p].dep[e]<best)best=L.p[p].dep[e];}if(best<99&&best>mx)mx=best;}
  if(mx<3||hid<2)continue;uint64_t h[8];hash8(s,m,h);uint64_t z=mn(h);if(look(z)>=0)continue;
  #pragma omp critical
  {int w=z&1048575;while(got[w]&&got[w]!=z)w=(w+1)&1048575;if(!got[w]&&ng<want){got[w]=z;ng++;for(int v=0;v<5;v++)fprintf(out,"%d %d %d %d%s",(int)LN[f[v]/2][0],(int)LN[f[v]/2][1],(int)LN[f[v]/2][2],f[v]&1?-1:1,v<4?" ":"\n");}}
 }}
 fclose(out);return 0;}
