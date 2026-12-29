#include "engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
const char *attachment_names[]={"None","Mixed","Full"};
const char *roles[]={"Random role","Assault","Medic","Recon","Support","Wildcard"};
const char *team_names[]={"Red","Green","Blue"};
const char *team_styles[]={"Valkyra / Combat and objectives","Manticore / Hot Zone and teamwork","Lonestar / FOBs and support"};
const int budgets[]={4000,5000,6000,7000,8000,9000,10000,12500,15000,20000,25000,30000,35000,40000,45000,50000};
const int roleCount=6,budgetCount=sizeof(budgets)/sizeof(budgets[0]);
unsigned rng=12345678;
static unsigned rnd(unsigned n){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return n?rng%n:0;}
static int eq(const char*a,const char*b){return strcmp(a,b)==0;}
static void cp(char *d,const char *s,int n){int i=0;while(s[i]&&i<n-1){d[i]=s[i];i++;}d[i]=0;}
static int number(const char *s,int min,int max,int *out){int n=0;if(!*s)return 0;while(*s){if(*s<'0'||*s>'9'||n>1000000)return 0;n=n*10+*s++-'0';}if(n<min||n>max)return 0;*out=n;return 1;}
/* Read one CSV record; supports quotes, escaped quotes, blank lines and CRLF. */
static int csvline(const char **src,char f[7][320]){
 const char *p=*src;int col=0,i=0,q=0;
 if(!*p)return 0;
 while(*p){char ch=*p++;
   if(ch=='"'&&q&&*p=='"'){ch=*p++;}
   else if(ch=='"'&&(q||i==0)){q=!q;continue;}
   else if(!q&&(ch==','||ch=='\r'||ch=='\n')){
     f[col][i]=0;i=0;
     if(ch==','){if(++col>6)return -1;continue;}
     if(ch=='\r'&&*p=='\n')p++;
     *src=p;return col==6?1:(col==0&&!f[0][0]?2:-1);
   }
   if(i>=319)return -1;
   f[col][i++]=ch;
 }
 f[col][i]=0;*src=p;return col==6&&!q?1:-1;
}
int parse_catalog(Catalog*c,const char *src,char*err){
 static char f[7][320];int line=0,n;
 c->count=0;
 memset(c->excluded,0,sizeof c->excluded);
 if((unsigned char)src[0]==0xef&&(unsigned char)src[1]==0xbb&&(unsigned char)src[2]==0xbf)src+=3;
 while((n=csvline(&src,f))!=0){line++;
   if(n==2)continue;
   if(n!=1){sprintf(err,"Invalid CSV on row %d (expected 7 columns).",line);return 0;}
   if(line==1){if(!eq(f[0],"category")||!eq(f[2],"price")||!eq(f[6],"enabled")){strcpy(err,"Invalid catalog header.");return 0;}continue;}
   if(c->count>=MAX_ITEMS){strcpy(err,"Catalog limit: 256 items.");return 0;}
   Item *it=&c->items[c->count];
   if(!*f[0]||!*f[1]||strlen(f[0])>=sizeof(it->category)||strlen(f[1])>=sizeof(it->name)||strlen(f[3])>=sizeof(it->group)||strlen(f[4])>=sizeof(it->fits)||!number(f[2],0,1000000,&it->price)||!number(f[5],1,500,&it->units)){
     sprintf(err,"Invalid item fields on row %d.",line);return 0;
   }
   if(eq(f[6],"yes")||eq(f[6],"YES")||eq(f[6],"1"))it->enabled=1;
   else if(eq(f[6],"no")||eq(f[6],"NO")||eq(f[6],"0"))it->enabled=0;
   else{sprintf(err,"Use yes/no in enabled on row %d.",line);return 0;}
   cp(it->category,f[0],sizeof it->category);cp(it->name,f[1],sizeof it->name);cp(it->group,f[3],sizeof it->group);cp(it->fits,f[4],sizeof it->fits);c->count++;
 }
 if(!c->count){strcpy(err,"Catalog contains no items.");return 0;}return 1;
}
/* Serialize the built-in/edited catalog to round-trip CSV with quoting. */
static int put_char(char **p,char *end,char ch){
 if(*p>=end)return 0;
 *(*p)++=ch;return 1;
}
static int put_string(char **p,char *end,const char *s){
 while(*s)if(!put_char(p,end,*s++))return 0;
 return 1;
}
static int quoted(char **p,char *end,const char *s){
 if(!put_char(p,end,'"'))return 0;
 while(*s){
  if(*s=='"'&&!put_char(p,end,'"'))return 0;
  if(!put_char(p,end,*s++))return 0;
 }
 return put_char(p,end,'"');
}
int format_catalog(const Catalog*c,char*text,int capacity){
 if(capacity<1||c->count<1||c->count>MAX_ITEMS)return 0;
 char *p=text,*end=text+capacity-1;
 if(!put_string(&p,end,"category,name,price,group,compatible,units,enabled\n"))return 0;
 for(int i=0;i<c->count;i++){
  const Item *it=&c->items[i];char number[32];
  if(!quoted(&p,end,it->category)||!put_char(&p,end,',')||!quoted(&p,end,it->name)||!put_char(&p,end,','))return 0;
  sprintf(number,"%d,",it->price);
  if(!put_string(&p,end,number)||!quoted(&p,end,it->group)||!put_char(&p,end,',')||!quoted(&p,end,it->fits)||!put_char(&p,end,','))return 0;
  sprintf(number,"%d,%s\n",it->units,it->enabled?"yes":"no");
  if(!put_string(&p,end,number))return 0;
 }
 *p=0;return 1;
}
static int fits(const Item *a,const char *name){
 const char *p=a->fits;int len=(int)strlen(name);while(*p){const char *end=p;while(*end&&*end!=';')end++;if(end-p==len&&strncmp(p,name,len)==0)return 1;p=*end?end+1:end;}return 0;
}
/* Weapon-specific availability is independent of global item availability. */
int is_weapon(const Item *it){return eq(it->category,"Primary")||eq(it->category,"Sidearm");}
int is_part(const Item *it){return eq(it->category,"Magazine")||eq(it->category,"Optic")||eq(it->category,"Grip")||eq(it->category,"Muzzle");}
int part_fits(const Catalog*c,int w,int p){
 return w>=0&&w<c->count&&p>=0&&p<c->count&&is_weapon(&c->items[w])&&is_part(&c->items[p])&&fits(&c->items[p],c->items[w].name);
}
int part_excluded(const Catalog*c,int w,int p){
 if(!part_fits(c,w,p))return 1;
 return (c->excluded[w][p/8]>>(p%8))&1;
}
int set_part_excluded(Catalog*c,int w,int p,int excluded){
 if(!part_fits(c,w,p))return 0;
 unsigned char mask=(unsigned char)(1u<<(p%8));
 if(excluded)c->excluded[w][p/8]|=mask;else c->excluded[w][p/8]&=(unsigned char)~mask;
 return 1;
}
/* Escaped names allow catalog changes/reordering without shifting exclusions. */
static int rule_name(char **p,char *end,const char*s){
 const char *hex="0123456789ABCDEF";
 while(*s){unsigned char v=(unsigned char)*s++;
  if(!put_char(p,end,hex[v>>4])||!put_char(p,end,hex[v&15]))return 0;
 }
 return 1;
}
int format_rules(const Catalog*c,char*text,int capacity){
 if(capacity<1)return 0;
 char*p=text,*end=text+capacity-1;
 if(!put_string(&p,end,"WD_WEAPON_RULES_1\n"))return 0;
 for(int w=0;w<c->count;w++)if(is_weapon(&c->items[w]))
  for(int a=0;a<c->count;a++)if(part_fits(c,w,a)&&part_excluded(c,w,a)){
   if(!rule_name(&p,end,c->items[w].name)||!put_char(&p,end,'\t')||
      !rule_name(&p,end,c->items[a].category)||!put_char(&p,end,'\t')||
      !rule_name(&p,end,c->items[a].name)||!put_char(&p,end,'\n'))return 0;
  }
 *p=0;return 1;
}
static int from_hex(int ch){if(ch>='0'&&ch<='9')return ch-'0';if(ch>='A'&&ch<='F')return ch-'A'+10;if(ch>='a'&&ch<='f')return ch-'a'+10;return -1;}
static int read_rule_name(const char**p,char*out,int cap,int delim){
 int n=0;while(**p&&**p!=delim){
  int hi=from_hex(**p);if(hi<0)return 0;(*p)++;
  int lo=from_hex(**p);if(lo<0||n>=cap-1||hi*16+lo==0)return 0;(*p)++;
  out[n++]=(char)(hi*16+lo);
 }
 if(**p!=delim)return 0;
 (*p)++;out[n]=0;return 1;
}
int parse_rules(Catalog*c,const char*text){
 static unsigned char parsed[MAX_ITEMS][MAX_ITEMS/8];memset(parsed,0,sizeof parsed);
 const char*header="WD_WEAPON_RULES_1\n";int len=(int)strlen(header);
 if(strncmp(text,header,len))return 0;
 const char*p=text+len;
 while(*p){
  char weapon[100],category[24],part[100];
  if(!read_rule_name(&p,weapon,100,'\t')||!read_rule_name(&p,category,24,'\t')||!read_rule_name(&p,part,100,'\n'))return 0;
  int w=-1,a=-1;
  for(int i=0;i<c->count;i++){
   if(is_weapon(&c->items[i])&&eq(c->items[i].name,weapon))w=i;
   if(is_part(&c->items[i])&&eq(c->items[i].category,category)&&eq(c->items[i].name,part))a=i;
  }
  if(part_fits(c,w,a))parsed[w][a/8]|=(unsigned char)(1u<<(a%8));
 }
 memcpy(c->excluded,parsed,sizeof parsed);return 1;
}
static const Item *pick_part(Catalog*c,const char*category,const Item*w){
 int wi=(int)(w-c->items);const Item *sel=0;int n=0;
 for(int i=0;i<c->count;i++){
  const Item*it=&c->items[i];
  if(!it->enabled||!eq(it->category,category)||!part_fits(c,wi,i)||part_excluded(c,wi,i))continue;
  if(rnd(++n)==0)sel=it;
 }return sel;
}
static const Item *pick(Catalog*c,const char*cat,const char*fit,const char*grp,const char*name){
 const Item *sel=0;int n=0;for(int i=0;i<c->count;i++){const Item *it=&c->items[i]; if(!it->enabled||!eq(it->category,cat)||(fit&&!fits(it,fit))||(grp&&!eq(it->group,grp))||(name&&!eq(it->name,name)))continue;if(rnd(++n)==0)sel=it;}return sel;
}
static int add(Kit*k,const Item*i,int n,const char*note){
 if(!i||n<1||k->n>=MAX_LINES)return 0;
 if(i->price>(k->budget-k->total)/n)return 0;
 Line *line=&k->lines[k->n++];line->item=i;line->qty=n;line->owner=0;cp(line->note,note?note:"",sizeof line->note);k->total+=i->price*n;return 1;
}
static int named(Catalog*c,Kit*k,const char*cat,const char*n,int q){return add(k,pick(c,cat,0,0,n),q,0);}
static int catadd(Catalog*c,Kit*k,const char*cat,int q){return add(k,pick(c,cat,0,0,0),q,0);}
static int internal(const Item*w){return eq(w->group,"Shotgun")||eq(w->group,"Internal")||eq(w->group,"Internal marksman")||eq(w->group,"Pistol (internal)");}
/* WARDOGS Season 3 progression co-unlocks, not necessarily the saved
 * default part or the smallest magazine in a weapon's compatibility list.
 * Internal/chamber-fed weapons use their included non-purchased feeding system.
 * See README for game data references. */
