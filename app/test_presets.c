/* Regression tests for the three in-game attachment presets. */
#include "engine.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static Catalog c,one;
static Kit k;
static char data[CATALOG_TEXT_SIZE],err[200];
static int eq(const char*a,const char*b){return !strcmp(a,b);}
static int idx(const Catalog*c,const char*name){for(int j=0;j<c->count;j++)if(eq(c->items[j].name,name))return j;return -1;}
static int slot(const Item*i){return eq(i->category,"Optic")?0:eq(i->category,"Grip")?1:eq(i->category,"Muzzle")?2:-1;}
static const char*expected[][2]={
 {"Faction starter rifle","STANAG 20 RND Magazine"},{"AK74","AK74 30 RND Magazine"},
 {"T-21","STANAG 30 RND Magazine"},{"M4","STANAG 30 RND Magazine"},{"Galil","Galil 35 RND Magazine"},
 {"TCX-SPR","TCX-SPR 28 RND Magazine"},{"FAL","FAL 20 RND Magazine"},
 {"AMP-9","AMP-9 15 RND Magazine"},{"MP5","MP5 20 RND Magazine"},
 {"PP-19 Bizon","PP-19 Bizon 53 RND Magazine"},{"PP-19 Vityaz","PP-19 Vityaz 30 RND Magazine"},
 {"Super-45","Super-45 13 RND Magazine"},{"SVD","SVD 5 RND Magazine"},
 {"MK22","MK22 5 RND Magazine"},{"M14","M14 10 RND Magazine"},{"BMR-308","FAL 10 RND Magazine"},
 {"GGX 17","GGX 17 RND Magazine"},{"GGX 18","GGX 17 RND Magazine"},{"M1911","M1911 7 RND Magazine"},{"Deagle","Deagle 7 RND Magazine"},
 {"M500",NULL},{"MP43",NULL},{"SKS",NULL},{"Mosin Nagant",NULL},{"Scout Rifle TD",NULL},{"Judge",NULL}
};
static int validate(const Catalog*c,const Kit*k,int mode){
 assert(check(k)&&k->attachments==mode&&k->total<=k->budget);
 const Item*w[3]={0},*mag[3]={0};int filled[3][3]={{0}},counts[3]={0},side=0;
 for(int j=0;j<k->n;j++)if(is_weapon(k->lines[j].item)){int o=k->lines[j].owner;w[o]=k->lines[j].item;side|=(o==2);}
 for(int j=0;j<k->n;j++){
  const Line*l=&k->lines[j];const Item*i=l->item;int s=slot(i),o=l->owner;
  if(s>=0||eq(i->category,"Magazine")){
   assert(w[o]&&part_fits(c,(int)(w[o]-c->items),(int)(i-c->items))&&!part_excluded(c,(int)(w[o]-c->items),(int)(i-c->items)));
   if(s>=0){assert(!filled[o][s]++);counts[o]++;}
   else {assert(!mag[o]);mag[o]=i;}
  }
 }
 for(int o=1;o<=2;o++)if(w[o]){
  if(mode==ATT_NONE){
   int found=0;assert(counts[o]==0);
   for(unsigned j=0;j<sizeof expected/sizeof expected[0];j++)if(eq(w[o]->name,expected[j][0])){
    assert(expected[j][1]?(mag[o]&&eq(expected[j][1],mag[o]->name)):!mag[o]);found=1;
   }
   assert(found);
  }else if(mode==ATT_FULL){
   int available[3]={0};
   for(int p=0;p<c->count;p++){int s=slot(&c->items[p]);
    if(s>=0&&c->items[p].enabled&&part_fits(c,(int)(w[o]-c->items),p)&&!part_excluded(c,(int)(w[o]-c->items),p))available[s]=1;
   }
   for(int s=0;s<3;s++)assert(filled[o][s]==available[s]);
  }else assert(counts[o]<=(o==1?2:1));
 }
 return side;
}
int main(void){
 FILE*f=fopen("catalog.csv","rb");assert(f);size_t n=fread(data,1,sizeof data-1,f);data[n]=0;fclose(f);
 assert(parse_catalog(&c,data,err));
 int all=0,sideSeen=0;
 for(int mode=0;mode<ATT_COUNT;mode++){
  int count=0,near=0;long long sum=0;
  for(int r=0;r<roleCount;r++)for(int side=0;side<=1;side++)for(int b=0;b<3;b++)for(int i=0;i<15;i++){
   int budget=b==0?4000:b==1?10000:50000;
   assert(roll_with_attachments(&c,r,budget,side,i%TEAM_COUNT,mode,&k));validate(&c,&k,mode);assert(k.team==i%TEAM_COUNT);
   if(!side)for(int j=0;j<k.n;j++)assert(!eq(k.lines[j].item->category,"Sidearm"));
   if(b==1){count++;near+=k.total>=9800;sum+=k.total;}all++;
  }
  printf("%s: $10k mean $%lld; %d/%d rolls within 2%%\n",attachment_names[mode],sum/count,near,count);
 }
 // Force every stock primary (including chamber and cylinder-style items).
 for(unsigned p=0;p<sizeof expected/sizeof expected[0];p++){
  int wi=idx(&c,expected[p][0]);assert(wi>=0);one=c;
  if(eq(c.items[wi].category,"Primary")){
   for(int i=0;i<one.count;i++)if(eq(one.items[i].category,"Primary"))one.items[i].enabled=(i==wi);
   for(int mode=ATT_NONE;mode<=ATT_FULL;mode+=2){assert(roll_with_attachments(&one,5,50000,0,TEAM_GREEN,mode,&k));validate(&one,&k,mode);}
  }else{
   for(int i=0;i<one.count;i++)if(eq(one.items[i].category,"Sidearm"))one.items[i].enabled=(i==wi);
   for(int mode=ATT_NONE;mode<=ATT_FULL;mode+=2){
    int seen=0;for(int t=0;t<25&&!seen;t++){assert(roll_with_attachments(&one,5,50000,1,TEAM_BLUE,mode,&k));seen=validate(&one,&k,mode);}
    assert(seen);sideSeen++;
   }
  }
 }
 // None never substitutes an upgrade if the baseline is unavailable.
 one=c;int ak=idx(&one,"AK74"),base=idx(&one,"AK74 30 RND Magazine");
 for(int i=0;i<one.count;i++)if(eq(one.items[i].category,"Primary"))one.items[i].enabled=(i==ak);
 assert(set_part_excluded(&one,ak,base,1));
 assert(!roll_with_attachments(&one,5,50000,0,TEAM_BLUE,ATT_NONE,&k));
 assert(roll_with_attachments(&one,5,50000,0,TEAM_BLUE,ATT_MIXED,&k));validate(&one,&k,ATT_MIXED);
 assert(set_part_excluded(&one,ak,base,0));one.items[base].enabled=0;
 assert(!roll_with_attachments(&one,5,50000,0,TEAM_BLUE,ATT_NONE,&k));
 one.items[base].enabled=1;
 // Full respects global and per-weapon exclusions; no invented or duplicate upgrades.
 for(int p=0;p<one.count;p++)if(eq(one.items[p].category,"Optic"))one.items[p].enabled=0;
 for(int p=0;p<one.count;p++)if(eq(one.items[p].category,"Grip")&&part_fits(&one,ak,p))assert(set_part_excluded(&one,ak,p,1));
 assert(roll_with_attachments(&one,5,10000,0,TEAM_RED,ATT_FULL,&k));validate(&one,&k,ATT_FULL);
 // An unaffordable required slot means Full cannot return an incomplete kit.
 one=c;for(int i=0;i<one.count;i++){
  if(eq(one.items[i].category,"Primary"))one.items[i].enabled=(i==ak);
  if(eq(one.items[i].category,"Optic")&&part_fits(&one,ak,i))one.items[i].price=MAX_BUDGET;
 }
 assert(!roll_with_attachments(&one,5,10000,0,TEAM_GREEN,ATT_FULL,&k));
 assert(roll_with_attachments(&one,5,10000,0,TEAM_GREEN,ATT_NONE,&k));validate(&one,&k,ATT_NONE);
 printf("%d preset rolls checked across all roles, budgets and teams; all 21 primaries and all %d sidearms covered.\n",all,sideSeen/2);
 return 0;
}
