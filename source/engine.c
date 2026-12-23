/* One Piece TCG puzzle engine. One file, used natively by the generator and as WebAssembly by the app. */
typedef unsigned char u8; typedef signed char i8; typedef unsigned int u32; typedef unsigned long long u64;
typedef struct {u8 type,cost,pow,ctr,fl,name,trig;} Card;
#include "cards.h"
#define HKG 1
#define CDR 2
#define CP 4
#define ROCKS 8
#define VA 16
#define FIVE 32
#define BIGMOM 64
#ifdef __wasm__
void*memcpy(void*d,const void*s,unsigned long n){u8*a=d;const u8*b=s;while(n--)*a++=*b++;return d;}
void*memset(void*d,int c,unsigned long n){u8*a=d;while(n--)*a++=c;return d;}
void*memmove(void*d,const void*s,unsigned long n){u8*a=d;const u8*b=s;if(a<b)while(n--)*a++=*b++;else{a+=n;b+=n;while(n--)*--a=*--b;}return d;}
#else
#include <string.h>
#endif
#define RUSH 1
#define BANISH 2
#define UNBLK 4
#define NEG 8
typedef struct {u8 card,uid,rested,don,played,kw,once,noatk;i8 pow,bpow;} Ch;            /* 10 bytes */
typedef struct {Ch ld;Ch ch[5];u8 nch,stage,strest,nhand,nlife,ndeck,da,dr,dd,ntr;
  u8 hand[24],life[12],lup[12],deck[40],tr[NC];} Pl;
typedef struct {u8 k,p,a,b,c;} Fr;
typedef struct {Pl P[2];u8 turn,tn,over,horizon,nuid,nf,bs,ba,bt,bused,blast,bpad;Fr f[24];} St;
/* bs: battle step 0 none 1 attacker effects 2 defender effects 3 block 4 counter 5 damage */
typedef struct {u8 op,a,b,c;} Mv;
enum{END,PLAY,ACT,ATK,DON,PASS,PICK,TGT,YES,REACT,BLOCK,CTR,OPT,LIFE};
enum{F_NONE,F_TRASH,F_LOOK,F_PT,F_REVIVE,F_TGT,F_CPLIFE,F_PH,F_LIN,F_OPTT,F_STREU,F_TRIG,F_TRASHCARD,F_SPT,F_LEAD,F_ORDER,F_FULL,F_REPL,F_ONPLAY,F_DMG,F_YN,F_PTSELF,F_DRAW,F_BC,F_REMOVE};
/* target modes */
enum{T_KO4B,T_KO5B,T_KO5,T_KOR6,T_KO2,T_BOT8,T_BOT5,T_HAND6,T_NOATK6,T_NOATKANY,T_NOATK7P,T_NOATK5P,T_POW3,T_RESTLC,T_RESTC,T_NEG};
enum{R_KO,R_BOT,R_HAND,R_TRASH};
enum{PT_HKG6,PT_SLEEP,PT_CD6};
enum{L_084,L_095,L_096,L_110,L_BM,L_TEACH};

static void push(St*s,int k,int p,int a,int b,int c){if(s->nf<24){Fr*f=&s->f[s->nf++];f->k=k;f->p=p;f->a=a;f->b=b;f->c=c;}}
static int dontot(Pl*q){int n=q->da+q->dr+q->ld.don;for(int i=0;i<q->nch;i++)n+=q->ch[i].don;return n;}
static void hadd(Pl*q,int c){int i=q->nhand;if(i>=24)return;q->nhand++;while(i>0&&q->hand[i-1]>c){q->hand[i]=q->hand[i-1];i--;}q->hand[i]=c;}
static int hdel(Pl*q,int c){for(int i=0;i<q->nhand;i++)if(q->hand[i]==c){memmove(q->hand+i,q->hand+i+1,q->nhand-i-1);q->hand[--q->nhand]=0;return 1;}return 0;}
static int hhas(Pl*q,int c){for(int i=0;i<q->nhand;i++)if(q->hand[i]==c)return 1;return 0;}
static void tadd(Pl*q,int c){q->tr[c]++;q->ntr++;}
static void tdel(Pl*q,int c){if(q->tr[c]){q->tr[c]--;q->ntr--;}}
static void chkdeck(St*s,int p){if(!s->P[p].ndeck&&!s->over)s->over=2-p;} /* over=1: player 0 wins, 2: player 1 wins */
static int dpop(St*s,int p){Pl*q=&s->P[p];if(!q->ndeck)return 0;int c=q->deck[0];q->ndeck--;memmove(q->deck,q->deck+1,q->ndeck);q->deck[q->ndeck]=0;chkdeck(s,p);return c;}
static void dbot(Pl*q,int c){if(q->ndeck<40)q->deck[q->ndeck++]=c;}
static void draw(St*s,int p,int n){while(n--&&!s->over){int c=dpop(s,p);if(c)hadd(&s->P[p],c);}}
static void lifetop(Pl*q,int c,int up){if(q->nlife>=12)return;memmove(q->life+1,q->life,q->nlife);memmove(q->lup+1,q->lup,q->nlife);q->life[0]=c;q->lup[0]=up;q->nlife++;}
static int lifepop(Pl*q){int c=q->life[0];q->nlife--;memmove(q->life,q->life+1,q->nlife);memmove(q->lup,q->lup+1,q->nlife);q->life[q->nlife]=0;q->lup[q->nlife]=0;return c;}
static void lifetrash(Pl*q){if(q->nlife)tadd(q,lifepop(q));}
static void decklife(St*s,int p){int c=dpop(s,p);if(c)lifetop(&s->P[p],c,0);}
static void donminus(Pl*q,int n){while(n--){if(q->dr)q->dr--;else if(q->da)q->da--;else{int g=0;for(int i=0;i<q->nch&&!g;i++)if(q->ch[i].don){q->ch[i].don--;g=1;}if(!g&&q->ld.don){q->ld.don--;g=1;}if(!g)return;}q->dd++;}}
static Ch* fnd(St*s,int uid,int*pp){for(int p=0;p<2;p++){Pl*q=&s->P[p];if(q->ld.uid==uid){if(pp)*pp=p;return &q->ld;}for(int i=0;i<q->nch;i++)if(q->ch[i].uid==uid){if(pp)*pp=p;return &q->ch[i];}}return 0;}
static int isL(int uid){return uid==1||uid==2;}
static int power(St*s,int p,Ch*c){return K[c->card].pow+(s->turn==p?c->don:0)+c->pow+c->bpow;}
static int live(Ch*c){return !(c->kw&NEG);}
static int blocker(St*s,int p,Ch*c){if(!live(c))return 0;switch(c->card){case C_OP18_065:case C_OP18_093:case C_OP17_074:case C_OP18_112:case C_OP18_107:case C_OP18_109:case C_EB04_058:case C_OP17_042:case C_OP17_046:return 1;case C_OP13_091:return s->P[p].ntr>=7;}return 0;}
static int hasrush(Ch*c){return (c->kw&RUSH)||(live(c)&&c->card==C_OP18_111);}
static int hasban(Ch*c){return (c->kw&BANISH)||(live(c)&&c->card==C_OP18_104);}
static int hasunb(Ch*c){return (c->kw&UNBLK)||(live(c)&&c->card==C_OP18_098);}
static int hasonplay(St*s,int p,int c){switch(c){case C_OP18_064:case C_OP18_083:case C_OP18_088:return s->turn==p;
 case C_OP18_065:case C_OP18_084:case C_OP13_091:case C_OP17_074:case C_OP18_099:case C_OP18_100:case C_EB04_058:case C_OP18_110:case C_OP17_109:case C_OP18_113:case C_OP16_119:
 case C_OP17_040:case C_OP17_042:case C_OP17_045:case C_OP17_046:case C_OP17_049:case C_OP17_050:case C_OP17_054:case C_OP17_118:return 1;}return 0;}
