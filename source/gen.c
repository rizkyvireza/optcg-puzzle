#define TTB 24
#include "engine.c"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
static u64 rs;static u32 rnd(u32 n){rs^=rs<<13;rs^=rs>>7;rs^=rs<<17;return (rs>>20)%n;}
/* Bandai recommended lists: code,copies */
static const u8 D0[]={C_OP18_084,4,C_OP18_085,4,C_OP17_074,4,C_OP18_064,3,C_OP18_083,4,C_OP13_091,1,C_OP18_088,3,C_OP18_119,4,C_OP18_093,6,C_OP18_065,4,C_OP13_096,2,C_OP18_095,3,C_OP18_096,4,C_OP18_097,4,0};
static const u8 D1[]={C_OP18_110,4,C_OP18_105,4,C_OP17_109,4,C_EB04_058,4,C_OP18_109,2,C_OP18_100,4,C_OP18_103,4,C_OP18_099,4,C_OP18_098,1,C_OP18_104,1,C_OP18_106,1,C_OP18_111,1,C_OP18_112,1,C_OP18_113,4,C_OP16_119,3,C_OP18_101,2,C_OP18_107,2,C_OP18_116,2,C_OP18_117,2,0};
static const u8 D2[]={C_OP17_040,4,C_OP17_042,2,C_OP17_044,2,C_OP17_045,4,C_OP17_046,4,C_OP17_048,4,C_OP17_049,4,C_OP17_050,4,C_OP17_054,4,C_OP17_055,4,C_OP17_056,4,C_OP17_057,2,C_OP17_118,4,0};
static const u8*DK[3]={D0,D1,D2};
static int deal(St*s,int p,int L,int nl,int nh,int nb,int nt,int don,int rest){Pl*q=&s->P[p];u8 d[60];int n=0;for(const u8*x=DK[L];*x;x+=2)for(int i=0;i<x[1];i++)d[n++]=x[0];
 for(int i=n-1;i>0;i--){int j=rnd(i+1);u8 t=d[i];d[i]=d[j];d[j]=t;}
 q->ld.card=L+1;q->ld.uid=p+1;q->dd=10-don;q->da=don;
 /* board: characters that could already have been paid for */
 int spent=0,b=0;for(int i=0;i<n&&b<nb;i++)if(K[d[i]].type==1&&K[d[i]].cost<=don-1&&spent+K[d[i]].cost<=don+6&&K[d[i]].cost>=(L==0?1:2)){spent+=K[d[i]].cost;Ch*h=&q->ch[q->nch++];h->card=d[i];h->uid=s->nuid++;h->rested=rest&&rnd(100)<45;memmove(d+i,d+i+1,n-i-1);n--;i--;b++;}
 if(b<nb)return 0;
 for(int i=0;i<n;i++)if(K[d[i]].type==3&&rnd(100)<14){q->stage=d[i];memmove(d+i,d+i+1,n-i-1);n--;break;}
 for(int i=0;i<nl;i++)q->life[q->nlife++]=d[--n];for(int i=0;i<nh;i++)hadd(q,d[--n]);for(int i=0;i<nt;i++)tadd(q,d[--n]);
 if(n>38)n=38;for(int i=0;i<n;i++)q->deck[q->ndeck++]=d[i];return 1;}
static u64 T1n,T3n;
/* share of loosely sensible random lines that keep the win alive */
static int survive(St s,u64 b,int N){int ok=0;for(int k=0;k<N;k++){St c=s;int good=1;for(int g=0;g<80&&!c.over;g++){Mv m[256];int n=legal(&c,m,0);
   if(who(&c)==0){int i=rnd(n);if(m[i].op==END&&n>1&&rnd(3))i=rnd(n-1);apply(&c,m[i]);if(query(&c,b)!=1){good=0;break;}if(c.turn!=0||c.tn>0)break;}
   else{int best=0;u64 bn=0;for(int i=0;i<n;i++){St d=c;apply(&d,m[i]);int r=query(&d,b);if(r!=1){best=i;break;}if(nodes>bn){bn=nodes;best=i;}}apply(&c,m[best]);if(c.turn!=0)break;}}
  ok+=good&&c.over!=2;}return ok;}
/* straightforward plan: swing everything at the leader, biggest DON on the last hit */
static int naive(St s,u64 b){St c=s;for(int g=0;g<80&&!c.over&&c.tn==0;g++){Mv m[256];int n=legal(&c,m,0);if(who(&c)==0){int bi=-1,bv=-999;for(int i=0;i<n;i++){int v=0;if(m[i].op==ATK)v=(isL(m[i].b)?500:0)-m[i].c;else if(m[i].op==PLAY)v=100+K[m[i].a].cost;else if(m[i].op==YES||m[i].op==PICK||m[i].op==TGT)v=90;else if(m[i].op==END)v=-100;if(v>bv){bv=v;bi=i;}}apply(&c,m[bi]);}
   else{int best=0;for(int i=0;i<n;i++){St d=c;apply(&d,m[i]);if(query(&d,b)!=1){best=i;break;}}apply(&c,m[best]);}}
 if(c.over)return c.over==1;return query(&c,b)==1;}
