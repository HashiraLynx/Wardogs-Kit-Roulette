/* Native app state + layout-model test using mock OS calls. An optional path
 * produces SVG previews from the very same draw_scene() geometry. */
#define WD_PREVIEW
#define start native_windows_start
#include "windows.c"
#undef start
#include <stdlib.h>
#include <unistd.h>
#include <assert.h>
typedef struct {char text[12000];int visible,x,y,w,h;} Fake;
static Fake controls[8];static int numControls;
static U chosen;
static H new_fake(void){assert(numControls<8);Fake*f=&controls[numControls++];f->visible=1;return f;}
H GetModuleHandleA(const char*s){(void)s;return 0;}
U GetModuleFileNameA(H h,char*b,U n){(void)h;(void)n;strcpy(b,"./test.exe");return 10;}
U GetTickCount(void){return 10;}
void ExitProcess(U n){exit((int)n);}
int GetSystemMetrics(int n){(void)n;return 1500;}
H CreateWindowExA(U e,const char*c,const char*t,U st,int x,int y,int w,int h,H parent,H id,H instance,void*p){
 (void)e;(void)c;(void)st;(void)parent;(void)id;(void)instance;(void)p;Fake*f=new_fake();strcpy(f->text,t);f->x=x;f->y=y;f->w=w;f->h=h;return f;
}
unsigned short RegisterClassA(const WndClass*c){(void)c;return 1;}
H LoadCursorA(H h,const char*p){(void)h;(void)p;return 0;}
int ShowWindow(H h,int s){if(h)((Fake*)h)->visible=s!=0;return 1;}
int UpdateWindow(H h){(void)h;return 1;}
int GetMessageA(Msg*m,H h,U a,U b){(void)m;(void)h;(void)a;(void)b;return 0;}
int TranslateMessage(const Msg*m){(void)m;return 1;}
LR DispatchMessageA(const Msg*m){(void)m;return 0;}
LR DefWindowProcA(H h,U m,WP w,LP l){(void)h;(void)m;(void)w;(void)l;return 0;}
void PostQuitMessage(int i){(void)i;}
LR SendMessageA(H h,U m,WP w,LP l){(void)h;(void)m;(void)w;(void)l;return 0;}
int SetWindowTextA(H h,const char*t){if(h)strcpy(((Fake*)h)->text,t);return 1;}
int GetWindowTextA(H h,char*t,int n){if(!h){*t=0;return 0;}strncpy(t,((Fake*)h)->text,n-1);t[n-1]=0;return (int)strlen(t);}
H SetFocus(H h){return h;}
int MessageBoxA(H h,const char*s,const char*t,U n){(void)h;(void)s;(void)t;(void)n;return 6;}
int GetClientRect(H h,Rect*r){(void)h;*r=rr(0,0,width,height);return 1;}
int FillRect(H h,const Rect*r,H b){(void)h;(void)r;(void)b;return 1;}
int DrawTextA(H h,const char*t,int n,Rect*r,U u){(void)h;(void)t;(void)n;(void)r;(void)u;return 1;}
int MoveWindow(H h,int x,int y,int w,int he,int paint){(void)paint;if(h){Fake*f=h;f->x=x;f->y=y;f->w=w;f->h=he;}return 1;}
int ScreenToClient(H h,Point*p){(void)h;(void)p;return 1;}
int MoveFileExA(const char*a,const char*b,U flags){(void)flags;return rename(a,b)==0;}
int DeleteFileA(const char*p){return unlink(p)==0;}
int ChooseColorA(ChooseColor*c){c->result=chosen;return 1;}
H CreateSolidBrush(U c){return (H)(WP)(c+1);}
H CreatePen(int a,int b,U c){(void)a;(void)b;return (H)(WP)(c+1);}
U SetTextColor(H h,U c){(void)h;return c;}
U SetBkColor(H h,U c){(void)h;return c;}
int SetBkMode(H h,int n){(void)h;return n;}
H CreateFontA(int a,int b,int c,int d,int e,U f,U g,U h,U i,U j,U k,U l,U m,const char*n){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;(void)j;(void)k;(void)l;(void)m;(void)n;return 0;}
int DeleteObject(H h){(void)h;return 1;}
H SelectObject(H h,H o){(void)h;return o;}
H GetStockObject(int n){(void)n;return 0;}
int InvalidateRect(H h,const void*r,int n){(void)h;(void)r;(void)n;return 1;}
H BeginPaint(H h,Paint*p){(void)h;(void)p;return 0;}
int EndPaint(H h,const Paint*p){(void)h;(void)p;return 1;}
H CreateCompatibleDC(H h){return h;}
H CreateCompatibleBitmap(H h,int w,int y){(void)w;(void)y;return h;}
int DeleteDC(H h){(void)h;return 1;}
int BitBlt(H a,int b,int c,int d,int e,H f,int g,int h,U i){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;(void)h;(void)i;return 1;}
int RoundRect(H a,int b,int c,int d,int e,int f,int g){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;return 1;}
int MoveToEx(H a,int b,int c,Point*d){(void)a;(void)b;(void)c;(void)d;return 1;}
int LineTo(H a,int b,int c){(void)a;(void)b;(void)c;return 1;}
int OpenClipboard(H a){(void)a;return 1;}
int EmptyClipboard(void){return 1;}
H SetClipboardData(U n,H a){(void)n;free(a);return (H)1;}
int CloseClipboard(void){return 1;}
H GlobalAlloc(U n,size_t s){(void)n;return malloc(s);}
H GlobalLock(H a){return a;}
int GlobalUnlock(H a){(void)a;return 1;}
H GlobalFree(H a){free(a);return 0;}
int DwmSetWindowAttribute(H a,U n,const void*b,U s){(void)a;(void)n;(void)b;(void)s;return 0;}