static void doplace(St*s,int p,int c,int fromtr){Pl*q=&s->P[p];Ch*h=&q->ch[q->nch++];memset(h,0,sizeof*h);h->card=c;h->uid=s->nuid++;h->played=1;
 int op=hasonplay(s,p,c);
 if(fromtr&&q->ld.card==C_OP18_060&&!(q->ld.once&1)){q->ld.once|=1;if(op)push(s,F_ORDER,p,c,h->uid,0);else push(s,F_LEAD,p,0,0,0);}
 else if(op)push(s,F_ONPLAY,p,c,h->uid,0);}
static void place(St*s,int p,int c,int fromtr){if(s->P[p].nch>=5)push(s,F_FULL,p,c,fromtr,0);else doplace(s,p,c,fromtr);}
static void onko(St*s,int p,int c){Pl*q=&s->P[p];switch(c){
 case C_OP18_064:if(dontot(q)>=1)push(s,F_REVIVE,p,c,0,1);break;
 case C_OP18_083:case C_OP18_088:if(q->nhand>=2)push(s,F_REVIVE,p,c,2,0);break;
 case C_OP18_119:if(q->nhand>=1)push(s,F_REVIVE,p,c,1,0);break;
 case C_OP18_101:push(s,F_CPLIFE,p,0,0,0);break;
 case C_OP18_103:decklife(s,p);lifetrash(&s->P[1-p]);break;
 case C_OP18_113:lifetrash(&s->P[1-p]);break;}}
static void doremove(St*s,int uid,int kind){int p;Ch*h=fnd(s,uid,&p);if(!h||isL(uid))return;Pl*q=&s->P[p];int c=h->card,neg=!live(h);q->dr+=h->don;
 int i=h-q->ch;memmove(q->ch+i,q->ch+i+1,(q->nch-i-1)*sizeof(Ch));q->nch--;memset(&q->ch[q->nch],0,sizeof(Ch));
 if(kind==R_BOT)dbot(q,c);else if(kind==R_HAND)hadd(q,c);else{tadd(q,c);if(kind==R_KO&&!neg)onko(s,p,c);}}
static void effremove(St*s,int by,int uid,int kind){int p;Ch*h=fnd(s,uid,&p);if(!h)return;if(p==by){doremove(s,uid,kind);return;}
 Pl*q=&s->P[p];if(h->card==C_OP13_091&&live(h)&&q->ntr>=7)return;
 if(q->nhand>=2)for(int i=0;i<q->nch;i++)if(q->ch[i].card==C_OP17_045&&live(&q->ch[i])){push(s,F_REPL,p,uid,kind,0);return;}
 doremove(s,uid,kind);}
static int ptok(int c,int m){const Card*k=&K[c];if(k->type!=1)return 0;if(m==PT_HKG6)return (k->fl&HKG)&&k->cost<=6;if(m==PT_SLEEP)return c==C_OP18_093;return (k->fl&CDR)&&k->pow<=6;}
static int lookok(int c,int m){int f=K[c].fl;switch(m){case L_084:return f&HKG;case L_095:return (f&HKG)||c==C_OP18_093;case L_096:return (f&CDR)&&c!=C_OP13_096;case L_110:return (f&CP)&&c!=C_OP18_110;case L_BM:return f&BIGMOM;}return 1;}
static int tgtok(St*s,int by,int p,Ch*h,int m){int L=isL(h->uid);const Card*k=&K[h->card];
 if(p==by)return !L&&((m==T_BOT8&&k->cost<=8)||(m==T_BOT5&&k->cost<=5)||(m==T_HAND6&&k->cost<=6)); /* official Q&A: either side */

 if(L)return m==T_RESTLC&&!h->rested;
 int im=h->card==C_OP13_091&&live(h)&&s->P[p].ntr>=7;
 switch(m){case T_KO4B:return k->cost<=4&&!im;case T_KO5B:case T_KO5:return k->cost<=5&&!im;case T_KOR6:return k->cost<=6;case T_KO2:return k->cost<=2&&!im;case T_BOT8:return k->cost<=8&&!im;case T_BOT5:return k->cost<=5&&!im;case T_HAND6:return k->cost<=6&&!im;
 case T_NOATK6:return k->cost<=6;case T_NOATKANY:return 1;case T_NOATK7P:return k->pow<=7;case T_NOATK5P:return k->pow<=5;case T_POW3:return 1;case T_RESTLC:case T_RESTC:return !h->rested;case T_NEG:return 1;}return 0;}
static int anytgt(St*s,int by,int m){Pl*q=&s->P[1-by];if(tgtok(s,by,1-by,&q->ld,m))return 1;for(int i=0;i<q->nch;i++)if(tgtok(s,by,1-by,&q->ch[i],m))return 1;q=&s->P[by];for(int i=0;i<q->nch;i++)if(tgtok(s,by,by,&q->ch[i],m))return 1;return 0;}
static int anypt(Pl*q,int m){for(int c=1;c<NC;c++)if(q->tr[c]&&ptok(c,m))return 1;return 0;}
static int hasfl(Pl*q,int f){for(int i=0;i<q->nhand;i++)if(K[q->hand[i]].fl&f)return 1;return 0;}
static void trigger(St*s,int p,int c){Pl*q=&s->P[p];int cp=K[q->ld.card].fl&CP;
 switch(c){case C_OP18_099:case C_OP18_103:case C_OP18_113:if(cp){draw(s,p,1);push(s,F_TGT,p,T_BOT8,0,0);}break;
 case C_OP18_100:if(cp){draw(s,p,1);push(s,F_TGT,p,T_RESTLC,0,0);}break;
 case C_OP18_101:case C_OP18_109:if(cp)push(s,F_TGT,p,T_KOR6,0,0);break;
 case C_OP18_105:if(cp)push(s,F_SPT,p,0,0,0);break;
 case C_OP18_107:if(cp)push(s,F_TGT,p,T_BOT5,0,0);break;
 case C_OP18_110:draw(s,p,1);push(s,F_TGT,p,T_KO2,0,0);break;
 case C_OP18_116:if(cp)push(s,F_TGT,p,T_RESTC,0,0);break;
 case C_OP16_119:push(s,F_TGT,p,T_KO5,0,0);push(s,F_TGT,p,T_NEG,0,0);break;
 case C_OP18_095:if(K[q->ld.card].fl&CDR)push(s,F_LOOK,p,5,L_095,1);break;
 case C_OP13_096:push(s,F_LOOK,p,3,L_096,0);break;
 case C_OP17_109:push(s,F_LOOK,p,5,L_BM,1);break;}}