static void prof(void){for(int sz=0;sz<3;sz++){int done=0,win=0,ab=0;u64 tot=0;memset(ntn,0,sizeof ntn);clock_t c0=clock();for(int k=0;k<40;){St s;memset(&s,0,sizeof s);s.horizon=3;s.nuid=10;int don=5+rnd(3)+sz,od=don-1+rnd(2);int A=rnd(3),O=rnd(3);if(!deal(&s,0,A,1+rnd(2),2+sz,1+rnd(2),8,don,0)||!deal(&s,1,O,1+rnd(2),1+sz,1+rnd(2),8,od,1))continue;s.P[1].dr=s.P[1].da;s.P[1].da=0;k++;St z=s;z.horizon=1;if(query(&z,2000000))continue;int r=query(&s,6000000);tot+=nodes;if(r==2)ab++;else{done++;win+=r;}}printf("size %d solved %d win %d abort %d  %.1fs nodes %llu by turn %llu %llu %llu\n",sz,done,win,ab,(double)(clock()-c0)/CLOCKS_PER_SEC,tot,ntn[0],ntn[1],ntn[2]);}}
static u64 BT[1u<<24];static long bn;static int babort;
static int brute(St*s){if(s->over)return s->over==1;if(babort||++bn>6000000){babort=1;return 0;}u64 h=hash(s)|2;u64*t=&BT[(h>>1)&((1u<<24)-1)];if((*t|1)==(h|1))return *t&1;
 Mv m[256];int n=legal(s,m,1),p=who(s),r=p!=0;for(int i=0;i<n;i++){St c=*s;apply(&c,m[i]);int w=brute(&c);if(babort)return 0;if(p==0&&w){r=1;break;}if(p==1&&!w){r=0;break;}}*t=(h&~1ull)|r;return r;}
static void cross(int secs){time_t t0=time(0);long n=0,bad=0,sk=0,y=0;while(time(0)-t0<secs){St s;memset(&s,0,sizeof s);s.horizon=1;s.nuid=10;int A=rnd(3),O=rnd(3);int don=3+rnd(4);if(!deal(&s,0,A,rnd(3),2+rnd(2),1+rnd(2),4+rnd(9),don,0)||!deal(&s,1,O,rnd(3),rnd(4),1+rnd(2),4+rnd(9),don,1))continue;s.P[1].da=rnd(3);s.P[1].dr=don-s.P[1].da;fast=0;bn=0;babort=0;int b=brute(&s);if(babort){sk++;continue;}int f=query(&s,20000000);n++;y+=b;if(f!=b){bad++;if(bad<4){printf("MISMATCH fast %d brute %d: ",f,b);for(unsigned i=0;i<sizeof s;i++)printf("%02x",((u8*)&s)[i]);printf("\n");}}}printf("cross-check: %ld boards (%ld winnable), %ld disagreements, %ld too big\n",n,y,bad,sk);}
int main(int ac,char**av){if(ac==3){rs=strtoull(av[1],0,10)*0x9e3779b97f4a7c15ull|1;cross(atoi(av[2]));return 0;}if(ac==2){rs=strtoull(av[1],0,10)*0x9e3779b97f4a7c15ull|1;prof();return 0;}rs=strtoull(av[1],0,10)*0x9e3779b97f4a7c15ull|1;int secs=atoi(av[2]);u64 B1=2000000,B3=ac>3?strtoull(av[3],0,10):6000000;int only=ac>4?atoi(av[4]):-1;

 time_t t0=time(0);long tried=0,w1=0,n3=0,w3=0,ab=0,nv=0,out=0;int mode=ac>5?atoi(av[5]):1;(void)only;
 while(time(0)-t0<secs){St s;memset(&s,0,sizeof s);s.horizon=1;s.nuid=10;int A=only>=0?only:rnd(3),O=rnd(3);int don=6+rnd(mode==1?5:4);int od=don-1+rnd(2);if(od>10)od=10;
  int ml=mode==1?rnd(4):1+rnd(3),ol=mode==1?rnd(4):rnd(3);
  if(!deal(&s,0,A,ml,mode==1?3+rnd(3):2+rnd(3),1+rnd(3),4+rnd(A==0?12:7),don,0))continue;
  if(!deal(&s,1,O,ol,mode==1?1+rnd(4):1+rnd(3),1+rnd(mode==1?3:2),4+rnd(O==0?12:7),od,1))continue;
  Pl*e=&s.P[1];int act=rnd(100)<55?0:1+rnd(2);e->dr=e->da-act;e->da=act;e->ld.rested=rnd(100)<70;
  if(hopeless(&s))continue; /* lethal must at least look possible */
  tried++;if(tried%1024==0){memset(TT,0,sizeof TT);memset(hist,0,sizeof hist);}
  int r=query(&s,B1);if(r==2){ab++;continue;}
  if(mode==1){if(!r)continue;w1++;if(naive(s,B1)){nv++;continue;}int sv=survive(s,B1,24);if(sv>5)continue;
    St c=s;c.horizon=3;Mv v={END,0,0,0};apply(&c,v);int wt=query(&c,B3);if(wt==1)continue;memset(TT,0,sizeof TT);memset(hist,0,sizeof hist);query(&s,B1*4);printf("1 %d 24 %llu %d ",sv,nodes,wt);s.horizon=3;}
  else{if(r)continue;s.horizon=3;n3++;r=query(&s,B3);if(r==2){ab++;continue;}if(!r)continue;w3++;if(naive(s,B3)){nv++;continue;}int sv=survive(s,B3,16);if(sv>4)continue;
    memset(TT,0,sizeof TT);memset(hist,0,sizeof hist);if(query(&s,B3*2)!=1)continue;printf("3 %d 16 %llu 0 ",sv,nodes);}
  for(unsigned i=0;i<sizeof s;i++)printf("%02x",((u8*)&s)[i]);printf("\n");fflush(stdout);out++;}
 fprintf(stderr,"mode %d tried %ld win1 %ld | h3 %ld win3 %ld | abort %ld naivewin %ld | kept %ld\n",mode,tried,w1,n3,w3,ab,nv,out);}