static const char *baseline_magazine(const Item*w){
 static const char *const map[][2]={
  {"Faction starter rifle","STANAG 20 RND Magazine"},
  {"AK74","AK74 30 RND Magazine"},
  {"T-21","STANAG 30 RND Magazine"},
  {"M4","STANAG 30 RND Magazine"},
  {"Galil","Galil 35 RND Magazine"},
  {"TCX-SPR","TCX-SPR 28 RND Magazine"},
  {"FAL","FAL 20 RND Magazine"},
  {"AMP-9","AMP-9 15 RND Magazine"},
  {"MP5","MP5 20 RND Magazine"},
  {"PP-19 Bizon","PP-19 Bizon 53 RND Magazine"},
  {"PP-19 Vityaz","PP-19 Vityaz 30 RND Magazine"},
  {"Super-45","Super-45 13 RND Magazine"},
  {"SVD","SVD 5 RND Magazine"},
  {"MK22","MK22 5 RND Magazine"},
  {"M14","M14 10 RND Magazine"},
  {"BMR-308","FAL 10 RND Magazine"},
  {"GGX 17","GGX 17 RND Magazine"},
  {"GGX 18","GGX 17 RND Magazine"},
  {"M1911","M1911 7 RND Magazine"},
  {"Deagle","Deagle 7 RND Magazine"}
 };
 for(unsigned i=0;i<sizeof(map)/sizeof(map[0]);i++)if(eq(w->name,map[i][0]))return map[i][1];
 return 0;
}
static const Item *pick_baseline(Catalog*c,const Item*w){
 const char *name=baseline_magazine(w);if(!name)return 0;
 const int wi=(int)(w-c->items);
 for(int i=0;i<c->count;i++)if(c->items[i].enabled&&eq(c->items[i].category,"Magazine")&&eq(c->items[i].name,name)&&part_fits(c,wi,i)&&!part_excluded(c,wi,i))return &c->items[i];
 return 0;
}
static int package(Catalog*c,Kit*k,const Item*w,int side){
 int start=k->n;if(!w||!add(k,w,1,0))return 0;
 const Item *a=pick(c,"Ammo",0,w->fits,0);
 if(!a)return 0;
 int rounds=0;
 if(!internal(w)){
   const Item *m=k->attachments==ATT_NONE?pick_baseline(c,w):pick_part(c,"Magazine",w);
   if(!m)return 0;
   int count=side?2:2+(int)rnd(2);
   /* Use fewer magazines when the chosen game magazine is large. */
   if(!side&&m->units>=40)count=2;
   char note[60];sprintf(note,k->attachments==ATT_NONE?"%d total incl. fitted; baseline":"%d total incl. fitted",count);
   if(!add(k,m,count,note))return 0;
   rounds=m->units*count;
 }else{
   rounds=side?12:eq(w->group,"Shotgun")?(18+6*rnd(2)):(20+10*rnd(2));
 }
 int lots=(rounds+a->units-1)/a->units;
 char note[60];sprintf(note,"%d per lot; %d rounds total",a->units,lots*a->units);
 if(!add(k,a,lots,note))return 0;
 for(int i=start;i<k->n;i++)k->lines[i].owner=side?2:1;
 return 1;
}
static const Item *weapon(Catalog*c,int role){
 const Item *p=0;int seen=0;
 for(int i=0;i<c->count;i++){
  const Item*w=&c->items[i];if(!w->enabled||!eq(w->category,"Primary"))continue;
  if(role==2&&!(eq(w->group,"SMG")||eq(w->group,"Shotgun")||eq(w->group,"Assault")))continue;
  if(role==3&&!(eq(w->group,"Marksman")||eq(w->group,"Internal")||eq(w->group,"Internal marksman")||eq(w->group,"Assault")))continue;
  if(role==4&&!(eq(w->group,"SMG")||eq(w->group,"Assault")||eq(w->group,"Shotgun")))continue;
  if(role==1&&!(eq(w->group,"SMG")||eq(w->group,"Assault")||eq(w->group,"Shotgun")))continue;
  if(rnd(++seen)==0)p=w;
 }return p;
}
/* Select affordable, enabled, compatible game items; optional choices never
 * cause a valid kit to be discarded for price reasons. */
