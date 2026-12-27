// Finds all shortest solutions of every puzzle and measures each one. levels.py builds and runs this.
// Output, one JSON object per puzzle: s holds, for each solution, [surprise in bits, folds that leave no edge,
// decoy lines, sum of mirrorings over the edges, most times an edge was mirrored, untraced edges].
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
 // puzzles: set index par f1..f5 as line*2+side in this program's numbering comes from letters
 FILE*in=fopen(av[1],"r");static char set[20000],code[20000][12];static int id[20000],tc[20000];static uint64_t th[20000];int N=0;while(fscanf(in," %c %d %11s",&set[N],&id[N],code[N])==3)N++;
 static uint16_t tf[20000][5];for(int i=0;i<N;i++){int n=strlen(code[i])/2;Shape S=SQ,X;for(int k=0;k<n;k++){int p=code[i][2*k]-65,q=code[i][2*k+1]-65,o[3];mk(p%5,p/5,q%5,q/5,o);int l=lineidx(o[0],o[1],o[2]);double v=LN[l][0]*(p/5-q/5)+LN[l][1]*(q%5-p%5);tf[i][k]=l*2+(v>0?0:1);if(!fold(&S,tf[i][k],&X,-9,1)){fprintf(stderr,"illegal %s\n",code[i]);return 1;}S=X;}Seg s[200];uint64_t h[8];hash8(s,outline(&S,s),h);th[i]=mn(h);tc[i]=n<5?look(th[i]):-1;if(n<5&&(tc[i]<0||C[tc[i]].d!=n)){fprintf(stderr,"minimum differs %s\n",code[i]);}if(n==5&&look(th[i])>=0)fprintf(stderr,"minimum below 5 %s\n",code[i]);}
 // 5-fold puzzles: run through every 4-fold shape once and keep the folds that land on one of them
 static int H5[1<<16];memset(H5,255,sizeof H5);for(int i=0;i<N;i++)if(strlen(code[i])==10){int c=look(th[i]);(void)c;int k=th[i]&65535;while(H5[k]>=0)k=(k+1)&65535;H5[k]=i;}
 Edge*E5=malloc(sizeof(Edge)*4000000);size_t N5=0;double t0=omp_get_wtime();
 #pragma omp parallel for schedule(dynamic,500)
 for(int p=a;p<b;p++){Shape S,X;build(C[p].f,4,&S);for(int f=0;f<280;f++){if(!fold(&S,f,&X,-9,1))continue;Seg s[200];uint64_t h[8];hash8(s,outline(&X,s),h);uint64_t m=mn(h);int k=m&65535;while(H5[k]>=0&&th[H5[k]]!=m)k=(k+1)&65535;if(H5[k]>=0){
  #pragma omp critical
  {E5[N5].c=H5[k];E5[N5].p=p;E5[N5++].f=f;}}}}
 fprintf(stderr,"5-fold pass %.0f s, %zu ways in\n",omp_get_wtime()-t0,N5);
 qsort(ED,NE,sizeof(Edge),ecmp);qsort(E5,N5,sizeof(Edge),ecmp);first=malloc(sizeof(int)*(NC+1));for(int i=0;i<NC;i++)first[i]=NE;for(int i=(int)NE-1;i>=0;i--)first[ED[i].c]=i;static int f5[20000];for(int i=0;i<N;i++)f5[i]=N5;for(int i=(int)N5-1;i>=0;i--)f5[E5[i].c]=i;
 FILE*out=fopen(av[2],"w");int done=0;
 #pragma omp parallel for schedule(dynamic,20)
 for(int i=0;i<N;i++){int n=strlen(code[i])/2;Shape T,X,Y;build(tf[i],n,&T);Seg ts[200],s[200];int nt=outline(&T,ts);uint64_t ht[8],h[8];hash8(ts,nt,ht);Path*so=malloc(sizeof(Path)*CAP),*q=malloc(sizeof(Path)*CAP);int k=0;
  if(n<5){int c=tc[i],m=paths(c,q);build(C[c].f,n,&X);hash8(s,outline(&X,s),h);for(int g=0;g<8;g++)if(h[g]==ht[0])for(int j=0;j<m;j++){Path z;for(int u=0;u<n;u++)z.f[u]=SF[g][q[j].f[u]];k=addp(so,k,&z,n);}}
  else for(size_t e=f5[i];e<N5&&E5[e].c==i;e++){int m=paths(E5[e].p,q);build(C[E5[e].p].f,4,&X);fold(&X,E5[e].f,&Y,-9,1);hash8(s,outline(&Y,s),h);for(int g=0;g<8;g++)if(h[g]==ht[0])for(int j=0;j<m;j++){Path z;for(int u=0;u<4;u++)z.f[u]=SF[g][q[j].f[u]];z.f[4]=SF[g][E5[e].f];k=addp(so,k,&z,5);}}
  uint8_t tm[G*G],mm[G*G];mask(&T,tm);double per=0;for(int j=0;j<nt;j++)per+=hypot(ts[j].b.x-ts[j].a.x,ts[j].b.y-ts[j].a.y);char edge[140]={0};for(int l=0;l<140;l++)for(int j=0;j<nt;j++)if(onl(l,ts[j].a)&&onl(l,ts[j].b))edge[l]=1;
  int nr=0,cr=256;Rk*R=malloc(sizeof(Rk)*cr);char*buf=malloc(400+k*90);int bl=0;
  for(int z=0;z<k;z++){Shape S=SQ;double bits=0;int rk[5];for(int u=0;u<n;u++){hash8(s,outline(&S,s),h);int w=0;while(w<nr&&R[w].h!=h[0])w++;
    if(w==nr){if(nr==cr)R=realloc(R,sizeof(Rk)*(cr*=2));double v[280];for(int f=0;f<280;f++){v[f]=-9;if(!fold(&S,f,&X,-9,1))continue;mask(&X,mm);int I=0,U=0;for(int t=0;t<G*G;t++){I+=mm[t]&tm[t];U+=mm[t]|tm[t];}int m=outline(&X,s);v[f]=(double)I/U+.35*shared(s,m,ts,nt)/per+(edge[f/2]?.12:0);}for(int f=0;f<280;f++){int c=1,t=0;for(int g=0;g<280;g++)if(g!=f){if(v[g]>v[f]+1e-6)c++;else if(v[g]>v[f]-1e-6)t++;}R[w].r[f]=c+t/2.;}R[w].h=h[0];nr++;}
    rk[u]=lround(R[w].r[so[z].f[u]]);bits+=log2(R[w].r[so[z].f[u]]);fold(&S,so[z].f[u],&X,-9,1);S=X;}
   // what the target shows of this solution
   Shape L=SQ;for(int u=0;u<n;u++){fold(&L,so[z].f[u],&X,u,0);L=X;}int hid=0,dec=0,ms=0,mx=0,unt=0;for(int u=0;u<n;u++){int l=so[z].f[u]/2;if(!edge[l])hid++;}
   for(int j=0;j<nt;j++){P a=ts[j].a,b=ts[j].b,c={(a.x+b.x)/2+(b.x-a.x)*.013,(a.y+b.y)/2+(b.y-a.y)*.013};double dx=b.x-a.x,dy=b.y-a.y,len=hypot(dx,dy);int best=99,lab=-9;for(int p=0;p<L.m;p++)for(int e=0;e<L.p[p].n;e++){P u=L.p[p].v[e],v=L.p[p].v[(e+1)%L.p[p].n];double ex=v.x-u.x,ey=v.y-u.y,el=hypot(ex,ey);if(el<1e-6||fabs(ex*(c.y-u.y)-ey*(c.x-u.x))/el>1e-6)continue;double t=(ex*(c.x-u.x)+ey*(c.y-u.y))/el/el;if(t<-1e-6||t>1+1e-6||fabs(ex*dy-ey*dx)/el/len>1e-6)continue;if(L.p[p].dep[e]<best){best=L.p[p].dep[e];lab=L.p[p].lab[e];}}
    if(best==99){unt++;continue;}ms+=best;if(best>mx)mx=best;int border=(fabs(a.x)<1e-6&&fabs(b.x)<1e-6)||(fabs(a.x-4)<1e-6&&fabs(b.x-4)<1e-6)||(fabs(a.y)<1e-6&&fabs(b.y)<1e-6)||(fabs(a.y-4)<1e-6&&fabs(b.y-4)<1e-6);
    if(!border)for(int l=0;l<140;l++)if(onl(l,a)&&onl(l,b)){int cs=0;for(int u=0;u<n;u++)if(so[z].f[u]/2==l)cs=1;if(!cs)dec++;}}
   bl+=sprintf(buf+bl,"%s[%.2f,%d,%d,%d,%d,%d]",z?",":"",bits,hid,dec,ms,mx,unt);}
  #pragma omp critical
  {fprintf(out,"{\"k\":\"%c\",\"id\":%d,\"code\":\"%s\",\"n\":%d,\"edges\":%d,\"sols\":%d,\"s\":[%s]}\n",set[i],id[i],code[i],n,nt,k,buf);if(++done%2000==0)fprintf(stderr,"scored %d\n",done);}
  free(so);free(q);free(R);free(buf);}
 fclose(out);return 0;}