static void onplay(St*s,int p,int c,int uid){Pl*q=&s->P[p],*e=&s->P[1-p];switch(c){
 case C_OP18_064:if(dontot(q)&&(anytgt(s,p,T_NOATK7P)))push(s,F_YN,p,c,0,0);break;
 case C_OP18_065:if(dontot(q)&&anypt(q,PT_CD6))push(s,F_YN,p,c,0,0);break;
 case C_OP18_083:push(s,F_PT,p,PT_SLEEP,0,0);break;
 case C_OP18_088:if(dontot(q)>=6)push(s,F_TGT,p,T_KO4B,0,0);break;
 case C_OP18_084:push(s,F_LOOK,p,4,L_084,0);break;
 case C_OP13_091:if(q->nhand)push(s,F_OPTT,p,c,0,0);break;
 case C_OP17_074:if(q->dd){q->dd--;q->dr++;}break;
 case C_OP18_099:push(s,F_CPLIFE,p,0,0,0);break;
 case C_OP18_100:draw(s,p,1);push(s,F_CPLIFE,p,0,0,0);break;
 case C_EB04_058:if(q->nlife<=2)decklife(s,p);break;
 case C_OP18_110:push(s,F_LOOK,p,4,L_110,1);break;
 case C_OP17_109:if(q->nhand)push(s,F_OPTT,p,c,0,0);break;
 case C_OP18_113:lifetrash(e);break;
 case C_OP16_119:push(s,F_LOOK,p,3,L_TEACH,2);break;
 case C_OP17_040:case C_OP17_045:draw(s,p,1);break;
 case C_OP17_042:{int n=0;for(int i=0;i<q->nhand;i++)n+=!!(K[q->hand[i]].fl&ROCKS);if(n>=3)push(s,F_TGT,p,T_POW3,0,0);}break;
 case C_OP17_046:push(s,F_TGT,p,T_BOT5,0,0);break;
 case C_OP17_049:push(s,F_LIN,1-p,0,0,0);break;
 case C_OP17_050:push(s,F_STREU,p,0,0,0);break;
 case C_OP17_054:push(s,F_TGT,p,T_NOATK6,0,0);break;
 case C_OP17_118:draw(s,p,1);push(s,F_PH,p,9,0,2);break;}}
static int pcost(St*s,int p,int c){int k=K[c].cost;if(K[c].type==1&&s->P[p].stage==C_OP18_097&&k>=2&&(K[c].fl&(HKG|FIVE))&&(K[s->P[p].ld.card].fl&CDR))k--;return k;}
static void pay(Pl*q,int n){q->da-=n;q->dr+=n;}
static void startturn(St*s,int p){Pl*q=&s->P[p];q->dr+=q->ld.don;q->ld.don=0;q->ld.rested=0;q->ld.once=0;q->strest=0;
 for(int i=0;i<q->nch;i++){Ch*h=&q->ch[i];q->dr+=h->don;h->don=0;h->rested=0;h->played=0;h->once=0;}
 for(int i=0;i<s->P[1-p].nch;i++)s->P[1-p].ch[i].once=0;s->P[1-p].ld.once=0;
 q->da+=q->dr;q->dr=0;draw(s,p,1);int n=q->dd<2?q->dd:2;q->dd-=n;q->da+=n;}
static void endturn(St*s){int t=s->turn;for(int p=0;p<2;p++){Pl*q=&s->P[p];q->ld.pow=0;q->ld.kw=0;for(int i=0;i<q->nch;i++){Ch*h=&q->ch[i];h->pow=0;h->kw=0;if(p==t){h->noatk=0;h->played=0;}}}
 s->tn++;s->bpad=0;if(s->tn>=s->horizon){s->over=2;return;}s->turn=1-t;startturn(s,1-t);}
static void endbattle(St*s){s->bs=0;s->ba=s->bt=s->bused=s->blast=0;for(int p=0;p<2;p++){Pl*q=&s->P[p];q->ld.bpow=0;for(int i=0;i<q->nch;i++)q->ch[i].bpow=0;}}
static void add(Mv*m,int*n,int op,int a,int b,int c){if(*n<250){Mv*x=&m[(*n)++];x->op=op;x->a=a;x->b=b;x->c=c;}}
#define DH(q,i) (i&&(q)->hand[i]==(q)->hand[i-1])
static int ctrval(St*s,int p,int c){Pl*q=&s->P[p];if(K[c].type==1){if(c==C_OP17_118){if(!q->nch)return 0;for(int i=0;i<q->nch;i++)if(K[q->ch[i].card].ctr)return 0;return 2;}return K[c].ctr;}
 int p2;Ch*t=fnd(s,s->bt,&p2);switch(c){case C_OP17_055:case C_OP17_056:return t&&(K[t->card].fl&ROCKS)?2:0;case C_OP18_096:return q->da>=1&&q->ntr>=10?4:0;case C_OP18_116:return q->nhand>=2?3:0;}return 0;}
/* moves for the battle steps; returns count, 0 means nothing to decide */
static int bmoves(St*s,Mv*m,int ui){int n=0,ap,dp;Ch*A=fnd(s,s->ba,&ap),*T=fnd(s,s->bt,&dp);int t=s->turn,d=1-t;Pl*q;
 if(s->bs==1){q=&s->P[t];
  if(q->nhand){if(A==&q->ld&&A->card==C_OP17_039&&!(s->bused&1))for(int i=0;i<q->nhand;i++)if(!DH(q,i))add(m,&n,REACT,A->uid,q->hand[i],0);
   if(A->card==C_OP17_048&&!isL(A->uid)&&live(A)&&!(A->once&1)){Pl*e=&s->P[d];for(int i=0;i<q->nhand;i++)if(!DH(q,i)&&(K[q->hand[i]].fl&ROCKS))for(int j=0;j<e->nch;j++)add(m,&n,REACT,A->uid,q->hand[i],e->ch[j].uid);}
   if(A==&q->ld)for(int j=0;j<q->nch;j++)if(q->ch[j].card==C_OP17_040&&live(&q->ch[j])&&!(q->ch[j].once&1)&&(K[q->ld.card].fl&ROCKS))for(int i=0;i<q->nhand;i++)if(!DH(q,i))add(m,&n,REACT,q->ch[j].uid,q->hand[i],0);}
  if(n)add(m,&n,PASS,0,0,0);}
 else if(s->bs==2){q=&s->P[d];
  if(q->nhand){for(int j=0;j<q->nch;j++){Ch*h=&q->ch[j];if(!live(h)||(h->once&1))continue;
    if(h->card==C_OP17_040&&T==&q->ld&&(K[q->ld.card].fl&ROCKS)){for(int i=0;i<q->nhand;i++)if(!DH(q,i))add(m,&n,REACT,h->uid,q->hand[i],0);}
    if(h->card==C_OP17_048&&(ui||!isL(A->uid))){Pl*e=&s->P[t];for(int i=0;i<q->nhand;i++)if(!DH(q,i)&&(K[q->hand[i]].fl&ROCKS)){if(!ui)add(m,&n,REACT,h->uid,q->hand[i],A->uid);else for(int g=0;g<e->nch;g++)add(m,&n,REACT,h->uid,q->hand[i],e->ch[g].uid);}}
    if(h->card==C_OP17_049)for(int i=0;i<q->nhand;i++)if(!DH(q,i)){add(m,&n,REACT,h->uid,q->hand[i],T->uid);for(int g=0;g<q->nch;g++)if(&q->ch[g]!=T&&!q->ch[g].rested&&blocker(s,d,&q->ch[g])&&!hasunb(A))add(m,&n,REACT,h->uid,q->hand[i],q->ch[g].uid);}}
   if(q->stage==C_OP17_057&&!q->strest)for(int i=0;i<q->nhand;i++)if(!DH(q,i)){if(K[T->card].fl&ROCKS)add(m,&n,REACT,3+d,q->hand[i],T->uid);for(int g=0;g<q->nch;g++)if(&q->ch[g]!=T&&!q->ch[g].rested&&blocker(s,d,&q->ch[g])&&(K[q->ch[g].card].fl&ROCKS)&&!hasunb(A))add(m,&n,REACT,3+d,q->hand[i],q->ch[g].uid);}}
  if(n)add(m,&n,PASS,0,0,0);}
 else if(s->bs==3){q=&s->P[d];if(!hasunb(A))for(int j=0;j<q->nch;j++)if(q->ch[j].uid!=s->bt&&!q->ch[j].rested&&blocker(s,d,&q->ch[j]))add(m,&n,BLOCK,q->ch[j].uid,0,0);if(n)add(m,&n,PASS,0,0,0);}
 else if(s->bs==4){q=&s->P[d];int need=power(s,t,A)-power(s,d,T)+1;int sum=0;for(int i=0;i<q->nhand;i++){int cv=ctrval(s,d,q->hand[i]);if(!cv&&q->hand[i]==C_OP18_096&&q->da>=1&&q->ntr+q->nhand-1>=10)cv=4;sum+=cv;}
  int fod=q->ld.card==C_OP18_060; /* Gunko may want cards in trash even when the counter is not needed */
  if(ui||fod||(need>0&&sum>=need))for(int i=0;i<q->nhand;i++){int c=q->hand[i];if(DH(q,i))continue;if(!ui&&c<s->blast)continue;if(!ctrval(s,d,c))continue;
    if(!ui&&fod&&(need<=0||sum<need)&&!ptok(c,PT_HKG6))continue;
    if(c==C_OP18_116){for(int j=0;j<q->nhand;j++)if(j!=i&&!(j&&j-1!=i&&q->hand[j]==q->hand[j-1]))add(m,&n,CTR,c,q->hand[j],0);}
    else add(m,&n,CTR,c,0,0);}
  if(n)add(m,&n,PASS,0,0,0);}
 return n;}