static int optional_part_reserved(Catalog*c,Kit*k,const Item*w,const char*slot,int owner,int reserved){
 const Item *chosen=0;int n=0,wi=(int)(w-c->items);
 for(int i=0;i<c->count;i++){
  const Item *it=&c->items[i];
  if(!it->enabled||!eq(it->category,slot)||it->price>k->budget-k->total-reserved||!part_fits(c,wi,i)||part_excluded(c,wi,i))continue;
  if(rnd(++n)==0)chosen=it;
 }
 if(!chosen||!add(k,chosen,1,owner==1?"primary":"sidearm"))return 0;
 k->lines[k->n-1].owner=owner;return 1;
}
static int optional_part(Catalog*c,Kit*k,const Item*w,const char*slot,int owner){
 return optional_part_reserved(c,k,w,slot,owner,0);
}
/* Full selects one part per available catalog slot. Reserve the cheapest
 * valid choices for the remaining slots before making a random selection.
 * Slots with no compatible enabled item are left as None. */
static int full_parts(Catalog*c,Kit*k,const Item*w,const Item*side){
 const char *slots[]={"Optic","Grip","Muzzle"};
 const Item *weapons[]={w,side};int minimum[6],reserve=0;
 for(int j=0;j<6;j++){
  minimum[j]=-1;const Item*weapon=weapons[j/3];if(!weapon)continue;int wi=(int)(weapon-c->items);
  for(int p=0;p<c->count;p++){const Item*i=&c->items[p];
   if(i->enabled&&eq(i->category,slots[j%3])&&part_fits(c,wi,p)&&!part_excluded(c,wi,p)&&(minimum[j]<0||i->price<minimum[j]))minimum[j]=i->price;
  }
  if(minimum[j]>=0)reserve+=minimum[j];
 }
 if(reserve>k->budget-k->total)return 0;
 for(int j=0;j<6;j++)if(minimum[j]>=0){reserve-=minimum[j];if(!optional_part_reserved(c,k,weapons[j/3],slots[j%3],j/3+1,reserve))return 0;}
 return 1;
}
static int build(Catalog*c,Kit*k,int role,int budget,int sidearms,int team,int attachments){
 k->n=k->total=0;k->budget=budget;k->team=team;k->attachments=attachments;cp(k->role,roles[role],sizeof k->role);
 const Item *w=weapon(c,role);
 if(!package(c,k,w,0))return 0;
 int withSide=sidearms&&role!=2&&rnd(3)==0;
 const Item *side=withSide?pick(c,"Sidearm",0,0,0):0;
 if(withSide&&!package(c,k,side,1))return 0;
 /* Single armor and helmet, never levels 3/4. */
 if(rnd(4)!=0&&!catadd(c,k,"Armor",1))return 0;
 if(rnd(3)!=0&&!catadd(c,k,"Helmet",1))return 0;
 if(!catadd(c,k,"Vest",1))return 0;
 int compact=1;for(int j=0;j<k->n;j++)if(eq(k->lines[j].item->category,"Magazine")&&k->lines[j].qty>2)compact=0;
 const char *bag=role==2||withSide||role==3||role==4?"Operator Backpack":(compact&&rnd(3)==0?"Scout Backpack":(rnd(2)?"Field Backpack":"Operator Backpack"));
 if(!named(c,k,"Backpack",bag,1)){
   if(!catadd(c,k,"Backpack",1))return 0;
 }
 if(!named(c,k,"Revive","Emergency Resuscitator",1))return 0;
 if(!named(c,k,"Healing","Bandage",role==2?2+rnd(3):1+rnd(2)))return 0;
 if(role==2||rnd(4)==0){if(!named(c,k,"Healing","Individual First Aid Kit",1))return 0;}
 if(role==2){
   int t=rnd(3);
   if(t==0){if(!named(c,k,"Medic","Medical Bag",1))return 0;}
   else if(t==1){if(!named(c,k,"Medic","Defibrillator",1)||!named(c,k,"Medic","Battery",1))return 0;}
   else{if(!named(c,k,"Revive","Field Resuscitator",2))return 0;}
   if(!named(c,k,"Throwable",rnd(2)?"M18 Smoke Grenade: White":"M18 Smoke Grenade: Black",1))return 0;
 }else{
   if(role==3&&!named(c,k,"Utility",rnd(3)?"Binoculars":"Range Finder",1))return 0;
   if(role==4){
     if(team==TEAM_BLUE){if(!named(c,k,"Utility",rnd(3)?"Small Hammer":"Medium Hammer",1))return 0;}
     else {if(!named(c,k,"Throwable",rnd(2)?"M18 Smoke Grenade: White":"M18 Smoke Grenade: Black",1))return 0;}
   }
   if(rnd(3)!=0){const Item* t=pick(c,"Throwable",0,0,0);if(t&&!add(k,t,1,0))return 0;}
 }
 // None keeps the unlock magazine and stock parts. Mixed retains the
 // existing lightweight behavior. Full fills every enabled compatible slot.
 if(attachments==ATT_MIXED){
  int fitted=optional_part(c,k,w,"Optic",1);
  if(rnd(2)==0){const char *slot=rnd(2)?"Grip":"Muzzle";optional_part(c,k,w,slot,1);}
  else if(!fitted&&rnd(2)==0)optional_part(c,k,w,rnd(2)?"Grip":"Muzzle",1);
  if(side&&rnd(2)==0){if(!optional_part(c,k,side,"Optic",2))optional_part(c,k,side,"Muzzle",2);}
 }else if(attachments==ATT_FULL&&!full_parts(c,k,w,side))return 0;
 const char *missions[TEAM_COUNT][6][3]={
  {{"","",""},
   {"Help contest the Control Zone.","Earn teamplay XP before buying another kit.","Capture a zone alongside your squad."},
   {"Revive 3 teammates in this life.","Heal 5 teammates during this life.","Earn cash from revives before rerolling."},
   {"Earn 3 spotting assists this life.","Spot objectives for your squad.","Earn teamplay cash from spotting."},
   {"Help your squad reach the Control Zone.","Use smoke to help your team advance.","Earn teamplay XP supporting your squad."},
   {"Use only the generated kit until death.","Finish the life with positive in-game cash.","Help contest the Control Zone."}},
  {{"","",""},
   {"Contest the Hot Zone with your squad.","Spend time in the Hot Zone this life.","Earn objective cash before rerolling."},
   {"Revive 3 teammates in this life.","Heal 5 teammates during this life.","Support teammates near the Hot Zone."},
   {"Earn 3 spotting assists this life.","Spot threats for your team near the Hot Zone.","Help your squad contest the Hot Zone."},
   {"Help teammates reach the Hot Zone.","Use smoke to support teammates at the objective.","Earn objective or teamplay XP before rerolling."},
   {"Use only the generated kit until death.","Finish the life with positive in-game cash.","Help your team stay in the Hot Zone."}},
  {{"","",""},
   {"Help defend a friendly position.","Help contest the Control Zone.","Earn teamplay XP before buying another kit."},
   {"Revive 3 teammates in this life.","Heal 5 teammates during this life.","Help keep a friendly position supplied with revives."},
   {"Earn 3 spotting assists this life.","Spot enemies near a friendly FOB.","Earn teamplay cash from spotting."},
   {"Contribute to a friendly buildable.","Help maintain a friendly FOB.","Earn building XP before buying another kit."},
   {"Use only the generated kit until death.","Finish the life with positive in-game cash.","Help defend a friendly position."}}
 };
 cp(k->challenge,missions[team][role][rnd(3)],sizeof k->challenge);
 return check(k);
}
/* A roll must have a matching ammo purchase, and a compatible purchased
 * magazine for every weapon that does not load directly or have an internal
 * magazine. Built-in magazines/cylinders do not add a fake paid item. */
