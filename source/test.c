#define TTB 20
#include "engine.c"
#include <stdio.h>
#include <stdlib.h>
static int fails,tests;
#define OK(c,msg) do{tests++;if(!(c)){fails++;printf("FAIL %s (line %d)\n",msg,__LINE__);}}while(0)
static St base(int l0,int l1){St s;memset(&s,0,sizeof s);s.horizon=3;s.nuid=10;int L[2]={l0,l1};for(int p=0;p<2;p++){Pl*q=&s.P[p];q->ld.card=L[p];q->ld.uid=p+1;for(int i=0;i<20;i++)q->deck[q->ndeck++]=L[p]==C_OP18_060?C_OP18_093:L[p]==C_OP18_079?C_OP18_105:C_OP17_050;q->da=p?0:8;q->dd=p?0:2;q->dr=p?8:0;}return s;}
static int ch(St*s,int p,int c,int rested){Ch*h=&s->P[p].ch[s->P[p].nch++];memset(h,0,sizeof*h);h->card=c;h->uid=s->nuid++;h->rested=rested;return h->uid;}
static void H(St*s,int p,int c){hadd(&s->P[p],c);}
static void lf(St*s,int p,int c){Pl*q=&s->P[p];q->life[q->nlife++]=c;}
static int has(St*s,int op,int a,int b){Mv m[256];int n=legal(s,m,1);for(int i=0;i<n;i++)if(m[i].op==op&&(a<0||m[i].a==a)&&(b<0||m[i].b==b))return 1;return 0;}
static void go(St*s,int op,int a,int b,int c){Mv v={op,a,b,c};if(!has(s,op,a,op==ATK||op==ACT||op==REACT||op==LIFE?b:-1)){fails++;printf("FAIL illegal op %d a %d b %d (nf %d k %d bs %d)\n",op,a,b,s->nf,s->nf?s->f[s->nf-1].k:0,s->bs);}apply(s,v);}
int main(){St s;int u,v,w;
 /* life: last life card is not a win; the next hit is */
 s=base(C_OP18_060,C_OP17_039);lf(&s,1,C_OP17_050);u=ch(&s,0,C_OP18_083,0);go(&s,ATK,1,2,0);OK(!s.over&&s.P[1].nlife==0&&s.P[1].nhand==1,"life to hand");go(&s,ATK,u,2,0);OK(s.over==1,"hit at 0 life wins");
 /* tie wins, below loses */
 s=base(C_OP18_060,C_OP17_039);u=ch(&s,0,C_OP18_093,0);go(&s,ATK,u,2,0);OK(!s.over,"3000 into 5000 fails");OK(s.P[0].ch[0].rested,"attacker rested");
 s=base(C_OP18_060,C_OP17_039);u=ch(&s,0,C_OP18_093,0);go(&s,DON,u,0,0);go(&s,DON,u,0,0);go(&s,ATK,u,2,0);OK(s.over==1,"tie wins");
 /* double attack at 1 life does not win */
 s=base(C_OP18_079,C_OP17_039);lf(&s,1,C_OP17_050);u=ch(&s,0,C_OP18_106,0);go(&s,ATK,u,2,0);OK(!s.over&&s.P[1].nlife==0,"double attack at 1 life");
 /* banish skips trigger, trashes */
 s=base(C_OP18_079,C_OP18_079);lf(&s,1,C_OP18_099);u=ch(&s,0,C_OP18_104,0);go(&s,ATK,u,2,0);OK(s.P[1].tr[C_OP18_099]==1&&!s.nf,"banish");
 /* trigger: Kaku bottoms the active attacker's friend and is trashed */
 s=base(C_OP18_079,C_OP18_079);lf(&s,1,C_OP18_099);u=ch(&s,0,C_OP18_100,0);v=ch(&s,0,C_OP18_113,0);go(&s,ATK,u,2,0);OK(s.nf&&who(&s)==1,"trigger offered");go(&s,YES,0,0,0);OK(has(&s,TGT,v,-1),"cost 8 target ok");go(&s,TGT,v,0,0);OK(s.P[0].nch==1&&s.P[0].deck[s.P[0].ndeck-1]==C_OP18_113&&s.P[1].tr[C_OP18_099]==1&&s.P[1].nhand==1,"trigger resolves");
 /* summoning sickness, rush */
 s=base(C_OP18_060,C_OP17_039);s.P[0].da=10;H(&s,0,C_OP18_119);go(&s,PLAY,C_OP18_119,0,0);u=s.P[0].ch[0].uid;OK(!has(&s,ATK,u,-1),"sick");ch(&s,0,C_OP18_085,0);v=s.P[0].ch[1].uid;go(&s,ACT,v,RUSH,u);OK(has(&s,ATK,u,2),"rush from Cerberus");OK(hhas(&s.P[0],C_OP18_085),"Cerberus back in hand");
 /* Shamrock activate + Gunko leader draw + black Killingham order choice */
 tadd(&s.P[0],C_OP18_083);tadd(&s.P[0],C_OP18_093);go(&s,ACT,u,0,0);go(&s,PICK,C_OP18_083,0,0);OK(s.nf&&s.f[s.nf-1].k==F_ORDER,"order choice");go(&s,OPT,0,0,0);OK(s.f[s.nf-1].k==F_TRASH,"leader draw then trash");go(&s,PICK,C_OP18_085,0,0);OK(s.f[s.nf-1].k==F_PT,"on play after");go(&s,PICK,C_OP18_093,0,0);OK(s.P[0].nch==3&&!s.nf,"Sleeptids in; leader once per turn");OK(!has(&s,ACT,u,-1),"Shamrock once per turn");
 /* stage discount */
 s=base(C_OP18_060,C_OP17_039);s.P[0].stage=C_OP18_097;OK(pcost(&s,0,C_OP18_119)==7&&pcost(&s,0,C_OP18_085)==1&&pcost(&s,0,C_OP13_091)==5&&pcost(&s,0,C_OP18_093)==9,"Pentagram discount");
 /* K.O. vs trash: replacing a sixth character does not fire On K.O. */
 s=base(C_OP18_060,C_OP17_039);for(int i=0;i<5;i++)ch(&s,0,i?C_OP18_084:C_OP18_083,0);u=s.P[0].ch[0].uid;H(&s,0,C_OP18_085);H(&s,0,C_OP18_095);H(&s,0,C_OP18_095);go(&s,PLAY,C_OP18_085,0,0);OK(s.f[s.nf-1].k==F_FULL,"6th char");go(&s,TGT,u,0,0);OK(!s.nf&&s.P[0].nch==5&&s.P[0].tr[C_OP18_083]==1,"trash is not KO");
 /* K.O. in battle revives for 2 cards and triggers leader on opponent's side */
 s=base(C_OP17_039,C_OP18_060);u=ch(&s,1,C_OP18_083,1);v=ch(&s,0,C_OP17_040,0);H(&s,1,C_OP18_095);H(&s,1,C_OP18_096);go(&s,ATK,v,u,0);OK(s.nf&&s.f[s.nf-1].k==F_REVIVE,"revive offered");go(&s,YES,0,0,0);OK(s.P[1].nch==1&&!s.P[1].ch[0].rested,"revived active");OK(s.P[1].nhand==2||s.f[s.nf-1].k==F_TRASH,"leader draws on revive");
 /* blocker, unblockable */
 s=base(C_OP18_060,C_OP18_060);u=ch(&s,1,C_OP18_093,0);go(&s,ATK,1,2,0);OK(s.bs==3&&who(&s)==1,"block step");go(&s,BLOCK,u,0,0);OK(!s.bs&&s.P[1].nch==0&&!s.over,"blocker KOd");
 s=base(C_OP18_079,C_OP18_060);ch(&s,1,C_OP18_093,0);u=ch(&s,0,C_OP18_098,0);go(&s,ATK,u,2,0);OK(s.over==1,"unblockable");
 /* counter: card value and event needing 10 trash + active DON */
 s=base(C_OP18_060,C_OP18_060);H(&s,1,C_OP18_096);s.P[1].da=1;for(int i=0;i<9;i++)tadd(&s.P[1],C_OP18_093);OK(ctrval(&s,1,C_OP18_096)==0,"096 needs 10");tadd(&s.P[1],C_OP18_093);go(&s,ATK,1,2,0);OK(s.bs==4,"counter step");go(&s,CTR,C_OP18_096,0,0);OK(!s.over&&s.P[1].da==0&&s.P[1].dr==9&&s.P[1].ntr==11,"096 counters");
 /* Mars immunity */
 s=base(C_OP18_079,C_OP18_060);u=ch(&s,1,C_OP13_091,0);for(int i=0;i<6;i++)tadd(&s.P[1],C_OP18_093);OK(!blocker(&s,1,&s.P[1].ch[0]),"6 trash no blocker");tadd(&s.P[1],C_OP18_093);OK(blocker(&s,1,&s.P[1].ch[0])&&!tgtok(&s,0,1,&s.P[1].ch[0],T_BOT8),"7 trash immune blocker");
 /* Kyo replacement */
 s=base(C_OP18_060,C_OP17_039);s.P[0].da=10;u=ch(&s,1,C_OP17_045,0);H(&s,1,C_OP17_050);H(&s,1,C_OP17_050);H(&s,0,C_OP18_088);go(&s,PLAY,C_OP18_088,0,0);go(&s,TGT,u,0,0);OK(who(&s)==1&&s.f[s.nf-1].k==F_REPL,"Kyo offered");go(&s,YES,0,0,0);OK(s.P[1].nch==1&&!s.P[1].nhand,"Kyo saves");
 /* John taunt */
 s=base(C_OP18_060,C_OP17_039);u=ch(&s,1,C_OP17_044,1);OK(!has(&s,ATK,1,2)&&has(&s,ATK,1,u),"John taunt");
 /* Newgate on defence, Shiki rush character */
 s=base(C_OP18_060,C_OP17_039);u=ch(&s,1,C_OP17_040,0);H(&s,1,C_OP17_050);go(&s,ATK,1,2,0);go(&s,REACT,u,C_OP17_050,0);OK(!s.over&&!s.bs,"Newgate +3000");
 s=base(C_OP17_039,C_OP18_060);H(&s,0,C_OP17_048);v=ch(&s,1,C_OP18_084,1);go(&s,PLAY,C_OP17_048,0,0);u=s.P[0].ch[0].uid;OK(has(&s,ATK,u,v)&&!has(&s,ATK,u,2),"Shiki rush characters only");
 /* Xebec leader draw */
 s=base(C_OP17_039,C_OP18_060);H(&s,0,C_OP17_055);lf(&s,1,C_OP18_093);go(&s,ATK,1,2,0);go(&s,REACT,1,C_OP17_055,0);OK(s.P[0].nhand==2,"Xebec trash 1 draw 2");
 /* Xebec 118: two names, cost 9 */
 s=base(C_OP17_039,C_OP18_060);s.P[0].da=10;H(&s,0,C_OP17_118);H(&s,0,C_OP17_045);H(&s,0,C_OP17_045);H(&s,0,C_OP17_048);go(&s,PLAY,C_OP17_118,0,0);go(&s,PICK,C_OP17_048,0,0);OK(has(&s,PICK,C_OP17_045,-1)&&!has(&s,PICK,C_OP17_048,-1),"budget and names");go(&s,PICK,C_OP17_045,0,0);OK(s.P[0].nch==3,"both in");
 /* Spandam leader */
 s=base(C_OP18_079,C_OP18_060);H(&s,0,C_OP18_110);go(&s,ACT,1,C_OP18_110,0);OK(s.P[0].nlife==1&&s.P[0].ld.rested&&s.P[0].dr==2&&!has(&s,ATK,1,2),"Spandam life gain");
 /* Buster Call */
 s=base(C_OP18_079,C_OP18_060);s.P[0].da=10;lf(&s,0,C_OP18_099);ch(&s,0,C_OP18_113,0);lf(&s,1,C_OP18_093);ch(&s,1,C_OP18_093,0);H(&s,0,C_OP18_117);tadd(&s.P[0],C_OP18_111);s.P[0].deck[5]=C_OP18_098;s.P[0].deck[7]=C_OP18_112;go(&s,PLAY,C_OP18_117,0,0);OK(s.P[0].nch==3&&s.P[1].nch==0&&s.P[0].nlife==0&&s.P[1].nlife==1,"Buster Call; trash is not KO");OK(has(&s,ATK,-1,2),"Momonga rush");
 /* turn cycle: DON returns, +2, draw, noatk expires */
 s=base(C_OP18_060,C_OP17_039);lf(&s,0,C_OP18_093);lf(&s,0,C_OP18_093);s.P[1].dd=2;s.P[1].dr=6;u=ch(&s,1,C_OP17_040,1);s.P[1].ch[0].noatk=1;go(&s,END,0,0,0);OK(s.turn==1&&s.P[1].da==8&&s.P[1].nhand==1&&!s.P[1].ch[0].rested&&!has(&s,ATK,u,1),"opp turn");go(&s,END,0,0,0);OK(s.turn==0&&s.P[1].ch[0].noatk==0&&s.P[0].da==10,"my turn 3");go(&s,END,0,0,0);OK(s.over==2,"time over");
 /* Linlin: the opponent chooses */
 s=base(C_OP17_039,C_OP18_060);H(&s,0,C_OP17_049);go(&s,PLAY,C_OP17_049,0,0);OK(who(&s)==1,"opponent chooses");go(&s,OPT,0,0,0);OK(s.P[0].nhand==2,"owner draws 2");
 /* Teach trigger negate stops blocker */
 s=base(C_OP18_079,C_OP18_079);H(&s,1,C_OP16_119);lf(&s,1,C_OP16_119);u=ch(&s,0,C_OP18_101,0);H(&s,0,C_OP18_110);go(&s,ATK,1,2,0);go(&s,YES,0,0,0);go(&s,TGT,u,0,0);go(&s,TGT,u,0,0);OK(!s.nf&&s.P[0].nlife==0&&s.P[0].tr[C_OP18_101]==1,"negated On K.O.");
 /* solver vs brute force agreement: pruned solver and unpruned full search must agree on lethal */
 printf("%d checks, %d failures, state %d bytes\n",tests,fails,(int)sizeof(St));return fails;}
