#include "engine.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
static Catalog c,reloaded;
static Kit k;
static char data[CATALOG_TEXT_SIZE],err[200];
static int compare(const Catalog *a,const Catalog*b){
 if(a->count!=b->count)return 0;
 for(int i=0;i<a->count;i++){
  const Item*x=&a->items[i],*y=&b->items[i];
  if(strcmp(x->name,y->name)||strcmp(x->category,y->category)||strcmp(x->fits,y->fits)||strcmp(x->group,y->group)||x->price!=y->price||x->units!=y->units||x->enabled!=y->enabled)return 0;
 }
 return 1;
}
int main(void){
 FILE*f=fopen("catalog.csv","rb");if(!f)return 1;int n=fread(data,1,sizeof(data)-1,f);data[n]=0;fclose(f);
 if(!parse_catalog(&c,data,err)){puts(err);return 2;}
 int attachments=0;for(int i=0;i<c.count;i++)attachments+=is_part(&c.items[i]);
 if(attachments!=138||c.count!=198)return 40;
 int tests=0,min=MAX_BUDGET,max=0;long long sums=0;int weaponSeen[MAX_ITEMS]={0},sideSeen[MAX_ITEMS]={0};
 for(int r=0;r<roleCount;r++)for(int b=0;b<budgetCount;b++)for(int s=0;s<=1;s++)for(int i=0;i<40;i++){
   if(!roll_for_team(&c,r,budgets[b],s,i%TEAM_COUNT,&k)){printf("No kit: role %d budget %d\n",r,budgets[b]);return 3;}
   if(!check(&k)||k.total>budgets[b]||k.team!=i%TEAM_COUNT)return 4;
   if(k.team!=TEAM_BLUE&&(strstr(k.challenge,"FOB")||strstr(k.challenge,"build")))return 36;
   if(k.team==TEAM_BLUE&&!strcmp(k.role,"Support")&&!strstr(k.challenge,"FOB")&&!strstr(k.challenge,"build"))return 37;
   const Item *primary=NULL,*sidearm=NULL;int parts=0,sideparts=0,optic=0;
   for(int j=0;j<k.n;j++){
     if(!strcmp(k.lines[j].item->category,"Primary"))primary=k.lines[j].item;
     if(!strcmp(k.lines[j].item->category,"Sidearm"))sidearm=k.lines[j].item;
   }
   if(!primary)return 8;
   if(sidearm){
    sideSeen[sidearm-c.items]=1;
    if(!strcmp(sidearm->name,"Deagle")){
     int magazine=0,ammo=0;
     for(int j=0;j<k.n;j++){
      const Line*l=&k.lines[j];
      if(!strcmp(l->item->name,"Deagle 7 RND Magazine")&&l->qty==2)magazine=1;
      if(!strcmp(l->item->group,"50 AE")&&l->qty==3)ammo=1;
     }
     if(!magazine||!ammo)return 32;
    }
    if(!strcmp(sidearm->name,"Judge")){
     int ammo=0;for(int j=0;j<k.n;j++){
      const Line*l=&k.lines[j];if(!strcmp(l->item->group,"45 Colt")&&l->qty==2)ammo=1;
      if(!strcmp(l->item->category,"Magazine")&&part_fits(&c,(int)(sidearm-c.items),(int)(l->item-c.items)))return 33;
     }
     if(!ammo)return 34;
    }
   }
   for(int j=0;j<k.n;j++){
      const Line*l=&k.lines[j];
      if(!strcmp(l->item->category,"Primary"))weaponSeen[l->item-c.items]=1;
      if(!strcmp(l->item->category,"Sidearm")&&!s)return 5;
      if(!strcmp(l->item->category,"Optic")||!strcmp(l->item->category,"Grip")||!strcmp(l->item->category,"Muzzle")){
        const Item*w=l->owner==1?primary:sidearm;
        if(!w||!part_fits(&c,(int)(w-c.items),(int)(l->item-c.items)))return 9;
        if(l->owner==1){parts++;if(!strcmp(l->item->category,"Optic"))optic=1;}else sideparts++;
      }
      if(!strcmp(l->item->category,"Magazine")&&!strstr(l->item->fits,primary->name)&&!(sidearm&&strstr(l->item->fits,sidearm->name)))return 10;
      if(!strcmp(l->item->category,"Ammo")&&strcmp(l->item->group,primary->fits)&&!(sidearm&&!strcmp(l->item->group,sidearm->fits)))return 11;
      if(!strcmp(l->item->category,"Armor")&&strstr(l->item->name,"Level 3"))return 12;
   }
   if(parts>2||sideparts>1)return 13;
   if(!optic){for(int p=0;p<c.count;p++)if(c.items[p].enabled&&!strcmp(c.items[p].category,"Optic")&&part_fits(&c,(int)(primary-c.items),p)&&c.items[p].price<=k.budget-k.total)return 38;}
   KitRow display[MAX_DISPLAY_ROWS];int nrows=kit_display_rows(&k,display),actual=0,none=0,seenSight=0,seenSpecial=0;
   for(int j=0;j<nrows;j++){
    actual+=display[j].line!=0;none+=display[j].line==0;seenSight|=!strcmp(display[j].label,"Sight");seenSpecial|=!strcmp(display[j].label,"Special item");
    if((!strcmp(display[j].label,"Magazine")||!strcmp(display[j].label,"Sidearm magazine"))&&!display[j].line&&(!display[j].value||!strstr(display[j].value,"included")))return 43;
   }
   if(nrows>=MAX_DISPLAY_ROWS||actual!=k.n||!seenSight||!seenSpecial||!none)return 39;
   if(k.total<min)min=k.total;
   if(k.total>max)max=k.total;
   sums+=k.total;tests++;
 }
 int count=0;for(int i=0;i<c.count;i++)count+=weaponSeen[i];
 int sides=0;for(int i=0;i<c.count;i++)sides+=sideSeen[i];
 if(sides!=5)return 35;
 printf("%d valid kits across all three teams | %d unique primaries | %d unique sidearms | min %d max %d avg %lld\n",tests,count,sides,min,max,sums/tests);
 if(roll(&c,1,MAX_BUDGET+1,0,&k))return 6;
 // Verify weapon-specific and global filters in generated kits, not just UI state.
 int ak=-1,m4=-1,optic=-1,mag=-1;
 for(int i=0;i<c.count;i++){
   if(!strcmp(c.items[i].name,"AK74"))ak=i;
   if(!strcmp(c.items[i].name,"M4"))m4=i;
   if(!strcmp(c.items[i].name,"Compact T-2 Red Dot"))optic=i;
   if(!strcmp(c.items[i].name,"AK74 30 RND Magazine"))mag=i;
 }
 if(ak<0||m4<0||optic<0||mag<0)return 21;
 if(!set_part_excluded(&c,ak,optic,1)||part_excluded(&c,m4,optic)||set_part_excluded(&c,m4,mag,1))return 22;
 if(!format_rules(&c,data,sizeof data)||format_rules(&c,data+1000,4))return 23;
 reloaded=c;memset(reloaded.excluded,0,sizeof reloaded.excluded);
 if(!parse_rules(&reloaded,data)||!part_excluded(&reloaded,ak,optic)||part_excluded(&reloaded,m4,optic))return 24;
 if(parse_rules(&reloaded,"WD_WEAPON_RULES_1\nwrong")||!part_excluded(&reloaded,ak,optic))return 25;
 int opticSeen=0;
 // Force each weapon so the spend-maximizer cannot starve low-price weapons.
 for(int i=0;i<reloaded.count;i++)if(!strcmp(reloaded.items[i].category,"Primary"))reloaded.items[i].enabled=(i==ak);
 for(int i=0;i<100;i++){
   if(!roll(&reloaded,5,10000,0,&k)||!check(&k))return 26;
   int hasAk=0,hasOptic=0;
   for(int j=0;j<k.n;j++){hasAk|=k.lines[j].item==&reloaded.items[ak];hasOptic|=k.lines[j].item==&reloaded.items[optic];}
   if(!hasAk||hasOptic)return 27;
 }
 for(int i=0;i<reloaded.count;i++)if(!strcmp(reloaded.items[i].category,"Primary"))reloaded.items[i].enabled=(i==m4);
 for(int i=0;i<reloaded.count;i++)if(!strcmp(reloaded.items[i].category,"Optic"))reloaded.items[i].enabled=(i==optic);
 for(int i=0;i<20;i++){
   if(!roll(&reloaded,5,MAX_BUDGET,0,&k)||!check(&k))return 26;
   for(int j=0;j<k.n;j++)opticSeen|=k.lines[j].item==&reloaded.items[optic];
 }
 if(!opticSeen)return 28;
 for(int i=0;i<reloaded.count;i++)if(!strcmp(reloaded.items[i].category,"Magazine")&&part_fits(&reloaded,ak,i))
   if(!set_part_excluded(&reloaded,ak,i,1))return 29;
 for(int i=0;i<reloaded.count;i++)if(!strcmp(reloaded.items[i].category,"Primary"))reloaded.items[i].enabled=(i==ak);
 if(roll(&reloaded,5,MAX_BUDGET,0,&k))return 30;
 for(int i=0;i<reloaded.count;i++)if(!strcmp(reloaded.items[i].category,"Primary"))reloaded.items[i].enabled=1;
 reloaded.items[optic].enabled=0;
 for(int i=0;i<100;i++){
   if(!roll(&reloaded,0,MAX_BUDGET,1,&k)||!check(&k))return 30;
   for(int j=0;j<k.n;j++)if(k.lines[j].item==&reloaded.items[ak]||k.lines[j].item==&reloaded.items[optic])return 31;
 }
 set_part_excluded(&c,ak,optic,0);
 // All optics disabled: valid kits still roll, and display/copy explicitly say None.
 reloaded=c;for(int i=0;i<reloaded.count;i++)if(!strcmp(reloaded.items[i].category,"Optic"))reloaded.items[i].enabled=0;
 if(!roll_for_team(&reloaded,1,10000,0,TEAM_GREEN,&k))return 41;
 char rendered[12000];render(&k,rendered);
 if(!strstr(rendered,"Sight: None")||!strstr(rendered,"Sidearm: None")||!strstr(rendered,"Special item: None"))return 42;
 puts("Additional forced-weapon and random rolls passed: independent weapon filters, required magazine exclusion, global exclusion and rule persistence.");
 // Every primary must roll alone and advertise a real or included magazine.
 for(int p=0;p<c.count;p++)if(!strcmp(c.items[p].category,"Primary")){
   reloaded=c;
   for(int j=0;j<reloaded.count;j++)if(!strcmp(reloaded.items[j].category,"Primary"))reloaded.items[j].enabled=(p==j);
   if(!roll(&reloaded,5,50000,0,&k)||!check(&k))return 44;
   KitRow display[MAX_DISPLAY_ROWS];int nr=kit_display_rows(&k,display),found=0;
   for(int j=0;j<nr;j++)if(!strcmp(display[j].label,"Magazine"))found=display[j].line!=0||(display[j].value&&strstr(display[j].value,"included"));
   if(!found){printf("Missing magazine: %s\n",c.items[p].name);return 45;}
 }
 // The user's typical $10k cap, across all roles and teams.
 int near=0,tmin=10000,tmax=0,ntests=0;long long ttotal=0;
 for(int r=0;r<roleCount;r++)for(int side=0;side<=1;side++)for(int i=0;i<100;i++){
   if(!roll_for_team(&c,r,10000,side,i%TEAM_COUNT,&k)||!check(&k))return 46;
   near+=(k.total>=9800);if(k.total<tmin)tmin=k.total;if(k.total>tmax)tmax=k.total;ttotal+=k.total;ntests++;
 }
 printf("$10k: %d rolls, %d reached $9,800+, min %d, max %d, average %lld\n",ntests,near,tmin,tmax,ttotal/ntests);
 if(ttotal/ntests<9500)return 47;
 int idx=-1;
 for(int i=0;i<c.count;i++)if(!strcmp(c.items[i].category,"Primary")){idx=i;break;}
 if(idx<0)return 14;
 c.items[idx].price=42345;c.items[idx].enabled=0;
 if(!format_catalog(&c,data,sizeof(data))||!parse_catalog(&reloaded,data,err)||!compare(&c,&reloaded))return 15;
 if(format_catalog(&c,data,12))return 16;
 for(int i=0;i<100;i++){
   if(!roll(&reloaded,0,MAX_BUDGET,1,&k))return 17;
   for(int j=0;j<k.n;j++)if(k.lines[j].item==&reloaded.items[idx])return 18;
 }
 // Price edit on a required item makes $10k impossible but $50k feasible.
 for(int i=0;i<reloaded.count;i++)if(!strcmp(reloaded.items[i].category,"Vest"))reloaded.items[i].price=30000;
 if(roll(&reloaded,1,DEFAULT_BUDGET,0,&k))return 19;
 if(!roll(&reloaded,1,MAX_BUDGET,0,&k)||k.total<30000||k.total>MAX_BUDGET)return 20;
 for(int i=0;i<reloaded.count;i++)if(!strcmp(reloaded.items[i].category,"Primary"))reloaded.items[i].enabled=0;
 if(roll(&reloaded,0,MAX_BUDGET,0,&k))return 7;
 puts("Catalog round-trip, price edit, exclusion, and $50,000 cap tests passed.");
 return 0;
}