int check(const Kit*k){
 if(k->n<1||k->n>MAX_LINES||k->budget<1||k->budget>MAX_BUDGET||k->attachments<0||k->attachments>=ATT_COUNT)return 0;
 int total=0,primary=0,sidearm=0,backpack=0,heal=0,revive=0,mag[3]={0},ammo[3]={0},part[3]={0},slots[3][3]={{0}};
 const Item*w[3]={0,0,0};
 for(int i=0;i<k->n;i++){
  const Line*l=&k->lines[i];if(!l->item||!l->item->enabled||l->qty<1||l->item->price<0||l->item->price>(MAX_BUDGET-total)/l->qty)return 0;
  total+=l->item->price*l->qty;
  if(eq(l->item->category,"Primary")){if(l->owner!=1||l->qty!=1)return 0;w[1]=l->item;primary++;}
  if(eq(l->item->category,"Sidearm")){if(l->owner!=2||l->qty!=1)return 0;w[2]=l->item;sidearm++;}
  backpack+=eq(l->item->category,"Backpack");heal+=eq(l->item->category,"Healing");revive+=eq(l->item->category,"Revive");
 }
 if(primary!=1||sidearm>1||backpack!=1||heal<1||revive<1||total!=k->total||total>k->budget)return 0;
 for(int i=0;i<k->n;i++){
  const Line*l=&k->lines[i];int o=l->owner;
  if(eq(l->item->category,"Magazine")){
   if(o<1||o>2||!w[o]||internal(w[o])||!fits(l->item,w[o]->name))return 0;
   if(k->attachments==ATT_NONE){const char*base=baseline_magazine(w[o]);if(!base||!eq(base,l->item->name))return 0;}
   mag[o]++;
  }
  if(eq(l->item->category,"Optic")||eq(l->item->category,"Grip")||eq(l->item->category,"Muzzle")){
   int slot=eq(l->item->category,"Optic")?0:eq(l->item->category,"Grip")?1:2;
   if(o<1||o>2||!w[o]||!fits(l->item,w[o]->name)||l->qty!=1||slots[o][slot]++||k->attachments==ATT_NONE)return 0;
   part[o]++;
  }
  if(eq(l->item->category,"Ammo")){
   if(o<1||o>2||!w[o]||!eq(l->item->group,w[o]->fits))return 0;
   ammo[o]++;
  }
 }
 for(int o=1;o<=2;o++)if(w[o]&&(ammo[o]!=1||mag[o]!=(internal(w[o])?0:1)))return 0;
 if(k->attachments==ATT_MIXED&&(part[1]>2||part[2]>1))return 0;
 return 1;
}
typedef struct {const Item*item;int index,owner,delta;} Upgrade;
static void consider(Upgrade*u,const Item*it,int index,int owner,int delta,int room){
 if(delta<=0||delta>room)return;
 if(delta>u->delta||(delta==u->delta&&rnd(2)==0))*u=(Upgrade){it,index,owner,delta};
}
static int light_armor(const Item*i){
 return eq(i->name,"Level 1 Armor")||eq(i->name,"Level 2 Armor")||eq(i->name,"Level 1 Helmet")||eq(i->name,"Level 2 Helmet");
}
static int optional_cat(const Item*i){return eq(i->category,"Optic")||eq(i->category,"Grip")||eq(i->category,"Muzzle");}
/* Improve a randomly generated kit without adding duplicate gear, changing
 * the weapon/ammo package, breaking role equipment, or buying extra supplies
 * solely to burn cash. Prices and filters stay authoritative. */
