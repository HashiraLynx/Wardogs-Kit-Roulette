/* Wardogs Kit Roulette 3.4 - native, lightweight, custom-drawn Win32 UI. */
#include "engine.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>
typedef void *H;
typedef uint32_t U;
typedef int32_t I;
typedef uintptr_t WP;
typedef intptr_t LP;
typedef intptr_t LR;
typedef struct {I left,top,right,bottom;} Rect;
typedef struct {I x,y;} Point;
typedef struct {U style;LR(*proc)(H,U,WP,LP);I clsExtra,winExtra;H inst,icon,cursor,brush;const char*menu,*name;} WndClass;
typedef struct {H hwnd;U message;WP wParam;LP lParam;U time;I x,y;U priv;} Msg;
typedef struct {H dc;I erase;Rect paint;I restore,inc;unsigned char reserved[32];} Paint;
typedef struct {Point reserved,maxSize,maxPosition,minTrack,maxTrack;} MinMax;
typedef struct {U size;H owner,instance;U result;U*custom;U flags;LP data;H hook;const char*templateName;} ChooseColor;
typedef struct {U bg,panel,fg,accent;} Palette;
typedef struct {Rect r;int action,arg;} Hit;
#define RGB(r,g,b) ((U)(r)|((U)(g)<<8)|((U)(b)<<16))
#define WM_CREATE 1
#define WM_DESTROY 2
#define WM_SIZE 5
#define WM_PAINT 0x0f
#define WM_ERASEBKGND 0x14
#define WM_GETMINMAXINFO 0x24
#define WM_COMMAND 0x111
#define WM_SETFONT 0x30
#define WM_CTLCOLOREDIT 0x133
#define WM_CTLCOLORSTATIC 0x138
#define WM_LBUTTONUP 0x202
#define WM_MOUSEMOVE 0x200
#define WM_MOUSEWHEEL 0x20a
#define WM_KEYDOWN 0x100
#define EM_LIMITTEXT 0xc5
#define WS_CHILD 0x40000000u
#define WS_VISIBLE 0x10000000u
#define WS_TABSTOP 0x00010000u
#define ID_SEARCH 201
#define ID_PRICE 202
enum {PAGE_ROLL,PAGE_CATALOG,PAGE_THEME};
enum {CAT_WEAPONS,CAT_PARTS,CAT_AMMO,CAT_GEAR};
enum {A_PAGE=1,A_ROLE_POP,A_BUDGET_POP,A_ROLE,A_BUDGET,A_SIDE,A_ROLL,A_COPY,A_SECTION,A_ITEM,A_TOGGLE,A_SAVE_PRICE,A_RESTORE_ITEM,A_RULE,A_ALLOW_ALL,A_SCROLL_LEFT,A_SCROLL_RIGHT,A_SCROLL_KIT,A_THEME,A_COLOR,A_RESET,A_SEARCH_FOCUS,A_TEAM,A_ATTACHMENTS};
enum {F_SMALL,F_BODY,F_MED,F_BOLD,F_TITLE,F_NUMBER,F_BRAND,F_COUNT};

extern H GetModuleHandleA(const char*);
extern U GetModuleFileNameA(H,char*,U);
extern U GetTickCount(void);
extern void ExitProcess(U);
extern int GetSystemMetrics(int);
extern H CreateWindowExA(U,const char*,const char*,U,int,int,int,int,H,H,H,void*);
extern unsigned short RegisterClassA(const WndClass*);
extern H LoadCursorA(H,const char*);
extern int ShowWindow(H,int);
extern int UpdateWindow(H);
extern int GetMessageA(Msg*,H,U,U);
extern int TranslateMessage(const Msg*);
extern LR DispatchMessageA(const Msg*);
extern LR DefWindowProcA(H,U,WP,LP);
extern void PostQuitMessage(int);
extern LR SendMessageA(H,U,WP,LP);
extern int SetWindowTextA(H,const char*);
extern int GetWindowTextA(H,char*,int);
extern H SetFocus(H);
extern int MessageBoxA(H,const char*,const char*,U);
extern int GetClientRect(H,Rect*);
extern int FillRect(H,const Rect*,H);
extern int DrawTextA(H,const char*,int,Rect*,U);
extern int MoveWindow(H,int,int,int,int,int);
extern int ScreenToClient(H,Point*);
extern int MoveFileExA(const char*,const char*,U);
extern int DeleteFileA(const char*);
extern int ChooseColorA(ChooseColor*);
extern H CreateSolidBrush(U);
extern H CreatePen(int,int,U);
extern U SetTextColor(H,U);
extern U SetBkColor(H,U);
extern int SetBkMode(H,int);
extern H CreateFontA(int,int,int,int,int,U,U,U,U,U,U,U,U,const char*);
extern int DeleteObject(H);
extern H SelectObject(H,H);
extern H GetStockObject(int);
extern int InvalidateRect(H,const void*,int);
extern H BeginPaint(H,Paint*);
extern int EndPaint(H,const Paint*);
extern H CreateCompatibleDC(H);
extern H CreateCompatibleBitmap(H,int,int);
extern int DeleteDC(H);
extern int BitBlt(H,int,int,int,int,H,int,int,U);
extern int RoundRect(H,int,int,int,int,int,int);
extern int MoveToEx(H,int,int,Point*);
extern int LineTo(H,int,int);
extern int OpenClipboard(H);
extern int EmptyClipboard(void);
extern H SetClipboardData(U,H);
extern int CloseClipboard(void);
extern H GlobalAlloc(U,size_t);
extern H GlobalLock(H);
extern int GlobalUnlock(H);
extern H GlobalFree(H);
extern int DwmSetWindowAttribute(H,U,const void*,U);