static int frmoves(St*s,Mv*m){int n=0;Fr*f=&s->f[s->nf-1];int p=f->p;Pl*q=&s->P[p],*e=&s->P[1-p];switch(f->k){
 case F_TRASH:for(int i=0;i<q->nhand;i++)if(!DH(q,i))add(m,&n,PICK,q->hand[i],0,0);break;
 case F_LOOK:{int k=f->a<q->ndeck?f->a:q->ndeck;for(int i=0;i<k;i++){int c=q->deck[i],dup=0;for(int j=0;j<i;j++)if(q->deck[j]==c)dup=1;if(!dup&&lookok(c,f->b))add(m,&n,PICK,c,0,0);}add(m,&n,PASS,0,0,0);}break;
 case F_PT:for(int c=1;c<NC;c++)if(q->tr[c]&&ptok(c,f->a))add(m,&n,PICK,c,0,0);if(n)add(m,&n,PASS,0,0,0);break;
 case F_REVIVE:case F_YN:add(m,&n,YES,0,0,0);add(m,&n,PASS,0,0,0);break;
 case F_REPL:if(q->nhand>=2)add(m,&n,YES,0,0,0);add(m,&n,PASS,0,0,0);break;
 case F_TGT:if(tgtok(s,p,1-p,&e->ld,f->a))add(m,&n,TGT,e->ld.uid,0,0);for(int i=0;i<e->nch;i++)if(tgtok(s,p,1-p,&e->ch[i],f->a)){if(f->a==T_KOR6){if(!(e->ch[i].card==C_OP13_091&&live(&e->ch[i])&&e->ntr>=7))add(m,&n,TGT,e->ch[i].uid,0,0);if(!e->ch[i].rested)add(m,&n,TGT,e->ch[i].uid,1,0);}else add(m,&n,TGT,e->ch[i].uid,0,0);}for(int i=0;i<q->nch;i++)if(tgtok(s,p,p,&q->ch[i],f->a))add(m,&n,TGT,q->ch[i].uid,0,0);if(n)add(m,&n,PASS,0,0,0);break;
 case F_CPLIFE:for(int i=0;i<q->nhand;i++)if(!DH(q,i)&&(K[q->hand[i]].fl&CP)){add(m,&n,LIFE,q->hand[i],0,0);if(q->nlife)add(m,&n,LIFE,q->hand[i],1,0);}if(n)add(m,&n,PASS,0,0,0);break;
 case F_PH:for(int i=0;i<q->nhand;i++){int c=q->hand[i];if(!DH(q,i)&&(K[c].fl&ROCKS)&&(K[c].type==1||K[c].type==3)&&K[c].cost<=f->a&&K[c].name!=f->b)add(m,&n,PICK,c,0,0);}if(n)add(m,&n,PASS,0,0,0);break;
 case F_LIN:add(m,&n,OPT,0,0,0);add(m,&n,OPT,1,0,0);break;
 case F_OPTT:for(int i=0;i<q->nhand;i++)if(!DH(q,i)&&(f->a!=C_OP17_109||K[q->hand[i]].trig))add(m,&n,PICK,q->hand[i],0,0);if(n)add(m,&n,PASS,0,0,0);break;
 case F_STREU:if(q->ndeck>=2){add(m,&n,OPT,0,0,0);add(m,&n,OPT,1,0,0);add(m,&n,OPT,2,0,0);}break;
 case F_TRIG:add(m,&n,YES,0,0,0);add(m,&n,PASS,0,0,0);break;
 case F_SPT:for(int i=0;i<q->nhand;i++){int c=q->hand[i];if(!DH(q,i)&&(K[c].fl&CP)&&K[c].trig&&c!=C_OP18_105)add(m,&n,PICK,c,0,0);}if(n)add(m,&n,PASS,0,0,0);break;
 case F_ORDER:add(m,&n,OPT,0,0,0);add(m,&n,OPT,1,0,0);break;
 case F_FULL:for(int i=0;i<q->nch;i++)add(m,&n,TGT,q->ch[i].uid,0,0);break;}
 return n;}
