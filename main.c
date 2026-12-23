#include "art.h"
typedef unsigned short u16;
typedef unsigned char u8;
#define REG(a) (*(volatile u16*)(a))
#define A 1
#define B 2
#define SELECT 4
#define START 8
#define RIGHT 16
#define LEFT 32
#define UP 64
#define DOWN 128
#define INK 0x24c3
#define WHITE 0x73df
#define GOLD 0x2b5f
#define MINT 0x57f0
#define RED 0x2d7f
#define SRAM ((volatile u8*)0x0e000000)
static const char saveType[] __attribute__((used,aligned(4)))="SRAM_V113";
static u16 screen[38400] __attribute__((section(".ewram"),aligned(4)));
static const u16 *sprites[]={mon0,mon1,mon2,mon3,mon4,mon5};
static const char *names[]={"FRONDOE","KILNKIT","BRINRAY","COALCLAW","GLOAMFIN","BUDWING"};
static const char *types[]={"GRASS","FIRE","WATER","FIRE","WATER","GRASS"};
static const char *moves[]={"BRIAR","FLARE","SURGE","FLARE","SURGE","BRIAR"};
static const int element[]={0,1,2,1,2,0};
typedef struct {u8 id,hp,level,xp;} Mon;
typedef struct {
 unsigned seq,seed;
 u8 x,y,map,lock,seen,count,over,battle,allowed,steps;
 Mon team[6],wild;
 u8 bell,mist; // Occupy the two trailing padding bytes in the first release.
} Game;
_Static_assert(sizeof(Game)==48,"Save layout changed");
static Game g;
enum {TITLE,PICK,FIELD,FIGHT,PARTY,TALK,END,CONFIRM};
static int mode,sel,option,valid,turn,after,delay;
static const char *line1,*line2,*report;
static unsigned randomN(unsigned n){
 g.seed=g.seed*1664525+1013904223;
 return (g.seed>>8)%n;
}
static int maxhp(Mon m){return 10+2*m.level;}
static void restore(void){
 for(int i=0;i<g.count;i++)
  if(!g.lock||g.team[i].hp)g.team[i].hp=maxhp(g.team[i]);
}
// Alternate records. Commit the marker last so interrupted writes leave a valid slot.
static unsigned check(Game *p){
 unsigned h=87199;
 for(unsigned i=0;i<sizeof(Game);i++)h=h*33+((u8*)p)[i];
 return h;
}
static void save(void){
 g.seq++;
 volatile u8 *s=SRAM+(g.seq&1)*128;
 unsigned sum=check(&g);
 s[0]=0;
 for(unsigned i=0;i<sizeof(Game);i++)s[1+i]=((u8*)&g)[i];
 for(int i=0;i<4;i++)s[100+i]=sum>>(8*i);
 s[0]=0xa7;
 valid=1;
}
static void load(void){
 for(int k=0;k<2;k++){
  volatile u8 *s=SRAM+k*128;
  if(s[0]!=0xa7)continue;
  Game p;
  for(unsigned i=0;i<sizeof(p);i++)((u8*)&p)[i]=s[1+i];
  unsigned sum=0;
  for(int i=0;i<4;i++)sum|=(unsigned)s[100+i]<<(8*i);
  if(sum==check(&p)&&p.seq>g.seq&&p.count<=6&&p.count){g=p;valid=1;}
 }
}
static void dma(const void *src,void *dst){
 volatile unsigned *r=(volatile unsigned*)0x40000d4;
 r[0]=(unsigned)src;r[1]=(unsigned)dst;r[2]=0x84000000|19200;
}
static void syncFrame(void){
 while(REG(0x4000006)>=160){}
 while(REG(0x4000006)<160){}
}
static void box(int x,int y,int w,int h,u16 color){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)screen[(y+j)*240+x+i]=color;
}
static void panel(int x,int y,int w,int h){
 box(x,y,w,h,INK);box(x+2,y+2,w-4,h-4,MINT);box(x+3,y+3,w-6,h-6,INK);
}
static void text(int x,int y,const char *s,u16 color){
 while(*s&&x<=234){
  const u16 *p=letters+(*s++-32)*66;
  for(int j=0;j<11;j++)for(int i=0;i<6;i++)if(*p++)screen[(y+j)*240+x+i]=color;
  x+=6;
 }
}
static void num(int x,int y,int n){
 char s[]={48+n/10,48+n%10,0};text(x,y,s,WHITE);
}
static void draw(int x,int y,int w,int h,const u16 *src){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  u16 a=*src++;if(a)screen[(y+j)*240+x+i]=a;
 }
}
static void mon(int id,int x,int y){draw(x-24,y-44,48,48,sprites[id]);}
static void stats(int x,int y,Mon m){
 panel(x,y,110,39);
 text(x+7,y+4,names[m.id],WHITE);text(x+75,y+4,"LV",GOLD);num(x+89,y+4,m.level);
 box(x+8,y+17,94,4,0x4149);
 box(x+8,y+17,94*m.hp/maxhp(m),4,m.hp*3<maxhp(m)?RED:MINT);
 text(x+7,y+22,types[m.id],MINT);num(x+66,y+22,m.hp);text(x+79,y+22,"/",WHITE);num(x+86,y+22,maxhp(m));
}
static int animated;
// Copy only the old and new tile bounds during movement.
static void stepTo(int x,int y){
 int left=(x<g.x?x:g.x)*16,top=(y<g.y?y:g.y)*16-5;
 int width=x==g.x?16:32,height=y==g.y?21:37;
 const u16 *bg=g.map?route:town;
 volatile u16 *video=(volatile u16*)0x6000000;
 for(int step=4;step<=16;step+=4){
  for(int j=0;j<height;j++){
   int at=(top+j)*240+left;
   for(int i=0;i<width;i++)screen[at+i]=bg[at+i];
  }
  if(!g.map)draw(112,76,16,20,elder);
  draw(16*g.x+(x-g.x)*step,16*g.y-4+(y-g.y)*step-(step<16),16,20,hero);
  syncFrame();
  for(int j=0;j<height;j++){
   int at=(top+j)*240+left;
   for(int i=0;i<width;i++)video[at+i]=screen[at+i];
  }
 }
 animated=1;
}
static void field(void){
 dma(g.map?route:town,screen);
 if(!g.map)draw(112,76,16,20,elder);
 draw(16*g.x,16*g.y-4,16,20,hero);
 box(0,0,240,13,INK);text(5,1,g.map?"01 / ASH REEF":"CINDER PORT",WHITE);
 text(115,1,g.lock?"NUZLOCKE":"CLASSIC",GOLD);text(181,1,"START LOG",MINT);
}
static void render(void){
 if(mode==TITLE||mode==PICK||mode==CONFIRM){
  dma(coast,screen);
  panel(84,7,72,21);text(99,12,"O P A L",GOLD);
  for(int i=0;i<3;i++){
   mon(i,42+78*i,92);int x=9+78*i;
   box(x,99,66,14,mode==PICK&&sel==i?GOLD:INK);
   text(x+10,101,names[i],mode==PICK&&sel==i?INK:WHITE);
  }
  panel(3,116,234,43);
  if(mode==TITLE){
   text(12,122,valid?"A CONTINUE     START NEW GAME":"A CHOOSE PARTNER   MGBA: X",WHITE);
   text(12,138,option?"SELECT  NEW RUN / NUZLOCKE ON":"SELECT  NEW RUN / NUZLOCKE OFF",GOLD);
  }else if(mode==CONFIRM){
   text(12,122,"REPLACE YOUR SAVE WITH THIS TEAM?",RED);text(12,138,"START YES      B BACK",WHITE);
  }else{
   text(12,122,types[sel],GOLD);text(65,122,"A TAKE (X)  B BACK (Z)",WHITE);
   text(12,138,option?"FIRST WILD ONLY / FAINT = LOST":"CLASSIC   MGBA: USE ARROWS + X",MINT);
  }
 }else if(mode==FIGHT){
  dma(arena,screen);mon(g.wild.id,178,61);mon(g.team[0].id,59,104);
  stats(5,6,g.wild);stats(125,71,g.team[0]);
  panel(2,112,236,47);text(10,117,report,WHITE);
  if(g.mist){
   box(0,49,120,13,INK);text(4,50,"MIST: TAP BLOCKS 2",MINT);
  }
  const char *cmd[]={moves[g.team[0].id],"TAP",g.allowed?"CATCH":"LOCKED","RUN"};
  for(int i=0;i<4;i++){
   box(9+i*56,134,53,17,i==sel?GOLD:0x4149);
   text(15+i*56,137,cmd[i],i==sel?INK:WHITE);
  }
 }else{
  field();
  if(mode==PARTY){
   panel(15,14,210,144);text(24,20,"PARTY   A LEAD   START SAVE",GOLD);
   for(int i=0;i<g.count;i++){
    Mon m=g.team[i];int y=36+14*i;
    text(24,y,i==sel?">":" ",GOLD);text(35,y,names[m.id],i==sel?GOLD:WHITE);
    text(98,y,"LV",MINT);num(112,y,m.level);
    if(!m.hp)text(143,y,g.lock?"LOST":"FAINT",RED);
    else {text(135,y,"HP",MINT);num(150,y,m.hp);text(164,y,"/",WHITE);num(172,y,maxhp(m));}
   }
   text(24,121,g.bell==2?"BELL FOUND / MIST UNLOCKED":g.bell?"BELL / RETURN TO PORT ELDER":"BELL / READ THE EAST REEF STONE",MINT);
   text(24,137,g.lock&&g.seen?"B CLOSE   REEF CATCH USED":"B CLOSE   REEF CATCH OPEN",WHITE);
  }else if(mode==TALK||mode==END){
   panel(3,113,234,46);
   text(12,120,mode==END?"THE TIDE TOOK YOUR LAST PARTNER.":line1,GOLD);
   text(12,136,mode==END?"RUN ENDED.  A TITLE":line2,WHITE);
  }
 }
 syncFrame();dma(screen,(void*)0x6000000);
}
static void say(const char *a,const char *b,int next){
 line1=a;line2=b;after=next;mode=TALK;
}
static void begin(void){
 unsigned seq=g.seq;
 g=(Game){.seq=seq,.seed=turn+17,.x=6,.y=6,.lock=option,.count=1};
 g.team[0]=(Mon){sel,20,5,0};save();
 say("ELDER: THE SEA ONCE SWALLOWED FIRE.","EAST TO ASH REEF. START FOR LOG.",FIELD);
}
static void encounter(void){
 g.wild=(Mon){3+randomN(3),16,3,0};
 g.allowed=!g.lock||!g.seen;g.seen=1;g.battle=1;g.steps=0;g.mist=g.bell==2;
 sel=0;mode=FIGHT;report=g.allowed?"WILD! WEAKEN IT OR TRY CATCH.":"REEF LIMIT USED. NO MORE CATCHES.";
 save();
}
static void finish(const char *a,const char *b){
 g.battle=0;save();say(a,b,g.over?END:FIELD);
}
static void battle(int k){
 if(k&(LEFT|UP))sel=(sel+3)%4;
 if(k&(RIGHT|DOWN))sel=(sel+1)%4;
 if(k&B)sel=3;
 if(!(k&A))return;
 Mon *m=g.team,*w=&g.wild;
 if(sel==3){finish("YOU SLIPPED AWAY.","A RETURN");return;}
 if(sel==2){
  if(!g.allowed||g.count==6){report=g.count==6?"PARTY FULL.":"FIRST ENCOUNTER ALREADY USED.";return;}
  if(w->hp<=8||randomN(16)<20-w->hp){
   g.team[g.count++]=*w;finish("CAUGHT! ADDED TO YOUR PARTY.","START OPENS YOUR PARTY.");return;
  }
  report="IT BROKE FREE AND STRUCK BACK!";
 }else{
  int adv=(element[m->id]+3-element[w->id])%3;
  int damage=sel?4:(adv==1?11:adv==2?5:7)+m->level-5;
  report=sel?"LIGHT HIT. IT STRUCK BACK!":adv==1?"STRONG HIT! IT STRUCK BACK.":adv==2?"RESISTED. IT STRUCK BACK.":"HIT! IT STRUCK BACK.";
  if(damage>=w->hp){
   int up=0;
   for(int i=0;i<g.count;i++){
    Mon *p=g.team+i;
    if(p->hp&&p->level<30&&++p->xp>=2){p->xp=0;p->level++;p->hp+=2;up=1;}
   }
   finish("WILD FOE DEFEATED.",up?"LEVEL UP!":"THE PARTY SHARED EXPERIENCE.");return;
  }
  w->hp-=damage;
 }
 int hit=3+randomN(3);
 if(sel==1&&g.mist){hit-=2;g.mist=0;report="SEA MIST BLOCKED 2 DAMAGE!";}
 if(m->hp<=hit){
  m->hp=0;
  for(int i=1;i<g.count;i++)if(g.team[i].hp){
   Mon tmp=*m;*m=g.team[i];g.team[i]=tmp;sel=0;
   report=g.lock?"PARTNER LOST. NEXT PARTNER IN!":"FAINTED. NEXT PARTNER IN!";save();return;
  }
  if(g.lock){g.over=1;g.battle=0;save();mode=END;}
  else{restore();g.map=0;g.x=6;g.y=6;finish("YOU WOKE UP IN CINDER PORT.","YOUR TEAM IS HEALTHY.");}
 }else{m->hp-=hit;save();}
}
static void walk(int held,int k){
 if(k&START){mode=PARTY;sel=0;return;}
 int x=g.x,y=g.y,z=g.map;
 if(k&A){
  if(!z&&y==5&&x==3){restore();save();say("CLINIC / TEAM HEALED.","YOUR JOURNEY WAS SAVED.",FIELD);}
  else if(!z&&((x==7&&(y==4||y==6))||(y==5&&(x==6||x==8))))
   {
    if(g.bell==1){
     g.bell=2;save();
     say("ELDER: RING IT TO CALL SEA MIST.","FIRST TAP BLOCKS 2 DAMAGE AT REEF.",FIELD);
    }else if(g.bell==2)say("ELDER: THE SEA LENT US THAT BELL.","ONE DAY IT WILL ASK FOR IT BACK.",FIELD);
    else say("ELDER: I HEARD A BELL IN THE ASH.","CHECK THE BLUE STONE EAST OF HERE.",FIELD);
   }
  else if(z&&x>=11&&x<=13&&y>=2&&y<=4)
   {
    if(!g.bell){
     g.bell=1;save();
     say("A SHELL BELL RINGS UNDER THE STONE.","SHOW IT TO THE ELDER IN PORT.",FIELD);
    }else say("THE FIRST SAILORS CARVED A VOW.","WHEN FIRE WAKES, CALL THE SEA.",FIELD);
   }
  else say(z?"TALL GRASS HIDES WILD CREATURES.":"HEAL BELOW THE RED DOOR WITH A.",z?"WEST TO PORT. EAST TO THE STONE.":"EAST TO ROUTE 01. START FOR SAVE.",FIELD);
  return;
 }
 if(!(held&240)){delay=0;return;}
 if(delay&&!(k&240)){delay--;return;}
 delay=1;
 if(held&RIGHT)x++;else if(held&LEFT)x--;else if(held&UP)y--;else y++;
 if(x==15&&!z&&y>=4&&y<=6){x=0;z=1;}
 if(x<0&&z&&y>=4&&y<=6){x=14;z=0;}
 if(x<0||x>=15||y<1||y>=10)return;
 char t=terrain[z][y][x];
 if(t=='~'||t=='t'||t=='h'||t=='n'||t=='s')return;
 if(z==g.map)stepTo(x,y);
 g.x=x;g.y=y;g.map=z;
 if(z!=0&&t=='g'&&(++g.steps>=5||randomN(4)==0))encounter();
}
int main(void){
 REG(0x4000000)=0x403;load();option=g.lock;render();
 int old=0;
 for(;;){
  syncFrame();turn++;
  int held=~REG(0x4000130)&1023,k=held&~old;old=held;
  if(!k&&mode!=FIELD)continue;
  if(mode==FIELD){
   animated=0;int x=g.x,y=g.y;walk(held,k);
   if(mode==FIELD&&(animated||(x==g.x&&y==g.y)))continue;
  }else if(mode==TITLE){
   if(k&SELECT)option=!option;
   if((k&A)&&valid){mode=g.over?END:g.battle?FIGHT:FIELD;sel=0;report="BATTLE RESUMED.";}
   else if(k&(A|START)){mode=PICK;sel=0;}
  }else if(mode==PICK){
   if(k&LEFT)sel=(sel+2)%3;
   if(k&RIGHT)sel=(sel+1)%3;
   if(k&B)mode=TITLE;
   if(k&A){if(valid)mode=CONFIRM;else begin();}
  }else if(mode==CONFIRM){if(k&B)mode=PICK;else if(k&START)begin();}
  else if(mode==END){if(k&A)mode=TITLE;}
  else if(mode==FIGHT)battle(k);
  else if(mode==TALK){if(k&(A|B))mode=after;}
  else if(mode==PARTY){
   if(k&UP)sel=(sel+g.count-1)%g.count;
   if(k&DOWN)sel=(sel+1)%g.count;
   if(k&B)mode=FIELD;
   if((k&A)&&g.team[sel].hp){Mon m=g.team[0];g.team[0]=g.team[sel];g.team[sel]=m;sel=0;save();}
   if(k&(START|SELECT)){save();say("JOURNEY SAVED.","A RETURN",FIELD);}
  }
  render();
 }
}