static H inst,window,searchEdit,priceEdit,fonts[F_COUNT],inputBrush;
static Catalog cat,defaults;
static Kit kit;
static char catalogText[CATALOG_TEXT_SIZE],ruleText[CATALOG_TEXT_SIZE],catalogPath[1024],settingsPath[1024],rulesPath[1024],err[300],notice[240],query[100],copyText[12000];
static int page=PAGE_ROLL,section=CAT_WEAPONS,selected=-1,theme=1,teamChoice=TEAM_GREEN,attachmentChoice=ATT_MIXED,roleChoice=0,budgetChoice=6,allowSide=0,hasKit=0,rolls=0,kitDirty=0,catalogBlocked=0,rulesBlocked=0;
static int listScroll=0,partScroll=0,kitScroll=0,modal=0,ready=0,syncing=0;
static int listCount,listIds[MAX_ITEMS],partCount,partIds[MAX_ITEMS];
static int width=1120,height=720,mouseX=-1,mouseY=-1,hover=-1,keyboard=-1;
static int hitCount,modalStart;static Hit hits[160];
static Rect leftRegion,rightRegion,kitRegion;
static Palette pal;
static U customColors[16];
static const char*themes[]={"Field light","Night ops","Slate blue","Desert tan","Crimson dark","Custom"};
static const Palette presets[]={
 {RGB(245,246,241),RGB(255,255,255),RGB(30,35,32),RGB(35,111,70)},
 {RGB(17,20,24),RGB(27,32,38),RGB(238,242,245),RGB(150,214,140)},
 {RGB(23,32,44),RGB(34,47,63),RGB(239,244,248),RGB(104,192,225)},
 {RGB(231,219,199),RGB(248,242,228),RGB(61,49,35),RGB(119,71,34)},
 {RGB(34,25,29),RGB(53,36,43),RGB(251,237,237),RGB(255,145,148)}
};
static const char*sectionNames[]={"Weapons","Attachments","Ammo","Gear"};
extern const char builtin_catalog[];
#ifdef WD_PREVIEW
static FILE *preview;
#endif
static int eq(const char*a,const char*b){return strcmp(a,b)==0;}
static int min(int a,int b){return a<b?a:b;}
static int max(int a,int b){return a>b?a:b;}
static int clamp(int v,int a,int b){return min(max(v,a),max(a,b));}
static Rect rr(int x,int y,int w,int h){Rect r={x,y,x+w,y+h};return r;}
static int contains_point(Rect r,int x,int y){return x>=r.left&&x<r.right&&y>=r.top&&y<r.bottom;}
static void msg(const char*s){MessageBoxA(window,s,"Wardogs Kit Roulette",0x30);}
static void set_notice(const char*s){strcpy(notice,s);}
static int decimal(const char*s,int cap,int*out){int n=0;if(!*s)return 0;while(*s){if(*s<'0'||*s>'9'||n>(cap-(*s-'0'))/10)return 0;n=n*10+*s++-'0';}*out=n;return n<=cap;}
static void money(int v,char*b){if(v>=1000000)sprintf(b,"$%d,%03d,%03d",v/1000000,v/1000%1000,v%1000);else if(v>=1000)sprintf(b,"$%d,%03d",v/1000,v%1000);else sprintf(b,"$%d",v);}
static int lower(int c){return c>='A'&&c<='Z'?c+32:c;}
static int contains(const char*s,const char*q){if(!*q)return 1;for(;*s;s++){const char*a=s,*b=q;while(*a&&*b&&lower(*a)==lower(*b)){a++;b++;}if(!*b)return 1;}return 0;}
static U mix(U a,U b,int percent){return RGB(((a&255)*(100-percent)+(b&255)*percent)/100,(((a>>8)&255)*(100-percent)+((b>>8)&255)*percent)/100,(((a>>16)&255)*(100-percent)+((b>>16)&255)*percent)/100);}
static int luma(U c){return (int)((299*(c&255)+587*((c>>8)&255)+114*((c>>16)&255))/1000);}
static int dif(U a,U b){int d=luma(a)-luma(b);return d<0?-d:d;}
static int readable(Palette p){return dif(p.bg,p.fg)>=95&&dif(p.panel,p.fg)>=95;}
static U contrast(U c){return luma(c)>145?RGB(12,18,15):RGB(255,255,255);}
static U muted(void){return mix(pal.bg,pal.fg,64);}
static U border(void){return mix(pal.panel,pal.fg,14);}
static U accent_text(void){return dif(pal.accent,pal.panel)>85?pal.accent:pal.fg;}
static U field(void){return mix(pal.panel,pal.fg,5);}
static void redraw(void){if(window)InvalidateRect(window,0,0);}
static void theme_refresh(void){
 H old=inputBrush;inputBrush=CreateSolidBrush(field());if(old)DeleteObject(old);
 if(window){int dark=luma(pal.bg)<120;DwmSetWindowAttribute(window,20,&dark,sizeof dark);InvalidateRect(searchEdit,0,1);InvalidateRect(priceEdit,0,1);redraw();}
}
static void locate_files(void){
 char base[1024];U n=GetModuleFileNameA(0,base,sizeof base-32);
 if(n==0||n>=sizeof base-32)base[0]=0;else{int i=(int)n-1;while(i>=0&&base[i]!='\\'&&base[i]!='/')i--;base[i+1]=0;}
 strcpy(catalogPath,base);strcat(catalogPath,"catalog.csv");strcpy(settingsPath,base);strcat(settingsPath,"settings.ini");strcpy(rulesPath,base);strcat(rulesPath,"weapon_rules.ini");
}
static int write_atomic(const char*path,const char*data){
 char tmp[1100];sprintf(tmp,"%s.tmp",path);FILE*f=fopen(tmp,"wb");if(!f)return 0;
 size_t n=strlen(data),w=fwrite(data,1,n,f);int c=fclose(f);
 if(w!=n||c!=0||!MoveFileExA(tmp,path,1|8)){DeleteFileA(tmp);return 0;}return 1;
}
static int read_file(const char*path,char*data,int cap){
 FILE*f=fopen(path,"rb");if(!f)return 0;size_t n=fread(data,1,cap-1,f);fclose(f);data[n]=0;return n==(size_t)cap-1?-1:1;
}
/* Merge current built-ins by stable name. Preserve saved prices/checkmarks;
 * refresh attachment compatibility and add missing catalog data. */