/* run automatic processing until a decision is needed */
static void settle(St*s){Mv m[256];for(int guard=0;guard<4000&&!s->over;guard++){
 if(s->nf){Fr f=s->f[s->nf-1];Pl*q=&s->P[f.p];switch(f.k){
  case F_TRASHCARD:s->nf--;tadd(q,f.a);continue;
  case F_LEAD:s->nf--;draw(s,f.p,2);push(s,F_TRASH,f.p,1,0,0);continue;
  case F_ONPLAY:s->nf--;{Ch*h=fnd(s,f.b,0);(void)h;}onplay(s,f.p,f.a,f.b);continue;
  case F_DRAW:s->nf--;draw(s,f.p,f.a);continue;
  case F_PTSELF:s->nf--;if(q->tr[f.a]){tdel(q,f.a);place(s,f.p,f.a,1);}continue;
  case F_REMOVE:s->nf--;effremove(s,f.p,f.a,f.b);continue;
  case F_BC:{s->nf--;/* Buster Call: own side trashed, then five Vice Admirals */
    while(q->nch)doremove(s,q->ch[0].uid,R_TRASH);
    static const u8 v[5]={C_OP18_098,C_OP18_104,C_OP18_106,C_OP18_111,C_OP18_112};
    for(int i=0;i<5;i++){int ok=0;if(q->tr[v[i]]){tdel(q,v[i]);ok=1;}else for(int j=0;j<q->ndeck;j++)if(q->deck[j]==v[i]){memmove(q->deck+j,q->deck+j+1,q->ndeck-j-1);q->deck[--q->ndeck]=0;ok=1;break;}
     if(ok)doplace(s,f.p,v[i],0);}
    chkdeck(s,f.p);continue;}
  case F_DMG:{ if(!f.a||!q->nlife){s->nf--;continue;}s->f[s->nf-1].a--;int up=q->lup[0];(void)up;int c=lifepop(q);if(f.b)tadd(q,c);else if(K[c].trig)push(s,F_TRIG,f.p,c,0,0);else hadd(q,c);continue;}
  case F_TRASH:if(!q->nhand||!f.a){s->nf--;continue;}if(q->nhand==1||f.a>=q->nhand){tadd(q,q->hand[0]);hdel(q,q->hand[0]);s->f[s->nf-1].a--;continue;}return;
  default:if(!frmoves(s,m)){s->nf--;if(f.k==F_STREU)draw(s,f.p,1);continue;}return;}}
 if(s->bs){int ap=-1,dp=-1;Ch*A=fnd(s,s->ba,&ap),*T=fnd(s,s->bt,&dp);if(!A||!T){endbattle(s);continue;}
  if(s->bs<5){if(bmoves(s,m,0)>0)return;s->bs++;continue;}
  int hit=power(s,ap,A)>=power(s,dp,T);int L=isL(s->bt),dbl=live(A)&&A->card==C_OP18_106,ban=hasban(A);int tu=s->bt;
  endbattle(s);
  if(hit){if(L){if(!s->P[dp].nlife){s->over=ap+1;return;}push(s,F_DMG,dp,dbl?2:1,ban,0);}else doremove(s,tu,R_KO);}
  continue;}
 return;}}
static int who(St*s){if(s->nf)return s->f[s->nf-1].p;if(s->bs)return s->bs==1?s->turn:1-s->turn;return s->turn;}
static int bactive(St*s){return s->bs||s->nf;}
static int maxctr(St*s,int d){Pl*q=&s->P[d];int n=0;for(int i=0;i<q->nhand;i++){int c=q->hand[i];n+=K[c].type==1?(c==C_OP17_118?2:K[c].ctr):c==C_OP18_096?4:c==C_OP18_116?3:(c==C_OP17_055||c==C_OP17_056)?2:0;}
 for(int j=0;j<q->nch;j++){int c=q->ch[j].card;if(c==C_OP17_040||c==C_OP17_048)n+=3;if(c==C_OP17_049)n+=1;}if(q->stage==C_OP17_057)n++;return n;}
static int canatk(St*s,Ch*h,int leaderT){if(h->rested||h->noatk)return 0;if(isL(h->uid))return 1;if(!h->played||hasrush(h))return 1;return !leaderT&&h->card==C_OP17_048&&live(h);}
static int same(Ch*a,Ch*b){return a->card==b->card&&a->rested==b->rested&&a->don==b->don&&a->played==b->played&&a->kw==b->kw&&a->once==b->once&&a->noatk==b->noatk&&a->pow==b->pow;}
static int fast;
static int legal(St*s,Mv*m,int ui){int n=0;if(s->over)return 0;if(s->nf)return frmoves(s,m);if(s->bs)return bmoves(s,m,ui);
 int p=s->turn,d=1-p;Pl*q=&s->P[p],*e=&s->P[d];
 int john=0;if(K[e->ld.card].fl&ROCKS)for(int j=0;j<e->nch;j++)if(e->ch[j].card==C_OP17_044&&e->ch[j].rested&&live(&e->ch[j]))john=1;
 int mc=maxctr(s,d);int fz=fast&&!ui&&p==0,noplay=fz&&s->bpad;
 for(int i=-1;i<q->nch;i++){Ch*h=i<0?&q->ld:&q->ch[i];if(!ui&&i>0){int du=0;for(int j=0;j<i;j++)if(same(h,&q->ch[j]))du=1;if(du)continue;}
  int pw=power(s,p,h);
  for(int j=-1;j<e->nch;j++){Ch*t=j<0?&e->ld:&e->ch[j];if(j>=0&&!t->rested)continue;if(john&&!(j>=0&&t->card==C_OP17_044))continue;if(!canatk(s,h,j<0))continue;
   if(!ui&&j>0){int du=0;for(int g=0;g<j;g++)if(same(t,&e->ch[g]))du=1;if(du)continue;}
   if(ui){add(m,&n,ATK,h->uid,t->uid,0);continue;}
   int tp=power(s,d,t);int need=tp-pw;if(need<0)need=0;int hi=need+mc;if(pw>tp)hi=mc-(pw-tp);if(hi<need)hi=need;if(hi>q->da)hi=q->da;
   int wa=h->card==C_OP17_039||h->card==C_OP17_048;
   if(wa&&need>0)add(m,&n,ATK,h->uid,t->uid,0);
   for(int k=need;k<=hi;k++){if(fz&&k!=need&&k!=hi&&((k-need)&1))continue;add(m,&n,ATK,h->uid,t->uid,k);}}}
 for(int i=0;i<q->nhand;i++){if(DH(q,i))continue;int c=q->hand[i];const Card*k=&K[c];int co=pcost(s,p,c);if(co>q->da)continue;
  if(k->type==1||k->type==3){if(!noplay)add(m,&n,PLAY,c,0,0);}
  else switch(c){case C_OP18_095:if((K[q->ld.card].fl&CDR))add(m,&n,PLAY,c,0,0);break;case C_OP13_096:add(m,&n,PLAY,c,0,0);break;
   case C_OP18_096:if(q->da>=4&&anypt(q,PT_HKG6))add(m,&n,PLAY,c,0,0);break;
   case C_OP17_055:if(q->da>=1){if(q->ld.card==C_OP17_039&&(ui||!q->ld.rested)&&!(q->ld.kw&UNBLK))add(m,&n,PLAY,c,q->ld.uid,0);for(int j=0;j<q->nch;j++)if(q->ch[j].card==C_OP17_118&&!(q->ch[j].kw&UNBLK)&&(ui||canatk(s,&q->ch[j],1)))add(m,&n,PLAY,c,q->ch[j].uid,0);}break;
   case C_OP17_056:if(q->da>=5&&anytgt(s,p,T_HAND6))add(m,&n,PLAY,c,0,0);break;
   case C_OP18_117:if(q->ld.card==C_OP18_079&&q->nlife)add(m,&n,PLAY,c,0,0);break;}}
 if(q->ld.card==C_OP18_060&&!(q->ld.once&2))for(int i=0;i<q->nhand;i++)if(!DH(q,i))add(m,&n,ACT,q->ld.uid,q->hand[i],0);
 if(q->ld.card==C_OP18_079&&!q->ld.rested&&q->da>=2)for(int i=0;i<q->nhand;i++)if(!DH(q,i)&&(K[q->hand[i]].fl&CP))add(m,&n,ACT,q->ld.uid,q->hand[i],0);
 for(int i=0;i<q->nch;i++){Ch*h=&q->ch[i];if(!live(h))continue;if(!ui){int du=0;for(int j=0;j<i;j++)if(same(h,&q->ch[j]))du=1;if(du)continue;}
  switch(h->card){case C_OP18_084:if(q->da>=4&&anypt(q,PT_HKG6))add(m,&n,ACT,h->uid,0,0);break;
  case C_OP18_085:for(int j=0;j<q->nch;j++)if(q->ch[j].card==C_OP18_119){int kw=q->ch[j].kw;if(!ui&&(q->ch[j].rested||q->ch[j].noatk))continue;if(!(kw&RUSH)&&(ui||q->ch[j].played))add(m,&n,ACT,h->uid,RUSH,q->ch[j].uid);if(!(kw&BANISH))add(m,&n,ACT,h->uid,BANISH,q->ch[j].uid);if(!(kw&UNBLK))add(m,&n,ACT,h->uid,UNBLK,q->ch[j].uid);}break;
  case C_OP18_119:if(h->played&&!(h->once&1)&&anypt(q,PT_HKG6))add(m,&n,ACT,h->uid,0,0);break;
  case C_OP17_044:if(!h->rested)add(m,&n,ACT,h->uid,0,0);break;
  case C_OP17_054:if(!h->rested&&q->da>=3&&e->nch)add(m,&n,ACT,h->uid,0,0);break;}}
 if(ui&&q->da){add(m,&n,DON,q->ld.uid,0,0);for(int i=0;i<q->nch;i++)add(m,&n,DON,q->ch[i].uid,0,0);}
 add(m,&n,END,0,0,0);return n;}