static void fill_budget(Catalog*c,Kit*k){
 for(int pass=0;pass<8&&k->total<k->budget;pass++){
  int room=k->budget-k->total,armor=0,helmet=0,firstaid=0,parts[3]={0},slots[3][3]={{0}};
  const Item*w[3]={0,0,0};
  for(int j=0;j<k->n;j++){
   const Line*l=&k->lines[j];const Item*i=l->item;int o=l->owner;
   if(is_weapon(i)&&o>=1&&o<=2)w[o]=i;
   if(eq(i->category,"Armor"))armor=1;
   if(eq(i->category,"Helmet"))helmet=1;
   if(eq(i->name,"Individual First Aid Kit"))firstaid=1;
   if(o>=1&&o<=2&&optional_cat(i)){parts[o]++;slots[o][eq(i->category,"Optic")?0:eq(i->category,"Grip")?1:2]=1;}
  }
  Upgrade u={0,-1,0,0};
  for(int j=0;j<c->count;j++){
   const Item*i=&c->items[j];if(!i->enabled)continue;
   const char*category=i->category;
   int part=optional_cat(i),armorcat=eq(category,"Armor"),helmetcat=eq(category,"Helmet"),vest=eq(category,"Vest"),bag=eq(category,"Backpack");
   if(part){
    if(k->attachments==ATT_NONE)continue;
    for(int o=1;o<=2;o++)if(w[o]&&part_fits(c,(int)(w[o]-c->items),j)&&!part_excluded(c,(int)(w[o]-c->items),j)){
     int slot=eq(category,"Optic")?0:eq(category,"Grip")?1:2;
     if(!slots[o][slot]&&parts[o]<(k->attachments==ATT_FULL?3:o==1?2:1))consider(&u,i,-1,o,i->price,room);
     else if(slots[o][slot])for(int q=0;q<k->n;q++){const Line*l=&k->lines[q];if(l->owner==o&&eq(l->item->category,category))consider(&u,i,q,o,(i->price-l->item->price)*l->qty,room);}
    }
   }else if((armorcat||helmetcat)&&light_armor(i)){
    if((armorcat&&!armor)||(helmetcat&&!helmet))consider(&u,i,-1,0,i->price,room);
    else for(int q=0;q<k->n;q++)if(eq(k->lines[q].item->category,category))consider(&u,i,q,0,i->price-k->lines[q].item->price,room);
   }else if(vest||bag){
    for(int q=0;q<k->n;q++)if(eq(k->lines[q].item->category,category))consider(&u,i,q,0,i->price-k->lines[q].item->price,room);
   }else if(!firstaid&&eq(category,"Healing")&&eq(i->name,"Individual First Aid Kit")){
    consider(&u,i,-1,0,i->price,room);
   }
  }
  if(!u.item)break;
  if(u.index>=0){k->lines[u.index].item=u.item;k->total+=u.delta;}
  else{if(!add(k,u.item,1,u.owner==1?"primary":u.owner==2?"sidearm":0))break;k->lines[k->n-1].owner=u.owner;}
 }
}
int roll(Catalog*c,int role,int budget,int sidearms,Kit*out){return roll_for_team(c,role,budget,sidearms,TEAM_GREEN,out);}
int roll_for_team(Catalog*c,int role,int budget,int sidearms,int team,Kit*out){return roll_with_attachments(c,role,budget,sidearms,team,ATT_MIXED,out);}
int roll_with_attachments(Catalog*c,int role,int budget,int sidearms,int team,int attachments,Kit*out){
 if(attachments<0||attachments>=ATT_COUNT||budget<1||budget>MAX_BUDGET||role<0||role>=roleCount||team<0||team>=TEAM_COUNT)return 0;
 /* Stop early at 98% of the cap; otherwise retain the highest valid result
  * from a bounded random search. No hard promise of spending the entire cap.
  * Large budgets can exceed the cost of any allowed lightweight kit. */
 int found=0,valid=0,target=(budget*98+99)/100;
 Kit candidate;
 for(int i=0;i<1500&&valid<48;i++){
  int r=role?role:1+(int)rnd(roleCount-1);
  if(!build(c,&candidate,r,budget,sidearms,team,attachments))continue;
  valid++;
  if(!found||candidate.total>=out->total-3400||valid<=4)fill_budget(c,&candidate);
  if(!check(&candidate))continue;
  if(!found||candidate.total>out->total||(candidate.total==out->total&&rnd(2)==0)){*out=candidate;found=1;}
  if(out->total>=target)return 1;
 }
 if(found)return 1;
 out->n=out->total=0;return 0;
}
/* A display row is never a fake purchase: missing slots have a null line.
 * The same rows drive the app and the copy list. */