static int merge_catalog_update(void){
 int missing=0;
 for(int i=0;i<defaults.count;i++){
  const Item*it=&defaults.items[i];int found=0;
  for(int j=0;j<cat.count;j++)if(eq(cat.items[j].category,it->category)&&eq(cat.items[j].name,it->name)){found=1;break;}
  if(!found)missing++;
 }
 if(cat.count+missing>MAX_ITEMS)return -1;
 for(int i=0;i<defaults.count;i++){
  const Item*it=&defaults.items[i];int found=-1;
  for(int j=0;j<cat.count;j++)if(eq(cat.items[j].category,it->category)&&eq(cat.items[j].name,it->name)){found=j;break;}
  if(found<0)cat.items[cat.count++]=*it;
  else if(is_part(it)){strcpy(cat.items[found].fits,it->fits);cat.items[found].units=it->units;}
 }
 return missing;
}
static int load_catalog(void){
 if(!parse_catalog(&defaults,builtin_catalog,err))return 0;
 catalogBlocked=rulesBlocked=0;cat=defaults;int v=read_file(catalogPath,catalogText,sizeof catalogText);
 if(v<0||(v==1&&!parse_catalog(&cat,catalogText,err))){cat=defaults;catalogBlocked=1;set_notice("Saved catalog is invalid. Restore defaults before editing.");}
 else if(v==1&&merge_catalog_update()<0){set_notice("Catalog at capacity; new entries could not be merged.");}
 v=read_file(rulesPath,ruleText,sizeof ruleText);
 if(v<0||(v==1&&!parse_rules(&cat,ruleText))){rulesBlocked=1;set_notice("Saved weapon filters are invalid. Confirm reset when editing a filter.");}
 return 1;
}
static int save_catalog(void){return format_catalog(&cat,catalogText,sizeof catalogText)&&write_atomic(catalogPath,catalogText);}
static int save_rules(void){return format_rules(&cat,ruleText,sizeof ruleText)&&write_atomic(rulesPath,ruleText);}
static void load_theme(void){
 theme=1;teamChoice=TEAM_GREEN;attachmentChoice=ATT_MIXED;pal=presets[1];char b[160];if(read_file(settingsPath,b,sizeof b)!=1)return;
 int vals[5],i=0;const char*p=b;char f[20];while(i<5){int j=0;while(*p&&*p!=' '&&*p!='\r'&&*p!='\n'&&j<19)f[j++]=*p++;f[j]=0;if(!decimal(f,i==0?5:16777215,&vals[i]))return;i++;while(*p==' ')p++;}
 Palette v={(U)vals[1],(U)vals[2],(U)vals[3],(U)vals[4]};if(!readable(v))return;theme=vals[0];pal=theme<5?presets[theme]:v;
 int t;char teamStr[8]={0};int z=0;while(*p>='0'&&*p<='9'&&z<7)teamStr[z++]=*p++;if(decimal(teamStr,TEAM_COUNT-1,&t))teamChoice=t;
 while(*p==' ')p++;
 char attStr[8]={0};z=0;while(*p>='0'&&*p<='9'&&z<7)attStr[z++]=*p++;if(decimal(attStr,ATT_COUNT-1,&t))attachmentChoice=t;
}
static void save_theme(void){
 char b[120];sprintf(b,"%d %u %u %u %u %d %d\n",theme,pal.bg,pal.panel,pal.fg,pal.accent,teamChoice,attachmentChoice);
 set_notice(write_atomic(settingsPath,b)?"Appearance saved.":"Appearance changed for this session; could not save settings.");
}
static void edit_color(int n){
 U*target=n==0?&pal.bg:n==1?&pal.panel:n==2?&pal.fg:&pal.accent;
 ChooseColor c={0};c.size=sizeof c;c.owner=window;c.custom=customColors;c.flags=1|2|0x100;c.result=*target;
 if(!ChooseColorA(&c))return;
 U before=*target;*target=c.result;
 if(!readable(pal)){*target=before;msg("Choose a higher-contrast color for text and backgrounds.");return;}
 theme=5;theme_refresh();save_theme();
}
static int is_section(const Item*it,int s){if(s==CAT_WEAPONS)return is_weapon(it);if(s==CAT_PARTS)return is_part(it);if(s==CAT_AMMO)return eq(it->category,"Ammo");return !is_weapon(it)&&!is_part(it)&&!eq(it->category,"Ammo");}
static void filter_list(void){
 listCount=0;int found=0;
 for(int i=0;i<cat.count;i++)if(is_section(&cat.items[i],section)&&(contains(cat.items[i].name,query)||contains(cat.items[i].category,query)||contains(cat.items[i].group,query))){listIds[listCount++]=i;if(selected==i)found=1;}
 if(!found){selected=listCount?listIds[0]:-1;partScroll=0;}listScroll=clamp(listScroll,0,max(0,listCount-1));
}
static void build_parts(void){
 partCount=0;
 if(selected<0||section!=CAT_WEAPONS)return;
 for(int i=0;i<cat.count;i++)if(part_fits(&cat,selected,i))partIds[partCount++]=i;
}
static void price_text(void){
 if(!priceEdit)return;
 char b[24]="";
 if(selected>=0)sprintf(b,"%d",cat.items[selected].price);
 syncing=1;SetWindowTextA(priceEdit,b);syncing=0;
}
static void update_positions(void){
 int x=212,w=width-x-26;int px=x+(w*43)/100+16;
 if(page==PAGE_CATALOG){
  MoveWindow(searchEdit,x+548,108,max(70,w-560),25,1);ShowWindow(searchEdit,5);
  if(selected>=0){MoveWindow(priceEdit,px+22,269,114,24,1);ShowWindow(priceEdit,5);}else ShowWindow(priceEdit,0);
 }else{ShowWindow(searchEdit,0);ShowWindow(priceEdit,0);}
}
static void select_item(int i){
 if(i<0||i>=cat.count)return;
 selected=i;partScroll=0;build_parts();price_text();update_positions();
}
static void change_section(int s){
 section=s;selected=-1;listScroll=partScroll=0;query[0]=0;syncing=1;SetWindowTextA(searchEdit,"");syncing=0;filter_list();build_parts();price_text();update_positions();
}
static int can_edit_catalog(void){if(catalogBlocked){msg("The existing catalog is invalid. Use Restore defaults before editing.");return 0;}return 1;}
static void toggle_global(int i){
 if(i<0||i>=cat.count||!can_edit_catalog())return;
 Item*it=&cat.items[i];int old=it->enabled;it->enabled=!old;
 if(!save_catalog()){it->enabled=old;msg("Could not save the catalog. Extract the app to a writable folder.");return;}
 kitDirty=1;set_notice(it->enabled?"Item enabled.":"Item excluded from all rolls.");
}
static int can_edit_rules(void){
 if(!rulesBlocked)return 1;
 if(MessageBoxA(window,"The previous weapon-filter file is invalid. Replace it with new filters?","Reset weapon filters",0x24)!=6)return 0;
 return 1;
}
static void toggle_rule(int i){
 if(!part_fits(&cat,selected,i)||!can_edit_rules())return;
 if(!cat.items[i].enabled){set_notice("This attachment is globally disabled. Enable it in Attachments first.");return;}
 int old=part_excluded(&cat,selected,i);set_part_excluded(&cat,selected,i,!old);
 if(!save_rules()){set_part_excluded(&cat,selected,i,old);msg("Could not save weapon-specific filters.");return;}
 rulesBlocked=0;kitDirty=1;set_notice(old?"Attachment allowed for this weapon.":"Attachment excluded for this weapon only.");
}
static void allow_all(void){
 if(selected<0||!is_weapon(&cat.items[selected])||!can_edit_rules())return;
 unsigned char old[MAX_ITEMS/8];memcpy(old,cat.excluded[selected],sizeof old);memset(cat.excluded[selected],0,sizeof old);
 if(!save_rules()){memcpy(cat.excluded[selected],old,sizeof old);msg("Could not save weapon-specific filters.");return;}
 rulesBlocked=0;kitDirty=1;set_notice("Weapon-specific filters cleared. Global exclusions remain.");
}
static void save_price(int restore){
 if(selected<0||!can_edit_catalog())return;
 int newPrice;Item*it=&cat.items[selected];int old=it->price,oldEnabled=it->enabled;
 if(restore){int found=-1;for(int i=0;i<defaults.count;i++)if(eq(defaults.items[i].name,it->name)&&eq(defaults.items[i].category,it->category)){found=i;break;}
  if(found<0){msg("No built-in default for this item.");return;}newPrice=defaults.items[found].price;it->enabled=defaults.items[found].enabled;
 }else{char b[30];GetWindowTextA(priceEdit,b,sizeof b);if(!decimal(b,1000000,&newPrice)){msg("Enter a whole-dollar price from 0 to 1,000,000.");return;}}
 it->price=newPrice;
 if(!save_catalog()){it->price=old;it->enabled=oldEnabled;msg("Could not save catalog changes.");return;}
 kitDirty=1;price_text();set_notice(restore?"Item restored to built-in price and availability.":"Price saved.");
}
static void restore_catalog(void){
 if(MessageBoxA(window,"Restore all catalog prices and global availability? Weapon-specific attachment filters are kept.","Restore catalog defaults",0x24)!=6)return;
 // Preserve rules by stable names before writing the restored catalog.
 if(!format_rules(&cat,ruleText,sizeof ruleText)){msg("Could not preserve weapon filters.");return;}
 if(!format_catalog(&defaults,catalogText,sizeof catalogText)||!write_atomic(catalogPath,catalogText)){msg("Could not restore catalog.");return;}
 cat=defaults;parse_rules(&cat,ruleText);catalogBlocked=0;kitDirty=1;filter_list();build_parts();price_text();update_positions();set_notice("Catalog defaults restored. Weapon-specific filters kept.");
}
static void generate(void){
 hasKit=roll_with_attachments(&cat,roleChoice,budgets[budgetChoice],allowSide,teamChoice,attachmentChoice,&kit);kitDirty=0;kitScroll=0;
 if(hasKit){rolls++;if(kit.total*100<kit.budget*98)set_notice("Best sampled kit within the cap. Enabled items and lightweight limits may leave cash unspent.");else set_notice("Kit ready. Verify vendor prices and unlocks in-game.");}else set_notice(attachmentChoice==ATT_NONE?"No valid stock kit. Check baseline magazine availability or budget.":attachmentChoice==ATT_FULL?"No full kit within the cap. Increase budget or change the attachment preset.":"No valid kit. Increase the budget or enable compatible items.");
}
static void change_page(int p){
 page=p;modal=0;keyboard=-1;
 if(p==PAGE_ROLL&&kitDirty)generate();
 if(p==PAGE_CATALOG){filter_list();build_parts();price_text();if(catalogBlocked)set_notice("Saved catalog is invalid. Restore defaults before editing.");else if(rulesBlocked)set_notice("Saved weapon filters are invalid. Confirm reset when editing a weapon filter.");}
 update_positions();
}
static void copy_kit(void){
 if(!hasKit)return;
 render(&kit,copyText);size_t n=strlen(copyText)+1;H mem=GlobalAlloc(2,n);if(!mem){set_notice("Clipboard unavailable.");return;}
 char*buf=GlobalLock(mem);if(!buf){GlobalFree(mem);return;}memcpy(buf,copyText,n);GlobalUnlock(mem);
 if(!OpenClipboard(window)){GlobalFree(mem);set_notice("Clipboard unavailable.");return;}
 EmptyClipboard();if(!SetClipboardData(1,mem)){GlobalFree(mem);set_notice("Could not copy kit.");}else set_notice("Kit copied to clipboard.");CloseClipboard();
}
static int list_rows(void){return max(1,(height-333)/50);}
static int part_rows(void){return max(1,(height-470)/36);}
static int kit_rows(void){return 2*max(1,(height-536)/34);}
static int list_max(void){return max(0,listCount-list_rows());}
static int part_max(void){return max(0,partCount-part_rows());}
static int display_count(void){KitRow rows[MAX_DISPLAY_ROWS];return hasKit?kit_display_rows(&kit,rows):0;}
static int kit_max(void){return max(0,display_count()-kit_rows());}
/* Rendering tools. In the optional Linux preview build, the same scene emits
 * SVG primitives instead of Win32 GDI operations, so layout can be inspected. */