static void apply(St*s,Mv v){
 if(s->nf){Fr f=s->f[--s->nf];int p=f.p;Pl*q=&s->P[p];switch(f.k){
  case F_TRASH:hdel(q,v.a);tadd(q,v.a);if(f.a>1)push(s,F_TRASH,p,f.a-1,0,0);break;
  case F_LOOK:{int k=f.a<q->ndeck?f.a:q->ndeck;u8 t[8];int got=0;for(int i=0;i<k;i++)t[i]=q->deck[i];q->ndeck-=k;memmove(q->deck,q->deck+k,q->ndeck);memset(q->deck+q->ndeck,0,k);
    for(int i=0;i<k;i++){if(v.op==PICK&&!got&&t[i]==v.a){got=1;if(f.c==2)lifetop(q,t[i],0);else hadd(q,t[i]);}else if(f.c)dbot(q,t[i]);else tadd(q,t[i]);}chkdeck(s,p);}break;
  case F_PT:if(v.op==PICK){tdel(q,v.a);place(s,p,v.a,1);}break;
  case F_REVIVE:if(v.op==YES){push(s,F_PTSELF,p,f.a,0,0);if(f.c)donminus(q,f.c);if(f.b)push(s,F_TRASH,p,f.b,0,0);}break;
  case F_YN:if(v.op==YES){donminus(q,1);if(f.a==C_OP18_064){push(s,F_TGT,p,T_NOATK5P,0,0);push(s,F_TGT,p,T_NOATK7P,0,0);}else push(s,F_PT,p,PT_CD6,0,0);}break;
  case F_REPL:if(v.op==YES)push(s,F_TRASH,p,2,0,0);else doremove(s,f.a,f.b);break;
  case F_TGT:if(v.op==TGT){Ch*h=fnd(s,v.a,0);switch(f.a){case T_KO4B:case T_KO5B:case T_KO5:case T_KO2:effremove(s,p,v.a,R_KO);break;case T_KOR6:if(v.b)h->rested=1;else effremove(s,p,v.a,R_KO);break;case T_BOT8:case T_BOT5:effremove(s,p,v.a,R_BOT);break;case T_HAND6:effremove(s,p,v.a,R_HAND);break;
    case T_NOATK6:case T_NOATKANY:case T_NOATK7P:case T_NOATK5P:h->noatk=1;break;case T_POW3:h->pow-=3;break;case T_RESTLC:case T_RESTC:h->rested=1;break;case T_NEG:h->kw|=NEG;break;}}break;
  case F_CPLIFE:if(v.op==LIFE){hdel(q,v.a);if(!v.b)lifetop(q,v.a,1);else if(q->nlife<12){q->life[q->nlife]=v.a;q->lup[q->nlife++]=1;}}break;
  case F_PH:if(v.op==PICK){hdel(q,v.a);if(f.c>1)push(s,F_PH,p,f.a-K[v.a].cost,K[v.a].name,f.c-1);
     if(K[v.a].type==3){if(q->stage)tadd(q,q->stage);q->stage=v.a;q->strest=0;}
     else{ /* keep the second pick on top so both are played before On Play effects */
       if(f.c>1&&q->nch<5){Fr keep=s->f[--s->nf];doplace(s,p,v.a,0);s->f[s->nf++]=keep;}else place(s,p,v.a,0);}}break;
  case F_LIN:if(v.a==0)draw(s,1-p,2);else push(s,F_TRASH,p,2,0,0);break;
  case F_OPTT:if(v.op==PICK){hdel(q,v.a);tadd(q,v.a);if(f.a==C_OP13_091)push(s,F_TGT,p,T_KO5B,0,0);else draw(s,p,3);}break;
  case F_STREU:{int a=q->deck[0],b=q->deck[1];if(v.a==1){q->deck[0]=b;q->deck[1]=a;}else if(v.a==2){q->ndeck-=2;memmove(q->deck,q->deck+2,q->ndeck);q->deck[q->ndeck]=a;q->deck[q->ndeck+1]=b;q->ndeck+=2;}draw(s,p,1);}break;
  case F_TRIG:if(v.op==YES){push(s,F_TRASHCARD,p,f.a,0,0);trigger(s,p,f.a);}else hadd(q,f.a);break;
  case F_SPT:if(v.op==PICK)trigger(s,p,v.a);break;
  case F_ORDER:if(v.a==0){push(s,F_ONPLAY,p,f.a,f.b,0);push(s,F_LEAD,p,0,0,0);}else{push(s,F_LEAD,p,0,0,0);push(s,F_ONPLAY,p,f.a,f.b,0);}break;
  case F_FULL:doremove(s,v.a,R_TRASH);doplace(s,p,f.a,f.b);break;}
  settle(s);return;}
 if(s->bs){int t=s->turn,d=1-t;if(v.op==PASS){s->bs++;settle(s);return;}
  if(v.op==REACT){int p=s->bs==1?t:d;Pl*q=&s->P[p];hdel(q,v.b);tadd(q,v.b);
   if(v.a==3+p){q->strest=1;Ch*h=fnd(s,v.c,0);h->bpow+=1;}
   else{Ch*h=fnd(s,v.a,0);if(h==&q->ld){s->bused|=1;int c=q->deck[0];if(c&&(K[c].fl&ROCKS))draw(s,p,2);}
    else{h->once|=1;if(h->card==C_OP17_040)q->ld.bpow+=3;else if(h->card==C_OP17_048){Ch*x=fnd(s,v.c,0);x->pow-=3;}else if(h->card==C_OP17_049){Ch*x=fnd(s,v.c,0);x->bpow+=1;}}}}
  else if(v.op==BLOCK){Ch*h=fnd(s,v.a,0);h->rested=1;s->bt=v.a;s->bs=4;}
  else if(v.op==CTR){Pl*q=&s->P[d];int x=ctrval(s,d,v.a);if(v.a==C_OP18_096)pay(q,1);hdel(q,v.a);tadd(q,v.a);if(v.a==C_OP18_116){hdel(q,v.b);tadd(q,v.b);}Ch*h=fnd(s,s->bt,0);h->bpow+=x;s->blast=v.a;}
  settle(s);return;}
 int p=s->turn;Pl*q=&s->P[p],*e=&s->P[1-p];switch(v.op){
 case END:endturn(s);break;
 case DON:{Ch*h=fnd(s,v.a,0);q->da--;h->don++;}break;
 case ATK:{Ch*h=fnd(s,v.a,0);q->da-=v.c;h->don+=v.c;h->rested=1;s->ba=v.a;s->bt=v.b;s->bs=1;s->bused=0;s->blast=0;if(p==0)s->bpad=1;}break;
 case PLAY:{int c=v.a;pay(q,pcost(s,p,c));hdel(q,c);
  if(K[c].type==1)place(s,p,c,0);
  else if(K[c].type==3){if(q->stage)tadd(q,q->stage);q->stage=c;q->strest=0;if(c==C_OP18_097){draw(s,p,1);for(int i=0;i<2;i++){int x=dpop(s,p);if(x)tadd(q,x);}}}
  else{tadd(q,c);switch(c){case C_OP18_095:push(s,F_LOOK,p,5,L_095,1);break;case C_OP13_096:push(s,F_LOOK,p,3,L_096,0);break;case C_OP18_096:pay(q,3);push(s,F_PT,p,PT_HKG6,0,0);break;
   case C_OP17_055:pay(q,1);fnd(s,v.b,0)->kw|=UNBLK;break;case C_OP17_056:pay(q,5);push(s,F_TGT,p,T_HAND6,0,0);break;
   case C_OP18_117:while(q->nlife)lifetrash(q);push(s,F_BC,p,0,0,0);for(int i=0;i<e->nch;i++)push(s,F_REMOVE,p,e->ch[i].uid,R_TRASH,0);break;}}}break;
 case ACT:{Ch*h=fnd(s,v.a,0);if(h==&q->ld){if(h->card==C_OP18_060){h->once|=2;hdel(q,v.b);tadd(q,v.b);int ok=0;for(int i=0;i<q->nch;i++)if(K[q->ch[i].card].pow>=8)ok=1;if(ok&&q->dd){q->dd--;q->da++;}}
   else{pay(q,2);h->rested=1;hdel(q,v.b);tadd(q,v.b);decklife(s,p);}}
  else switch(h->card){case C_OP18_084:pay(q,4);push(s,F_PT,p,PT_HKG6,0,0);break;case C_OP18_085:fnd(s,v.c,0)->kw|=v.b;doremove(s,v.a,R_HAND);break;
   case C_OP18_119:h->once|=1;push(s,F_PT,p,PT_HKG6,0,0);break;case C_OP17_044:h->rested=1;draw(s,p,1);push(s,F_TRASH,p,1,0,0);break;case C_OP17_054:h->rested=1;pay(q,3);push(s,F_TGT,p,T_NOATKANY,0,0);break;}}break;}
 settle(s);}