static void slot_rows(const Kit*k,KitRow*rows,int*n,const char*cat,int owner,const char*label,const char*name,int exclude_name){
 int found=0;for(int i=0;i<k->n;i++){
  const Line*l=&k->lines[i];
  if(!eq(l->item->category,cat)||l->owner!=owner||(name&&(eq(l->item->name,name)==exclude_name)))continue;
  rows[*n]=(KitRow){label,l,0};(*n)++;found=1;
 }
 if(!found){rows[*n]=(KitRow){label,0,"None"};(*n)++;}
}
static const char *built_in_magazine(const Item*w){
 if(eq(w->name,"Judge"))return "Internal cylinder (included)";
 if(eq(w->name,"M500"))return "Internal tube (included)";
 if(eq(w->name,"MP43"))return "Built-in chambers (included)";
 if(eq(w->name,"Scout Rifle TD"))return "Single chamber (included)";
 return "Internal magazine (included)";
}
static void magazine_rows(const Kit*k,KitRow*rows,int*n,int owner,const char*label){
 int start=*n;
 slot_rows(k,rows,n,"Magazine",owner,label,0,0);
 if(!rows[start].line){
  for(int i=0;i<k->n;i++)if(k->lines[i].owner==owner&&is_weapon(k->lines[i].item)){
   const Item*w=k->lines[i].item;
   rows[start].value=internal(w)?built_in_magazine(w):"Missing required magazine";
   return;
  }
 }
}
int kit_display_rows(const Kit*k,KitRow*rows){
 if(!k||!k->n)return 0;
 int n=0,side=0;
 for(int i=0;i<k->n;i++)if(eq(k->lines[i].item->category,"Sidearm"))side=1;
 slot_rows(k,rows,&n,"Primary",1,"Primary",0,0);
 magazine_rows(k,rows,&n,1,"Magazine");
 slot_rows(k,rows,&n,"Ammo",1,"Ammo",0,0);
 slot_rows(k,rows,&n,"Optic",1,"Sight",0,0);
 slot_rows(k,rows,&n,"Grip",1,"Grip / bipod",0,0);
 slot_rows(k,rows,&n,"Muzzle",1,"Muzzle",0,0);
 slot_rows(k,rows,&n,"Sidearm",2,"Sidearm",0,0);
 if(side){
  magazine_rows(k,rows,&n,2,"Sidearm magazine");
  slot_rows(k,rows,&n,"Ammo",2,"Sidearm ammo",0,0);
  slot_rows(k,rows,&n,"Optic",2,"Sidearm sight",0,0);
  slot_rows(k,rows,&n,"Grip",2,"Sidearm grip",0,0);
  slot_rows(k,rows,&n,"Muzzle",2,"Sidearm muzzle",0,0);
 }
 slot_rows(k,rows,&n,"Armor",0,"Armor",0,0);
 slot_rows(k,rows,&n,"Helmet",0,"Helmet",0,0);
 slot_rows(k,rows,&n,"Vest",0,"Vest",0,0);
 slot_rows(k,rows,&n,"Backpack",0,"Backpack",0,0);
 slot_rows(k,rows,&n,"Healing",0,"Bandages","Bandage",0);
 slot_rows(k,rows,&n,"Healing",0,"First aid","Bandage",1);
 slot_rows(k,rows,&n,"Revive",0,"Revive",0,0);
 slot_rows(k,rows,&n,"Medic",0,"Medical tool","Battery",1);
 slot_rows(k,rows,&n,"Medic",0,"Battery","Battery",0);
 slot_rows(k,rows,&n,"Throwable",0,"Throwable",0,0);
 slot_rows(k,rows,&n,"Utility",0,"Special item",0,0);
 return n;
}
static void money(int v,char*b){if(v>=1000)sprintf(b,"$%d,%03d",v/1000,v%1000);else sprintf(b,"$%d",v);}
void render(const Kit*k,char*out){
 char tmp[380],price[32],cost[32],left[32],cap[32];*out=0;
 money(k->total,cost);money(k->budget-k->total,left);money(k->budget,cap);
 sprintf(out,"WARDOGS / KIT ROULETTE\r\n%s | %s | %s of %s | %s left\r\nAttachments: %s\r\n\r\n",team_names[k->team],k->role,cost,cap,left,attachment_names[k->attachments]);
 KitRow rows[MAX_DISPLAY_ROWS];int n=kit_display_rows(k,rows);
 for(int i=0;i<n;i++){
  const Line*l=rows[i].line;
  if(!l)sprintf(tmp,"  %s: %s\r\n",rows[i].label,rows[i].value?rows[i].value:"None");
  else{money(l->item->price*l->qty,price);sprintf(tmp,"  %s: %dx %s  %s%s%s\r\n",rows[i].label,l->qty,l->item->name,price,l->note[0]?"  | ":"",l->note);}
  strcat(out,tmp);
 }
 strcat(out,"\r\nCHALLENGE\r\n");strcat(out,k->challenge);
 strcat(out,"\r\nUse the generated kit for one in-game life.\r\n");
}