#ifdef WD_PREVIEW
static void svg_color(U c,char*b){sprintf(b,"#%02x%02x%02x",c&255,(c>>8)&255,(c>>16)&255);}
static void svg_escape(const char*s){while(*s){if(*s=='&')fputs("&amp;",preview);else if(*s=='<')fputs("&lt;",preview);else if(*s=='>')fputs("&gt;",preview);else fputc(*s,preview);s++;}}
#endif
static void shape(H dc,Rect r,U fill,U edge,int radius){
 if(r.right<=r.left||r.bottom<=r.top)return;
#ifdef WD_PREVIEW
 if(preview){char a[12],b[12];svg_color(fill,a);svg_color(edge,b);fprintf(preview,"<rect x='%d' y='%d' width='%d' height='%d' rx='%d' fill='%s' stroke='%s'/>\n",r.left,r.top,r.right-r.left,r.bottom-r.top,radius/2,a,b);} (void)dc;
#else
 H brush=CreateSolidBrush(fill),pen=CreatePen(0,1,edge),ob=SelectObject(dc,brush),op=SelectObject(dc,pen);
 RoundRect(dc,r.left,r.top,r.right,r.bottom,radius,radius);SelectObject(dc,op);SelectObject(dc,ob);DeleteObject(pen);DeleteObject(brush);
#endif
}
static void solid(H dc,Rect r,U c){shape(dc,r,c,c,1);}
static void stroke(H dc,int x,int y,int a,int b,U c,int thick){
#ifdef WD_PREVIEW
 if(preview){char color[12];svg_color(c,color);fprintf(preview,"<line x1='%d' y1='%d' x2='%d' y2='%d' stroke='%s' stroke-width='%d' stroke-linecap='round'/>\n",x,y,a,b,color,thick);}(void)dc;
#else
 H p=CreatePen(0,thick,c),old=SelectObject(dc,p);MoveToEx(dc,x,y,0);LineTo(dc,a,b);SelectObject(dc,old);DeleteObject(p);
#endif
}
static void txt(H dc,const char*s,Rect r,int font,U color,int align){
#ifdef WD_PREVIEW
 if(preview){const int sizes[]={13,16,18,16,30,32,24};char b[12];svg_color(color,b);int x=align==2?r.right:align==1?(r.left+r.right)/2:r.left;
  int size=sizes[font],avail=r.right-r.left;char shortText[512];int cap=clamp((int)(avail/(size*0.55)),1,500);
  if((int)strlen(s)>cap&&cap>4){memcpy(shortText,s,cap-3);strcpy(shortText+cap-3,"...");s=shortText;}
  fprintf(preview,"<text x='%d' y='%d' fill='%s' font-family='DejaVu Sans' font-size='%d' font-weight='%d' text-anchor='%s' dominant-baseline='middle'>",x,(r.top+r.bottom)/2,b,size,font==F_BOLD||font==F_TITLE||font==F_NUMBER||font==F_BRAND?700:400,align==2?"end":align==1?"middle":"start");svg_escape(s);fputs("</text>\n",preview);
 }(void)dc;
#else
 H old=SelectObject(dc,fonts[font]);SetBkMode(dc,1);SetTextColor(dc,color);DrawTextA(dc,s,-1,&r,0x8000|0x0800|0x20|4|(align==2?2:align==1?1:0));SelectObject(dc,old);
#endif
}
static int hit(Rect r,int action,int arg){if(hitCount>=160)return -1;hits[hitCount]=(Hit){r,action,arg};return hitCount++;}
static int hot(int i){return i>=0&&((i==hover&&contains_point(hits[i].r,mouseX,mouseY))||keyboard==i);}
static void button(H dc,Rect r,const char*s,int action,int arg,int primary){
 int i=hit(r,action,arg);U bg=primary?pal.accent:field();if(hot(i))bg=mix(bg,primary?pal.bg:pal.fg,10);
 shape(dc,r,bg,primary?bg:border(),12);txt(dc,s,r,F_BOLD,primary?contrast(bg):pal.fg,1);
}
static void checkmark(H dc,int x,int y,int checked,int dim){
 U bg=checked?(dim?mix(pal.panel,pal.accent,30):pal.accent):field();shape(dc,rr(x,y,19,19),bg,checked?bg:border(),6);
 if(checked){U c=dim?muted():contrast(bg);stroke(dc,x+4,y+10,x+8,y+14,c,2);stroke(dc,x+8,y+14,x+15,y+5,c,2);}
}
static void chevron(H dc,int x,int y,U c,int down){
 if(down){stroke(dc,x-4,y-2,x,y+2,c,2);stroke(dc,x,y+2,x+4,y-2,c,2);}
 else{stroke(dc,x-2,y-4,x+2,y,c,2);stroke(dc,x+2,y,x-2,y+4,c,2);}
}
static void nav_item(H dc,int y,const char*s,int p){
 Rect r=rr(15,y,158,42);int i=hit(r,A_PAGE,p);int active=page==p;
 U bg=active?mix(pal.panel,pal.accent,14):pal.bg;if(hot(i)&&!active)bg=field();
 shape(dc,r,bg,bg,11);if(active)solid(dc,rr(15,y+9,3,24),pal.accent);
 txt(dc,s,rr(30,y,132,42),F_BOLD,active?accent_text():muted(),0);
}
static void sidebar(H dc){
 solid(dc,rr(0,0,188,height),mix(pal.bg,pal.panel,48));solid(dc,rr(187,0,1,height),border());
 shape(dc,rr(19,24,34,34),pal.accent,pal.accent,9);
 txt(dc,"W",rr(19,24,34,34),F_BRAND,contrast(pal.accent),1);
 txt(dc,"WARDOGS",rr(63,20,112,27),F_BOLD,pal.fg,0);
 txt(dc,"KIT ROULETTE",rr(63,45,114,17),F_SMALL,muted(),0);
 nav_item(dc,99,"Roulette",PAGE_ROLL);
 txt(dc,"OPTIONS",rr(29,170,128,24),F_SMALL,muted(),0);
 nav_item(dc,200,"Catalog",PAGE_CATALOG);nav_item(dc,248,"Appearance",PAGE_THEME);
 solid(dc,rr(22,height-85,145,1),border());
 txt(dc,"Offline",rr(29,height-71,140,23),F_SMALL,muted(),0);
 txt(dc,"Version 3.4",rr(29,height-47,140,23),F_SMALL,muted(),0);
}
static void heading(H dc,const char*a,const char*b){
 txt(dc,a,rr(212,22,width-238,41),F_TITLE,pal.fg,0);txt(dc,b,rr(213,65,width-239,24),F_BODY,muted(),0);
}
static void scroll_footer(H dc,Rect r,int current,int visible,int total,int action){
 char s[80];if(total)sprintf(s,"%d-%d of %d",current+1,min(current+visible,total),total);else strcpy(s,"0 items");
 txt(dc,s,rr(r.left,r.top,r.right-r.left-96,28),F_SMALL,muted(),0);
 if(total>visible){button(dc,rr(r.right-76,r.top+1,32,27),"<",action,-1,0);button(dc,rr(r.right-37,r.top+1,32,27),">",action,1,0);}
}
static void dropdown(H dc,Rect r,const char*label,const char*value,int action){
 txt(dc,label,rr(r.left,r.top-24,r.right-r.left,21),F_SMALL,muted(),0);int i=hit(r,action,0);shape(dc,r,hot(i)?mix(field(),pal.fg,5):field(),border(),12);
 txt(dc,value,rr(r.left+12,r.top,r.right-r.left-32,r.bottom-r.top),F_BODY,pal.fg,0);chevron(dc,r.right-15,(r.top+r.bottom)/2,muted(),1);
}
static void stat(H dc,Rect r,const char*label,const char*value,int accent){
 shape(dc,r,pal.panel,border(),18);
 txt(dc,label,rr(r.left+17,r.top+12,r.right-r.left-34,22),F_SMALL,muted(),0);
 txt(dc,value,rr(r.left+16,r.top+37,r.right-r.left-32,43),F_NUMBER,accent?accent_text():pal.fg,0);
}
static void draw_roll(H dc){
 int x=212,w=width-x-26;
 heading(dc,"Loadout roulette",team_styles[teamChoice]);
 const U teamColors[]={RGB(232,98,98),RGB(124,205,133),RGB(100,174,240)};
 int tx=x+w-300;txt(dc,"TEAM",rr(tx-50,25,45,34),F_SMALL,muted(),0);
 for(int t=0;t<TEAM_COUNT;t++){
  Rect r=rr(tx+t*100,24,96,36);int h=hit(r,A_TEAM,t);
  U bg=teamChoice==t?mix(pal.panel,teamColors[t],17):field();
  if(hot(h))bg=mix(bg,pal.fg,7);
  shape(dc,r,bg,teamChoice==t?teamColors[t]:border(),11);
  shape(dc,rr(r.left+10,r.top+10,16,16),bg,teamColors[t],16);
  if(teamChoice==t)shape(dc,rr(r.left+14,r.top+14,8,8),teamColors[t],teamColors[t],8);
  txt(dc,team_names[t],rr(r.left+33,r.top,60,36),F_BODY,pal.fg,0);
 }
 shape(dc,rr(x,104,w,126),pal.panel,border(),18);
 int bw=150,rw=166;char b[24];money(budgets[budgetChoice],b);
 dropdown(dc,rr(x+17,143,rw,37),"ROLE",roles[roleChoice],A_ROLE_POP);
 dropdown(dc,rr(x+197,143,bw,37),"BUDGET",b,A_BUDGET_POP);
 Rect side=rr(x+361,143,max(130,w-361-155-28),37);int i=hit(side,A_SIDE,0);if(hot(i))shape(dc,side,field(),field(),8);
 checkmark(dc,side.left+7,side.top+9,allowSide,0);txt(dc,"Optional sidearm",rr(side.left+34,side.top,side.right-side.left-34,37),F_BODY,pal.fg,0);
 button(dc,rr(x+w-149,137,132,49),"Roll kit",A_ROLL,0,1);
 solid(dc,rr(x+17,190,w-34,1),border());
 txt(dc,"ATTACHMENTS",rr(x+17,196,126,28),F_SMALL,muted(),0);
 for(int mode=0;mode<ATT_COUNT;mode++){
  Rect r=rr(x+145+mode*101,195,95,28);int h=hit(r,A_ATTACHMENTS,mode);
  int on=attachmentChoice==mode;U bg=on?mix(pal.panel,pal.accent,17):field();if(hot(h))bg=mix(bg,pal.fg,7);
  shape(dc,r,bg,on?pal.accent:border(),10);
  shape(dc,rr(r.left+9,r.top+7,14,14),bg,on?pal.accent:muted(),14);
  if(on)shape(dc,rr(r.left+12,r.top+10,8,8),pal.accent,pal.accent,8);
  txt(dc,attachment_names[mode],rr(r.left+30,r.top,r.right-r.left-33,28),F_BODY,pal.fg,0);
 }
 const char *modeHint=attachmentChoice==ATT_NONE?"Stock magazine / no upgrades":attachmentChoice==ATT_FULL?"Fill all enabled compatible slots":"Randomized light attachments";
 txt(dc,modeHint,rr(x+460,196,w-477,28),F_SMALL,muted(),0);
 int sw=(w-24)/3;
 char total[24]="--",left[24]="--",costLabel[40]="KIT COST";if(hasKit){money(kit.total,total);money(kit.budget-kit.total,left);sprintf(costLabel,"KIT COST / %d%% USED",kit.total*100/kit.budget);}
 stat(dc,rr(x,241,sw,82),costLabel,total,1);stat(dc,rr(x+sw+12,241,sw,82),"REMAINING",left,0);stat(dc,rr(x+2*(sw+12),241,w-2*(sw+12),82),"MAX BUDGET",b,0);
 shape(dc,rr(x,335,w,45),pal.panel,border(),14);
 if(hasKit){txt(dc,"CHALLENGE",rr(x+15,336,110,43),F_SMALL,accent_text(),0);txt(dc,kit.challenge,rr(x+123,336,w-140,43),F_BODY,pal.fg,0);}
 else txt(dc,"No complete kit available. Check your catalog and budget.",rr(x+16,336,w-32,43),F_BODY,muted(),0);
 int top=394,bottom=height-46;
 shape(dc,rr(x,top,w,bottom-top),pal.panel,border(),18);
 char head[90];if(hasKit)sprintf(head,"%s loadout",kit.role);else strcpy(head,"Your kit");
 txt(dc,head,rr(x+16,top+9,w-165,38),F_MED,pal.fg,0);if(hasKit)button(dc,rr(x+w-128,top+12,112,32),"Copy list",A_COPY,0,0);
 solid(dc,rr(x+16,top+53,w-32,1),border());
 int rowY=top+59,rows=kit_rows();kitScroll=clamp(kitScroll,0,kit_max());
 kitRegion=rr(x+9,rowY,w-18,bottom-rowY-34);
 if(!hasKit)txt(dc,"Enable a weapon, matching ammo and required equipment.",rr(x+16,rowY+25,w-32,40),F_BODY,muted(),1);
 else {
  KitRow shown[MAX_DISPLAY_ROWS];int count=kit_display_rows(&kit,shown);
  for(int j=0;j<rows&&j+kitScroll<count;j++){
   KitRow*d=&shown[j+kitScroll];const Line*l=d->line;
   int per=rows/2,cw=(w-36)/2,cx=x+12+(j/per)*(cw+12),y=rowY+(j%per)*34;
   char value[120],price[24];
   if(l){sprintf(value,"%dx %s",l->qty,l->item->name);money(l->qty*l->item->price,price);}else{strcpy(value,d->value?d->value:"None");strcpy(price,"--");}
   if((j%per)%2==0)shape(dc,rr(cx,y,cw,32),field(),field(),7);
   txt(dc,d->label,rr(cx+9,y,cw-94,14),F_SMALL,muted(),0);
   txt(dc,value,rr(cx+9,y+13,cw-94,19),F_BODY,(l||(d->value&&!eq(d->value,"None")))?pal.fg:muted(),0);
   txt(dc,price,rr(cx+cw-79,y,68,32),F_BOLD,l?pal.fg:muted(),2);
  }
 }
 scroll_footer(dc,rr(x+18,bottom-35,w-36,29),kitScroll,rows,display_count(),A_SCROLL_KIT);
}
static void draw_catalog(H dc){
 heading(dc,"Equipment catalog","Choose what can appear in your randomized kits.");
 int x=212,w=width-x-26;int lw=(w*43)/100,px=x+lw+16,rw=w-lw-16;
 int top=174,bottom=height-48;
 for(int s=0;s<4;s++){Rect r=rr(x+s*116,101,110,39);int i=hit(r,A_SECTION,s);U bg=section==s?pal.accent:field();if(hot(i))bg=mix(bg,pal.fg,10);shape(dc,r,bg,section==s?bg:border(),11);txt(dc,sectionNames[s],r,F_BOLD,section==s?contrast(bg):pal.fg,1);}
 shape(dc,rr(x+470,101,w-470,39),field(),border(),11);
 txt(dc,"Search",rr(x+482,101,63,39),F_SMALL,muted(),0);
#ifdef WD_PREVIEW
 if(preview)txt(dc,query,rr(x+548,101,w-560,39),F_BODY,muted(),0);
#endif
 char count[100];int enabled=0;for(int i=0;i<listCount;i++)enabled+=cat.items[listIds[i]].enabled;
 sprintf(count,"%d enabled / %d shown",enabled,listCount);txt(dc,count,rr(x,144,w-180,24),F_SMALL,muted(),0);
 button(dc,rr(x+w-168,144,168,26),"Restore defaults",A_RESET,0,0);
 shape(dc,rr(x,top,lw,bottom-top),pal.panel,border(),18);shape(dc,rr(px,top,rw,bottom-top),pal.panel,border(),18);
 txt(dc,sectionNames[section],rr(x+16,top+9,lw-32,34),F_MED,pal.fg,0);
 txt(dc,"INCLUDE",rr(x+16,top+43,80,20),F_SMALL,muted(),0);txt(dc,"PRICE",rr(x+lw-91,top+43,65,20),F_SMALL,muted(),2);solid(dc,rr(x+15,top+67,lw-30,1),border());
 int rowY=top+73,rows=list_rows();listScroll=clamp(listScroll,0,list_max());
 leftRegion=rr(x+8,rowY,lw-16,bottom-rowY-35);
 for(int j=0;j<rows&&j+listScroll<listCount;j++){
  int n=listIds[j+listScroll];Item*it=&cat.items[n];int y=rowY+50*j;
  Rect row=rr(x+8,y,lw-16,47);int hi=hit(row,A_ITEM,n);
  U bg=n==selected?mix(pal.panel,pal.accent,13):pal.panel;
  if(hot(hi)&&n!=selected)bg=field();
  shape(dc,row,bg,bg,10);if(n==selected)solid(dc,rr(x+8,y+11,3,25),pal.accent);
  Rect cb=rr(x+15,y+4,36,40);hit(cb,A_TOGGLE,n);checkmark(dc,x+23,y+14,it->enabled,0);
  char p[24];money(it->price,p);U fg=it->enabled?pal.fg:muted();
  txt(dc,it->name,rr(x+54,y+1,lw-146,24),F_BOLD,fg,0);
  txt(dc,is_weapon(it)?it->group:it->category,rr(x+54,y+25,lw-146,20),F_SMALL,muted(),0);
  txt(dc,p,rr(x+lw-90,y,64,47),F_BODY,fg,2);chevron(dc,x+lw-16,y+23,muted(),0);
 }
 if(!listCount)txt(dc,"No matching items",rr(x+18,rowY+20,lw-36,36),F_BODY,muted(),1);
 scroll_footer(dc,rr(x+16,bottom-36,lw-32,29),listScroll,rows,listCount,A_SCROLL_LEFT);
 rightRegion=rr(px,top,rw,bottom-top);
 if(selected<0){txt(dc,"Select an item to manage its options.",rr(px+16,top+40,rw-32,30),F_BODY,muted(),1);return;}
 Item*it=&cat.items[selected];
 txt(dc,it->name,rr(px+17,top+7,rw-34,37),F_MED,pal.fg,0);
 char sub[135];if(is_weapon(it))sprintf(sub,"%s  /  %s",it->group,it->enabled?"Enabled":"Excluded");else sprintf(sub,"%s  /  %s",it->category,it->enabled?"Enabled":"Excluded");
 txt(dc,sub,rr(px+17,top+44,rw-34,26),F_SMALL,muted(),0);
 txt(dc,"VENDOR PRICE ($)",rr(px+17,top+68,160,22),F_SMALL,muted(),0);
 shape(dc,rr(px+17,top+88,128,38),field(),border(),10);
#ifdef WD_PREVIEW
 if(preview){char p[24];sprintf(p,"%d",it->price);txt(dc,p,rr(px+22,top+88,114,38),F_BODY,pal.fg,0);}
#endif
 button(dc,rr(px+155,top+88,103,38),"Save price",A_SAVE_PRICE,0,1);
 button(dc,rr(px+268,top+88,max(72,rw-285),38),"Restore item",A_RESTORE_ITEM,0,0);
 solid(dc,rr(px+16,top+137,rw-32,1),border());
 if(section==CAT_WEAPONS){
  txt(dc,"Compatible attachments",rr(px+17,top+148,rw-145,29),F_BOLD,pal.fg,0);button(dc,rr(px+rw-109,top+149,92,28),"Allow all",A_ALLOW_ALL,0,0);
  int avail=0,mag=0,magAllowed=0;
  for(int j=0;j<partCount;j++){int n=partIds[j];int yes=cat.items[n].enabled&&!part_excluded(&cat,selected,n);avail+=yes;if(eq(cat.items[n].category,"Magazine")){mag++;magAllowed+=yes;}}
  char desc[110];if(mag&&!magAllowed)strcpy(desc,"No enabled compatible magazine; weapon cannot roll.");else sprintf(desc,"%d of %d allowed for this weapon",avail,partCount);
  txt(dc,desc,rr(px+17,top+179,rw-34,23),F_SMALL,mag&&!magAllowed?RGB(236,148,120):muted(),0);
  int py=top+210,pr=part_rows();partScroll=clamp(partScroll,0,part_max());rightRegion=rr(px+8,py,rw-16,bottom-py-35);
  for(int j=0;j<pr&&j+partScroll<partCount;j++){
   int n=partIds[j+partScroll];Item*a=&cat.items[n];int y=py+j*36;Rect r=rr(px+9,y,rw-18,34);int h=hit(r,A_RULE,n);
   U bg=hot(h)?mix(field(),pal.fg,5):(j%2==0?field():pal.panel);shape(dc,r,bg,bg,7);
   int allow=a->enabled&&!part_excluded(&cat,selected,n);
   checkmark(dc,px+18,y+8,allow,!a->enabled);
   txt(dc,a->name,rr(px+45,y,rw-158,34),F_SMALL,a->enabled?pal.fg:muted(),0);
   char status[40];if(!a->enabled)strcpy(status,"Globally off");else if(part_excluded(&cat,selected,n))strcpy(status,"Excluded");else strcpy(status,a->category);
   txt(dc,status,rr(px+rw-109,y,90,34),F_SMALL,muted(),2);
  }
  if(!partCount)txt(dc,eq(it->group,"Pistol (internal)")?"Internal cylinder; no detachable magazine needed.":"No listed compatible attachments.",rr(px+17,py+10,rw-34,30),F_BODY,muted(),0);
  scroll_footer(dc,rr(px+17,bottom-36,rw-34,29),partScroll,pr,partCount,A_SCROLL_RIGHT);
 }else{
  txt(dc,"Global availability",rr(px+17,top+154,rw-34,30),F_BOLD,pal.fg,0);
  Rect r=rr(px+17,top+192,rw-34,48);int i=hit(r,A_TOGGLE,selected);shape(dc,r,hot(i)?mix(field(),pal.fg,5):field(),border(),10);checkmark(dc,r.left+15,r.top+14,it->enabled,0);txt(dc,"Include in all random rolls",rr(r.left+45,r.top,r.right-r.left-55,48),F_BODY,pal.fg,0);
  if(section==CAT_PARTS){
   txt(dc,"Fits these weapons",rr(px+17,top+257,rw-34,30),F_BOLD,pal.fg,0);
   int per=max(1,(bottom-(top+295)-42)/22),cols=2,idx=0,total=0;
   for(int n=0;n<cat.count;n++)if(part_fits(&cat,n,selected)){
    if(idx<per*cols){int col=idx/per,yy=top+295+(idx%per)*22;txt(dc,cat.items[n].name,rr(px+22+col*(rw-44)/2,yy,(rw-44)/2-6,22),F_SMALL,muted(),0);idx++;}total++;
   }
   if(!total)txt(dc,"No compatible weapon in the light kit pool.",rr(px+17,top+295,rw-34,28),F_SMALL,muted(),0);
   if(total>idx){char info[50];sprintf(info,"+ %d more compatible weapons",total-idx);txt(dc,info,rr(px+17,bottom-54,rw-34,21),F_SMALL,muted(),0);}
   txt(dc,"Per-weapon filters are managed from Weapons.",rr(px+17,bottom-32,rw-34,24),F_SMALL,muted(),0);
  }else if(section==CAT_AMMO){char d[90];sprintf(d,"%d rounds per vendor lot",it->units);txt(dc,d,rr(px+17,top+265,rw-34,30),F_BODY,muted(),0);}
 }
}
static void draw_theme(H dc){
 heading(dc,"Appearance","Personalize the colors used throughout the app.");
 int x=212,w=width-x-26,cw=(w-24)/3;
 txt(dc,"Theme presets",rr(x,103,w,34),F_MED,pal.fg,0);
 for(int n=0;n<5;n++){
  int xx=x+(n%3)*(cw+12),y=145+(n/3)*143;Rect r=rr(xx,y,cw,128);int i=hit(r,A_THEME,n);
  shape(dc,r,hot(i)?field():pal.panel,theme==n?pal.accent:border(),18);
  Palette p=presets[n];shape(dc,rr(xx+12,y+13,cw-24,72),p.bg,p.bg,10);
  solid(dc,rr(xx+20,y+21,max(32,(cw-40)/5),56),p.panel);
  shape(dc,rr(xx+25+(cw-40)/5,y+24,cw-53-(cw-40)/5,20),p.panel,p.panel,6);
  shape(dc,rr(xx+25+(cw-40)/5,y+50,cw-75-(cw-40)/5,22),p.accent,p.accent,6);
  txt(dc,themes[n],rr(xx+15,y+89,cw-53,29),F_BOLD,pal.fg,0);
  if(theme==n)checkmark(dc,xx+cw-34,y+94,1,0);
 }
 txt(dc,"Custom colors",rr(x,438,w,32),F_MED,pal.fg,0);
 const char*labels[]={"Background","Panels","Text","Accent"};U colors[]={pal.bg,pal.panel,pal.fg,pal.accent};int cww=(w-36)/4;
 for(int j=0;j<4;j++){Rect r=rr(x+j*(cww+12),482,cww,75);int i=hit(r,A_COLOR,j);shape(dc,r,hot(i)?field():pal.panel,border(),15);
  shape(dc,rr(r.left+12,r.top+15,36,36),colors[j],border(),10);
  txt(dc,labels[j],rr(r.left+56,r.top+8,cww-62,27),F_BOLD,pal.fg,0);txt(dc,"Change",rr(r.left+56,r.top+37,cww-62,22),F_SMALL,muted(),0);
 }
 txt(dc,"Colors save automatically. Native Windows dialogs may use system colors.",rr(x,572,w,36),F_BODY,muted(),0);
}
static void draw_popup(H dc){
 if(!modal)return;
 modalStart=hitCount;
 int x=modal==1?229:409,y=181,w=modal==1?166:150,n=modal==1?roleCount:budgetCount;
 shape(dc,rr(x,y,w,12+n*28),pal.panel,border(),12);
 for(int i=0;i<n;i++){Rect r=rr(x+5,y+6+i*28,w-10,27);int id=hit(r,modal==1?A_ROLE:A_BUDGET,i);int on=i==(modal==1?roleChoice:budgetChoice);U bg=on?mix(pal.panel,pal.accent,20):(hot(id)?field():pal.panel);shape(dc,r,bg,bg,7);
  char b[24];if(modal==2)money(budgets[i],b);txt(dc,modal==1?roles[i]:b,rr(r.left+8,r.top,r.right-r.left-16,27),F_BODY,pal.fg,0);
 }
}
static void draw_scene(H dc){
 hitCount=0;modalStart=0;solid(dc,rr(0,0,width,height),pal.bg);sidebar(dc);
 if(page==PAGE_ROLL)draw_roll(dc);else if(page==PAGE_CATALOG)draw_catalog(dc);else draw_theme(dc);
 txt(dc,notice,rr(212,height-38,width-238,30),F_SMALL,muted(),0);
 draw_popup(dc);
}
static int find_hit(int x,int y){int begin=modal?modalStart:0;for(int i=hitCount-1;i>=begin;i--)if(contains_point(hits[i].r,x,y))return i;return -1;}
static void act(int action,int arg){
 switch(action){
 case A_PAGE:change_page(arg);break;
 case A_ROLE_POP:modal=modal==1?0:1;break;
 case A_BUDGET_POP:modal=modal==2?0:2;break;
 case A_ROLE:roleChoice=arg;modal=0;generate();break;
 case A_BUDGET:budgetChoice=arg;modal=0;generate();break;
 case A_SIDE:allowSide=!allowSide;generate();break;
 case A_TEAM:teamChoice=arg;save_theme();generate();break;
 case A_ATTACHMENTS:attachmentChoice=arg;save_theme();generate();break;
 case A_ROLL:generate();break;
 case A_COPY:copy_kit();break;
 case A_SECTION:change_section(arg);break;
 case A_ITEM:select_item(arg);break;
 case A_TOGGLE:if(section==CAT_WEAPONS)select_item(arg);toggle_global(arg);break;
 case A_SAVE_PRICE:save_price(0);break;
 case A_RESTORE_ITEM:save_price(1);break;
 case A_RULE:toggle_rule(arg);break;
 case A_ALLOW_ALL:allow_all();break;
 case A_SCROLL_LEFT:listScroll=clamp(listScroll+arg*list_rows(),0,list_max());break;
 case A_SCROLL_RIGHT:partScroll=clamp(partScroll+arg*part_rows(),0,part_max());break;
 case A_SCROLL_KIT:kitScroll=clamp(kitScroll+arg*kit_rows(),0,kit_max());break;
 case A_THEME:theme=arg;pal=presets[arg];theme_refresh();save_theme();break;
 case A_COLOR:edit_color(arg);break;
 case A_RESET:restore_catalog();break;
 case A_SEARCH_FOCUS:SetFocus(searchEdit);break;
 }
 redraw();
}
static void scroll_at(int x,int y,int steps){
 if(page==PAGE_CATALOG){
  if(contains_point(leftRegion,x,y))listScroll=clamp(listScroll+steps*3,0,list_max());
  else if(contains_point(rightRegion,x,y)&&section==CAT_WEAPONS)partScroll=clamp(partScroll+steps*3,0,part_max());
 }else if(page==PAGE_ROLL&&contains_point(kitRegion,x,y))kitScroll=clamp(kitScroll+steps*3,0,kit_max());
 redraw();
}
static void create_controls(void){
 searchEdit=CreateWindowExA(0,"EDIT","",WS_CHILD|WS_TABSTOP|0x80,0,0,100,25,window,(H)(WP)ID_SEARCH,inst,0);
 priceEdit=CreateWindowExA(0,"EDIT","",WS_CHILD|WS_TABSTOP|0x80|0x2000,0,0,100,24,window,(H)(WP)ID_PRICE,inst,0);
 SendMessageA(searchEdit,WM_SETFONT,(WP)fonts[F_BODY],1);SendMessageA(priceEdit,WM_SETFONT,(WP)fonts[F_BODY],1);
 SendMessageA(searchEdit,EM_LIMITTEXT,90,0);SendMessageA(priceEdit,EM_LIMITTEXT,7,0);
 ready=1;filter_list();build_parts();price_text();generate();update_positions();
}
static LR wndproc(H h,U m,WP w,LP l){
 switch(m){
 case WM_CREATE:window=h;create_controls();return 0;
 case WM_GETMINMAXINFO:{MinMax*p=(MinMax*)l;p->minTrack.x=1020;p->minTrack.y=690;return 0;}
 case WM_SIZE:width=(int)((U)l&0xffff);height=(int)(((U)l>>16)&0xffff);if(ready&&width>0&&height>0){update_positions();redraw();}return 0;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{Paint ps;H dc=BeginPaint(h,&ps);if(width>0&&height>0){H back=CreateCompatibleDC(dc),bm=CreateCompatibleBitmap(dc,width,height);if(back&&bm){H old=SelectObject(back,bm);draw_scene(back);BitBlt(dc,0,0,width,height,back,0,0,0x00cc0020);SelectObject(back,old);}else draw_scene(dc);if(bm)DeleteObject(bm);if(back)DeleteDC(back);}EndPaint(h,&ps);return 0;}
 case WM_MOUSEMOVE:{mouseX=(int)(short)(l&0xffff);mouseY=(int)(short)((l>>16)&0xffff);int i=find_hit(mouseX,mouseY);if(i!=hover){hover=i;redraw();}return 0;}
 case WM_LBUTTONUP:{int x=(int)(short)(l&0xffff),y=(int)(short)((l>>16)&0xffff),i=find_hit(x,y);keyboard=-1;SetFocus(window);
  if(i>=0){Hit a=hits[i];act(a.action,a.arg);}else if(modal){modal=0;redraw();}return 0;}
 case WM_MOUSEWHEEL:{Point p={(int)(short)(l&0xffff),(int)(short)((l>>16)&0xffff)};ScreenToClient(window,&p);int d=(int)(short)((w>>16)&0xffff);scroll_at(p.x,p.y,d>0?-1:1);return 0;}
 case WM_KEYDOWN:{
  if(w==27){modal=0;keyboard=-1;redraw();return 0;}
  if(w==9&&hitCount){keyboard=(keyboard+1)%hitCount;redraw();return 0;}
  if((w==13||w==32)&&keyboard>=0&&keyboard<hitCount){Hit a=hits[keyboard];act(a.action,a.arg);return 0;}
  if(w==13&&page==PAGE_ROLL){generate();redraw();return 0;}
  if((w==38||w==40)&&page==PAGE_CATALOG){listScroll=clamp(listScroll+(w==38?-1:1),0,list_max());redraw();return 0;}break;
 }
 case WM_COMMAND:{int id=(int)(w&0xffff),code=(int)((w>>16)&0xffff);
  if(ready&&!syncing&&id==ID_SEARCH&&code==0x300){GetWindowTextA(searchEdit,query,sizeof query);listScroll=0;filter_list();build_parts();price_text();update_positions();redraw();return 0;}break;}
 case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC:{SetTextColor((H)w,pal.fg);SetBkColor((H)w,field());SetBkMode((H)w,2);return (LR)inputBrush;}
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcA(h,m,w,l);
}
void start(void){
 inst=GetModuleHandleA(0);rng=GetTickCount()^0x927bc3e1u;if(!rng)rng=1;
 locate_files();load_theme();if(!load_catalog()){msg("Built-in catalog could not load.");ExitProcess(1);}theme_refresh();
 int sizes[]={13,16,18,16,30,32,24};int weights[]={400,400,600,600,700,650,700};
 for(int i=0;i<F_COUNT;i++)fonts[i]=CreateFontA(-sizes[i],0,0,0,weights[i],0,0,0,1,0,0,5,0,"Segoe UI");
 WndClass cls={0};cls.proc=wndproc;cls.inst=inst;cls.cursor=LoadCursorA(0,(const char*)32512);cls.name="WardogsRouletteModernV3";
 if(!RegisterClassA(&cls)){msg("Could not register app window.");ExitProcess(1);}
 int sw=GetSystemMetrics(0),sh=GetSystemMetrics(1),ww=min(1160,sw-40),hh=min(880,sh-65);if(ww<1020)ww=1020;if(hh<690)hh=690;
 window=CreateWindowExA(0,cls.name,"Wardogs Kit Roulette 3.4",0x00cf0000u|0x02000000u,(sw-ww)/2,(sh-hh)/2,ww,hh,0,0,inst,0);
 if(!window){msg("Could not create app window.");ExitProcess(2);}
 int dark=luma(pal.bg)<120;DwmSetWindowAttribute(window,20,&dark,sizeof dark);
 ShowWindow(window,1);UpdateWindow(window);
 Msg m;int result;while((result=GetMessageA(&m,0,0,0))>0){TranslateMessage(&m);DispatchMessageA(&m);}
 for(int i=0;i<F_COUNT;i++)DeleteObject(fonts[i]);
 DeleteObject(inputBrush);ExitProcess(result<0?3:0);
}