/* ---------- solver: can player 0 force a win before the horizon? ---------- */
#ifndef TTB
#define TTB 21
#endif
static u64 TT[1u<<TTB];static u64 nodes,budget;static int aborted;
static u64 mix(u64 h){h^=h>>32;h*=0xd6e8feb86659fd93ull;h^=h>>32;h*=0xd6e8feb86659fd93ull;h^=h>>32;return h;}
static u64 hch(Ch*c){u64 v=c->card|((u64)c->rested<<8)|((u64)c->don<<12)|((u64)c->played<<17)|((u64)c->kw<<20)|((u64)c->once<<26)|((u64)c->noatk<<30)|((u64)(u8)c->pow<<32)|((u64)(u8)c->bpow<<40)|(1ull<<62);return mix(v);}
static u64 hbytes(u64 h,const u8*b,int n){while(n>=8){u64 x;memcpy(&x,b,8);h=mix(h^x)+0x9e3779b97f4a7c15ull;b+=8;n-=8;}if(n){u64 x=0;memcpy(&x,b,n);h=mix(h^x)+n;}return h;}
static u64 refh(St*s,int uid){int p;if(!uid)return 0;Ch*c=fnd(s,uid,&p);return c?hch(c)*(2*p+3)+isL(uid):uid;}
static u64 hash(St*s){u64 h=1;for(int p=0;p<2;p++){Pl*q=&s->P[p];u64 a=0;for(int i=0;i<q->nch;i++)a+=hch(&q->ch[i]);h=mix(h^a)*3+hch(&q->ld);
  u8 b[10]={q->nch,q->stage,q->strest,q->nhand,q->nlife,q->ndeck,q->da,q->dr,q->dd,0};h=hbytes(h,b,10);h=hbytes(h,q->hand,q->nhand);h=hbytes(h,q->life,q->nlife);h=hbytes(h,q->deck,q->ndeck);h=hbytes(h,q->tr,NC);}
 u8 b[8]={s->turn,s->tn,s->nf,s->bs,s->bused,s->blast,s->horizon,fast?s->bpad:0};h=hbytes(h,b,8);
 if(s->bs)h=mix(h^refh(s,s->ba))*5+refh(s,s->bt);
 for(int i=0;i<s->nf;i++){Fr*f=&s->f[i];h=mix(h^(f->k|f->p<<8|(u64)f->c<<16));if(f->k==F_ONPLAY||f->k==F_ORDER)h=mix(h^f->a)+refh(s,f->b);else if(f->k==F_REPL||f->k==F_REMOVE)h=mix(h^f->b)+refh(s,f->a);else h=mix(h^(f->a|f->b<<8));}
 return (h^(fast?0x5555555500ull:0))|2;}
/* optimistic count of hits player 0 could still land this turn */
static int hopeless(St*s){Pl*q=&s->P[0],*e=&s->P[1];int n=0;if(!q->ld.rested)n++;for(int i=0;i<q->nch;i++){Ch*h=&q->ch[i];if(h->rested||h->noatk)continue;if(!h->played||hasrush(h))n+=h->card==C_OP18_106?2:1;}
 int need=e->nlife+1,d=q->da;if(n>=need){if(q->ld.card==C_OP17_039)return 0;int df[6],k=0;if(!q->ld.rested)df[k++]=5-power(s,0,&q->ld);for(int i=0;i<q->nch;i++){Ch*h=&q->ch[i];if(h->rested||h->noatk||(h->played&&!hasrush(h)))continue;df[k++]=5-power(s,0,h);if(h->card==C_OP18_106)return 0;}int sum=0;for(int g=0;g<need;g++){int b=-1;for(int i=0;i<k;i++)if(df[i]<99&&(b<0||df[i]<df[b]))b=i;if(b<0)return 0;if(df[b]>0)sum+=df[b];df[b]=99;}return sum>d+1;}
 if(q->ld.card==C_OP18_060){int sh=q->tr[C_OP18_119]>0;for(int i=0;i<q->nch;i++)if(q->ch[i].card==C_OP18_119&&q->ch[i].played&&!q->ch[i].rested&&!hasrush(&q->ch[i]))n++;for(int i=0;i<q->nhand;i++)if(q->hand[i]==C_OP18_119)sh=1;for(int i=0;i<q->ndeck;i++)if(q->deck[i]==C_OP18_119)sh=1;if(sh&&d>=6)n++;}
 if(q->ld.card==C_OP18_079&&d>=8)n++;
 return n<need;}