static void snapshot(const char*dir,const char*name){
 if(!dir)return;
 char p[900];sprintf(p,"%s/%s.svg",dir,name);preview=fopen(p,"wb");assert(preview);
 fprintf(preview,"<svg xmlns='http://www.w3.org/2000/svg' width='%d' height='%d' viewBox='0 0 %d %d'>\n",width,height,width,height);
 draw_scene(0);fputs("</svg>\n",preview);fclose(preview);preview=0;
}
static int index_of(const char*name){for(int i=0;i<cat.count;i++)if(eq(cat.items[i].name,name))return i;return -1;}
static void click(int action,int arg){
 draw_scene(0);int i=-1;for(int j=hitCount-1;j>=(modal?modalStart:0);j--)if(hits[j].action==action&&hits[j].arg==arg){i=j;break;}
 assert(i>=0);Rect r=hits[i].r;
 // row body may have checkbox inside; choose center unless the row is narrow
 int x=(r.left+r.right)/2,y=(r.top+r.bottom)/2;
 assert(find_hit(x,y)==i);
 wndproc(window,WM_LBUTTONUP,0,(LP)((y<<16)|x));
}
static void validate_geometry(void){
 draw_scene(0);
 for(int i=0;i<hitCount;i++){Rect r=hits[i].r;assert(r.left>=0&&r.top>=0&&r.right<=width&&r.bottom<=height&&r.right>r.left&&r.bottom>r.top);}
 if(page==PAGE_CATALOG){assert(((Fake*)searchEdit)->visible);assert(((Fake*)searchEdit)->x+((Fake*)searchEdit)->w<width);if(selected>=0)assert(((Fake*)priceEdit)->visible);}
 else assert(!((Fake*)searchEdit)->visible&&!((Fake*)priceEdit)->visible);
 if(page==PAGE_ROLL)assert(453+(kit_rows()/2)*34<=height-80);
 if(page==PAGE_CATALOG){assert(247+list_rows()*50<=height-84);if(section==CAT_WEAPONS)assert(384+part_rows()*36<=height-84);}
}
int main(int argc,char**argv){
 char tmp[]="/tmp/wd-ui3-XXXXXX";assert(mkdtemp(tmp));
 sprintf(catalogPath,"%s/catalog.csv",tmp);sprintf(settingsPath,"%s/settings.ini",tmp);sprintf(rulesPath,"%s/weapon_rules.ini",tmp);
 load_theme();assert(theme==1&&attachmentChoice==ATT_MIXED&&load_catalog());
 // Simulate a prior catalog without newly added attachments or sidearms.
 int oldCount=0;for(int i=0;i<cat.count;i++)if(!eq(cat.items[i].name,"Four Reticle Reflex")&&!eq(cat.items[i].name,"Deagle")&&!eq(cat.items[i].name,"Judge"))cat.items[oldCount++]=cat.items[i];
 cat.count=oldCount;assert(oldCount==195);
 cat.items[0].price=777;cat.items[0].enabled=0;assert(save_catalog());
 int akOld=index_of("AK74"),opticOld=index_of("Compact T-2 Red Dot");
 assert(set_part_excluded(&cat,akOld,opticOld,1)&&save_rules());
 assert(load_catalog()&&cat.count==198);
 assert(cat.items[0].price==777&&!cat.items[0].enabled);
 assert(index_of("Deagle")>=0&&index_of("Judge")>=0&&index_of("Four Reticle Reflex")>=0);
 assert(part_excluded(&cat,index_of("AK74"),index_of("Compact T-2 Red Dot")));
 assert(!merge_catalog_update());
 // Reset for other UI tests.
 unlink(catalogPath);unlink(rulesPath);assert(load_catalog());
 theme_refresh();window=new_fake();create_controls();
 assert(page==PAGE_ROLL&&hasKit&&kit.budget==DEFAULT_BUDGET);snapshot(argc>1?argv[1]:0,"roulette");
 click(A_PAGE,PAGE_CATALOG);assert(page==PAGE_CATALOG&&selected==0);
 int ak=index_of("AK74"),m4=index_of("M4"),optic=index_of("Compact T-2 Red Dot");assert(ak>=0&&m4>=0&&optic>=0);
 click(A_ITEM,ak);assert(selected==ak&&partCount>1);
 snapshot(argc>1?argv[1]:0,"weapons");
 for(int i=0;i<partCount;i++)if(partIds[i]==optic)partScroll=i;
 click(A_RULE,optic);assert(part_excluded(&cat,ak,optic)&&!part_excluded(&cat,m4,optic)&&cat.items[optic].enabled);
 assert(read_file(rulesPath,ruleText,sizeof ruleText)==1);memset(cat.excluded,0,sizeof cat.excluded);assert(parse_rules(&cat,ruleText)&&part_excluded(&cat,ak,optic));
 click(A_TOGGLE,ak);assert(!cat.items[ak].enabled);
 click(A_TOGGLE,ak);assert(cat.items[ak].enabled);
 SetWindowTextA(priceEdit,"7200");click(A_SAVE_PRICE,0);assert(cat.items[ak].price==7200);
 click(A_RESTORE_ITEM,0);assert(cat.items[ak].price==800);
 click(A_SECTION,CAT_PARTS);SetWindowTextA(searchEdit,"Compact T-2");wndproc(window,WM_COMMAND,ID_SEARCH|(0x300u<<16),0);assert(listCount==1&&selected==optic);
 click(A_TOGGLE,optic);assert(!cat.items[optic].enabled);
 click(A_TOGGLE,optic);assert(cat.items[optic].enabled);
 click(A_SECTION,CAT_WEAPONS);SetWindowTextA(searchEdit,"AK74");wndproc(window,WM_COMMAND,ID_SEARCH|(0x300u<<16),0);assert(listCount==1&&selected==ak);click(A_ALLOW_ALL,0);assert(!part_excluded(&cat,ak,optic));
 click(A_PAGE,PAGE_THEME);snapshot(argc>1?argv[1]:0,"appearance");
 click(A_THEME,2);assert(theme==2&&pal.bg==presets[2].bg);chosen=RGB(100,208,190);click(A_COLOR,3);assert(theme==5&&pal.accent==chosen);load_theme();assert(theme==5&&pal.accent==chosen);
 click(A_PAGE,PAGE_ROLL);click(A_TEAM,TEAM_BLUE);assert(kit.team==TEAM_BLUE&&teamChoice==TEAM_BLUE);load_theme();assert(teamChoice==TEAM_BLUE);click(A_TEAM,TEAM_GREEN);assert(kit.team==TEAM_GREEN);click(A_BUDGET_POP,0);click(A_BUDGET,budgetCount-1);assert(kit.budget==MAX_BUDGET&&check(&kit));
 click(A_ATTACHMENTS,ATT_NONE);assert(kit.attachments==ATT_NONE&&attachmentChoice==ATT_NONE&&check(&kit));
 for(int i=0;i<kit.n;i++)assert(!eq(kit.lines[i].item->category,"Optic")&&!eq(kit.lines[i].item->category,"Grip")&&!eq(kit.lines[i].item->category,"Muzzle"));
 load_theme();assert(attachmentChoice==ATT_NONE);
 snapshot(argc>1?argv[1]:0,"attachments_none");
 click(A_ATTACHMENTS,ATT_FULL);assert(kit.attachments==ATT_FULL&&check(&kit));load_theme();assert(attachmentChoice==ATT_FULL);
 click(A_ATTACHMENTS,ATT_MIXED);assert(kit.attachments==ATT_MIXED&&check(&kit));
 // Prior settings have no attachment field; preserve palette/team and default to Mixed.
 assert(write_atomic(settingsPath,"2 0 0 16777215 16777215 2\n"));load_theme();assert(teamChoice==TEAM_BLUE&&attachmentChoice==ATT_MIXED);
 click(A_TEAM,TEAM_GREEN);
 click(A_COPY,0);assert(eq(notice,"Kit copied to clipboard."));assert(strstr(copyText,"Sight: ")&&strstr(copyText,"Special item: ")&&strstr(copyText,"Attachments: Mixed"));
 // Check all pages and touch targets at a compact size and the default size.
 for(int size=0;size<2;size++){width=size?1120:1004;height=size?720:651;for(int p=0;p<3;p++){change_page(p);if(p==PAGE_CATALOG){for(int s=0;s<4;s++){change_section(s);validate_geometry();}}else validate_geometry();}}
 unlink(catalogPath);unlink(settingsPath);unlink(rulesPath);rmdir(tmp);
 puts("Mock app tests passed: checkboxes, independent per-weapon attachment rules, global filters, prices, themes, budget, clipboard and attachment presets, compact/default layout geometry.");
 return 0;
}