static int depthmax=400;static u32 hist[3][16][64][8];
static u32*hi_(St*s,Mv*v){int a=v->a,b=0;if(v->op==ATK||v->op==ACT||v->op==REACT||v->op==BLOCK||v->op==TGT){Ch*c=fnd(s,v->a,0);a=c?c->card:63;}if(v->op==ATK)b=(isL(v->b)?4:0)|(v->c>3?3:v->c);else if(v->op==OPT||v->op==LIFE)b=v->b;return &hist[s->tn>2?2:s->tn][v->op][a&63][b&7];}
static int moveval(St*s,Mv*v,int p){switch(v->op){case ATK:return (isL(v->b)?60:40)-v->c;case PLAY:return 50-0*K[v->a].cost+K[v->a].cost;case ACT:return 45;case REACT:return 20;case BLOCK:return 30;case CTR:return 25;case END:return s->tn==1?55:10;case PASS:return s->bs>=3?28:15;case PICK:return 30+K[v->a].cost;case YES:return 40;case TGT:return 40;}return 20;}
static u64 ntn[4];static int solve(St*s,int dep);static u64 T3CAP=2500;static int insub;static int solve(St*s,int dep){ntn[s->tn&3]++;if(s->over)return s->over==1;if(aborted)return 0;if(++nodes>budget||dep>depthmax){aborted=1;return 0;}
 if(!s->nf&&!s->bs&&s->turn==0&&s->tn==s->horizon-1&&hopeless(s))return 0;
 u64 h=hash(s);u64*t=&TT[(h>>1)&((1u<<TTB)-1)];if((*t|1)==(h|1))return *t&1;
 if(fast&&!insub&&s->tn==s->horizon-1&&!s->nf&&!s->bs){u64 ob=budget;u64 lim=nodes+T3CAP;if(lim<ob)budget=lim;insub=1;nodes--;int w=solve(s,dep);insub=0;budget=ob;if(aborted){if(nodes>ob||dep>depthmax-5)return 0;aborted=0;w=0;}*t=(h&~1ull)|w;return w;}
 Mv m[256];int n=legal(s,m,0),p=who(s),r;
 long val[256];u32*hp[256];for(int i=0;i<n;i++){hp[i]=hi_(s,&m[i]);u32 hv=*hp[i];val[i]=moveval(s,&m[i],p)+(hv?20*(32-__builtin_clz(hv)):0);}
 r=p!=0;for(int i=0;i<n;i++){int b=i;for(int j=i+1;j<n;j++)if(val[j]>val[b])b=j;Mv x=m[b];m[b]=m[i];val[b]=val[i];u32*hx=hp[b];hp[b]=hp[i];
  St c;memcpy(&c,s,sizeof c);apply(&c,x);int w=solve(&c,dep+1);if(aborted)return 0;if(p==0&&w){r=1;if(*hx<1u<<30)*hx+=1;break;}if(p==1&&!w){r=0;if(*hx<1u<<30)*hx+=1;break;}}
 *t=(h&~1ull)|r;return r;}
/* returns 0 no forced win, 1 forced win, 2 out of budget */
static int query(St*s0,u64 b){St q=*s0,*s=&q;fast=s->horizon-s->tn>1;if(!fast)s->bpad=0;nodes=0;budget=b;aborted=0;insub=0;int r=solve(s,0);return aborted?2:r;}
#ifdef __wasm__
#define EX(n) __attribute__((export_name(#n))) 
static St S;static Mv M[256];static int nm;
EX(st) u8*x_st(void){return (u8*)&S;}
EX(stsize) int x_sz(void){return sizeof(St);}
EX(mv) u8*x_mv(void){return (u8*)M;}
EX(legal) int x_legal(int ui){nm=legal(&S,M,ui);return nm;}
EX(apply) void x_apply(int op,int a,int b,int c){Mv v={op,a,b,c};apply(&S,v);}
EX(who) int x_who(void){return who(&S);}
EX(solve) int x_solve(int kb){return query(&S,(u64)kb*1000);}
/* exact check for a win inside the current turn first, then the narrowed 3-turn proof */
static u64 spent;
static int qx(St*s,u64 b){if(s->over)return s->over==1;int mine=s->turn==0;if(mine&&s->horizon-s->tn>1){St c=*s;c.horizon=s->tn+1;u64 b1=b<1500000?b:1500000;int r=query(&c,b1);spent+=nodes;if(r==1)return 1;}int r=query(s,b);spent+=nodes;if(r!=1&&s->bpad&&s->horizon-s->tn>1){St c=*s;c.bpad=0;int r2=query(&c,b);spent+=nodes;if(r2)r=r2;}return r;}
/* index of a move that keeps the forced win, or -1. Cheap passes first. */
EX(best) int x_best(int kb){fast=0;nm=legal(&S,M,0);T3CAP=20000;int st[256];memset(st,0,sizeof st);
 if(S.turn==0&&S.horizon-S.tn>1){St c=S;c.horizon=S.tn+1;if(query(&c,3000000)==1){for(int i=0;i<nm;i++){St d=c;apply(&d,M[i]);if(d.over==1||(!d.over&&query(&d,3000000)==1))return i;}}}
 int r=query(&S,(u64)kb*1000);if(r==1){int pf=fast;for(int i=0;i<nm;i++){St c=S;apply(&c,M[i]);if(c.over==1)return i;if(c.over)continue;fast=pf;u64 h=hash(&c);u64 t=TT[(h>>1)&((1u<<TTB)-1)];if((t|1)==(h|1)&&(t&1)){if(query(&c,(u64)kb*1000)==1)return i;}}}
 for(int g=0;g<3;g++){u64 b=g==0?60000:g==1?600000:(u64)kb*1000;for(int i=0;i<nm;i++){if(st[i])continue;St c=S;apply(&c,M[i]);int q=qx(&c,b);if(q==1)return i;if(q==0)st[i]=1;}}return -1;}
/* the opponent's reply: refute if possible, otherwise the reply that takes most work to beat */
EX(reply) int x_reply(int kb){fast=0;nm=legal(&S,M,0);if(nm<2)return 0;T3CAP=6000;int st[256];memset(st,0,sizeof st);int bi=0;u64 bn=0;u64 lad[3]={30000,250000,(u64)kb*1000};u64 tot=0;
 for(int g=0;g<3;g++)for(int i=0;i<nm;i++){if(st[i])continue;if(tot>5000000)break;St c=S;apply(&c,M[i]);spent=0;int r=qx(&c,lad[g]);tot+=spent;if(!r)return i;if(r==1){st[i]=1;if(spent>bn){bn=spent;bi=i;}}}
 for(int i=0;i<nm;i++)if(!st[i])return i;return bi;}
EX(judge) int x_judge(int kb){T3CAP=20000;return qx(&S,(u64)kb*1000);}
EX(nodes) int x_nodes(void){return (int)nodes;}
EX(ttclear) void x_ttc(void){memset(TT,0,sizeof TT);memset(hist,0,sizeof hist);}
EX(pw) int x_pw(int uid){int p;Ch*c=fnd(&S,uid,&p);return c?power(&S,p,c):0;}
EX(pcost) int x_pc(int p,int c){return pcost(&S,p,c);}
EX(blk) int x_blk(int uid){int p;Ch*c=fnd(&S,uid,&p);return c&&!isL(uid)?blocker(&S,p,c):0;}
EX(ctrv) int x_ctrv(int p,int c){return ctrval(&S,p,c);}
#endif
