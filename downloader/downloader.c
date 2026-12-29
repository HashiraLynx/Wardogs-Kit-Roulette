/* Dedicated Wardogs Kit Downloader for Windows x64. Only downloads the
 * configured repository's explicitly versioned app asset after a user click.
 * TLS certificate validation is left to Windows and no downloaded app is run.
 * Existing settings are never modified. */
#include "release.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stddef.h>
typedef void* H;
typedef unsigned long long U64;
typedef uint32_t U; typedef int32_t I; typedef uintptr_t WP; typedef intptr_t LP,LR;
typedef unsigned short W;
typedef struct {I left,top,right,bottom;} Rect;
typedef struct {I x,y;} Point;
typedef struct {U style;LR(*proc)(H,U,WP,LP);I clsExtra,winExtra;H inst,icon,cursor,brush;const char*menu,*name;} WndClass;
typedef struct {H hwnd;U message;WP wParam;LP lParam;U time;I x,y;U priv;} Msg;
typedef struct {H dc;I erase;Rect paint;I restore,inc;unsigned char reserved[32];} Paint;
typedef struct {U size;H owner,instance;const char*filter;char*customFilter;U maxCustomFilter,filterIndex;char*file;U maxFile;char*fileTitle;U maxFileTitle;const char*initialDir,*title;U flags;unsigned short fileOffset,fileExtension;const char*defExt;LP data;H hook;const char*templateName;H reserved;U reserved2,flagsEx;} OpenName;
typedef struct {U size,usage,pid;WP heap;U module,threads,parent;I priority;U flags;char exe[260];} ProcessEntry;
#define RGB(r,g,b) ((U)(r)|((U)(g)<<8)|((U)(b)<<16))
#define WM_CREATE 1
#define WM_PAINT 15
#define WM_DESTROY 2
#define WM_CLOSE 16
#define WM_COMMAND 0x111
#define WM_SETFONT 0x30
#define WM_CTLCOLORSTATIC 0x138
#define WM_APP 0x8000
#define WM_PROGRESS (WM_APP+1)
#define WM_DONE (WM_APP+2)
#define WS_CHILD 0x40000000u
#define WS_VISIBLE 0x10000000u
#define WS_TABSTOP 0x00010000u
#define WS_BORDER 0x00800000u
#define INVALID_HANDLE ((H)(intptr_t)-1)
#define PATHCAP 260
#define ID_PATH 100
#define ID_BROWSE 101
#define ID_CHECK 102
#define ID_INSTALL 103
#define ID_RELEASES 104
extern H GetModuleHandleA(const char*);
extern U GetEnvironmentVariableA(const char*,char*,U),GetFullPathNameA(const char*,U,char*,char**),GetFileAttributesA(const char*),GetLastError(void),GetTempFileNameA(const char*,const char*,U,char*);
extern int CreateDirectoryA(const char*,void*),MoveFileExA(const char*,const char*,U),DeleteFileA(const char*),CloseHandle(H);
extern H CreateFileA(const char*,U,U,void*,U,U,H);
extern int WriteFile(H,const void*,U,U*,void*),FlushFileBuffers(H);
extern H CreateThread(void*,size_t,U(*)(void*),void*,U,U*);
extern H CreateToolhelp32Snapshot(U,U);
extern int Process32First(H,ProcessEntry*),Process32Next(H,ProcessEntry*);
extern void ExitProcess(U);
extern int GetSystemMetrics(int);
extern H CreateWindowExA(U,const char*,const char*,U,int,int,int,int,H,H,H,void*);
extern unsigned short RegisterClassA(const WndClass*);
extern H LoadCursorA(H,const char*);
extern int ShowWindow(H,int),UpdateWindow(H),GetMessageA(Msg*,H,U,U),TranslateMessage(const Msg*),IsDialogMessageA(H,Msg*);
extern LR DispatchMessageA(const Msg*),DefWindowProcA(H,U,WP,LP),SendMessageA(H,U,WP,LP);
extern void PostQuitMessage(int);
extern int PostMessageA(H,U,WP,LP),EnableWindow(H,int),SetWindowTextA(H,const char*),GetWindowTextA(H,char*,int),MessageBoxA(H,const char*,const char*,U),InvalidateRect(H,const void*,int),FillRect(H,const Rect*,H),DrawTextA(H,const char*,int,Rect*,U),GetOpenFileNameA(OpenName*);
extern H BeginPaint(H,Paint*);
extern int EndPaint(H,const Paint*);
extern H CreateSolidBrush(U),CreateFontA(int,int,int,int,int,U,U,U,U,U,U,U,U,const char*),SelectObject(H,H);
extern int DeleteObject(H),SetBkMode(H,int);
extern U SetTextColor(H,U),SetBkColor(H,U);
extern H ShellExecuteA(H,const char*,const char*,const char*,const char*,int);
/* Official Windows WinHTTP and CNG APIs; 64-bit Windows uses UTF-16. */
extern H WinHttpOpen(const W*,U,const W*,const W*,U),WinHttpConnect(H,const W*,unsigned short,U),WinHttpOpenRequest(H,const W*,const W*,const W*,const W*,const W**,U);
extern int WinHttpSetTimeouts(H,int,int,int,int),WinHttpSendRequest(H,const W*,U,void*,U,U,WP),WinHttpReceiveResponse(H,void*),WinHttpQueryHeaders(H,U,const W*,void*,U*,U*),WinHttpReadData(H,void*,U,U*),WinHttpCloseHandle(H);
extern I BCryptOpenAlgorithmProvider(H*,const W*,const W*,U),BCryptHash(H,unsigned char*,U,unsigned char*,U,unsigned char*,U),BCryptCloseAlgorithmProvider(H,U);

static H inst,win,pathEdit,browseBtn,checkBtn,installBtn,releasesBtn,brush,font,titleFont,smallFont;
static char defaultDir[PATHCAP],configDir[PATHCAP],stateFile[PATHCAP],folder[PATHCAP],dest[PATHCAP];
static char installed[100]="Not checked",latest[100]="Not checked",message[240]="Check for a release to get started.";
static char resultInstalled[100],resultLatest[100],resultMessage[240];
static Release available,workRelease,resultRelease;
static int busy=0,ready=0,progress=0,resultReady=0,syncing=0;
static unsigned job=0;
static const char*metaName="download_release.txt";
static int eqi(const char*a,const char*b){while(*a&&*b){char x=*a++,y=*b++;if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return 0;}return !*a&&!*b;}
static int join(char*out,const char*a,const char*b){size_t n=strlen(a),m=strlen(b);if(!n||n+m+2>=PATHCAP)return 0;strcpy(out,a);if(out[n-1]!='\\')strcat(out,"\\");strcat(out,b);return 1;}
static int exists(const char*p){return GetFileAttributesA(p)!=0xffffffffu;}
static unsigned read_small(const char*p,char*b,unsigned cap){FILE*f=fopen(p,"rb");if(!f)return 0;unsigned n=(unsigned)fread(b,1,cap,f);int ok=!ferror(f);fclose(f);return ok?n:0;}
static int write_file(const char*p,const char*s,unsigned n){FILE*f=fopen(p,"wb");if(!f)return 0;int ok=fwrite(s,1,n,f)==n;return fclose(f)==0&&ok;}
static void status(const char*s){strcpy(message,s);InvalidateRect(win,0,0);}
static void controls(void){EnableWindow(pathEdit,!busy);EnableWindow(browseBtn,!busy);EnableWindow(checkBtn,!busy);EnableWindow(installBtn,!busy&&ready);EnableWindow(releasesBtn,!busy);InvalidateRect(win,0,0);}
static int absolute_folder(const char*s,char*out){
 if(strlen(s)<3||s[1]!=':'||s[2]!='\\')return 0;
 U n=GetFullPathNameA(s,PATHCAP,out,0);
 return n>2&&n<PATHCAP-48&&out[1]==':'&&out[2]=='\\';
}
static int app_running(void){
 H snap=CreateToolhelp32Snapshot(2,0);if(snap==INVALID_HANDLE)return -1;
 ProcessEntry e={0};e.size=sizeof e;int running=0;
 if(!Process32First(snap,&e)){CloseHandle(snap);return -1;}
 do{if(eqi(e.exe,APP_NAME)){running=1;break;}}while(Process32Next(snap,&e));
 CloseHandle(snap);return running;
}
static int sha(const unsigned char*b,U n,char hash[65]){
 H alg=0;unsigned char h[32];const char*hex="0123456789abcdef";
 if(BCryptOpenAlgorithmProvider(&alg,(const W*)L"SHA256",0,0)<0)return 0;
 I rc=BCryptHash(alg,0,0,(unsigned char*)b,n,h,32);BCryptCloseAlgorithmProvider(alg,0);if(rc<0)return 0;
 for(int i=0;i<32;i++){hash[2*i]=hex[h[i]>>4];hash[2*i+1]=hex[h[i]&15];}hash[64]=0;return 1;
}
static int file_sha(const char*p,char hash[65],unsigned*size){
 FILE*f=fopen(p,"rb");if(!f)return 0;unsigned char*b=malloc(MAX_RELEASE_SIZE+1);if(!b){fclose(f);return 0;}
 U n=(U)fread(b,1,MAX_RELEASE_SIZE+1,f);int ok=!ferror(f)&&n>0&&n<=MAX_RELEASE_SIZE;fclose(f);if(ok)ok=sha(b,n,hash);free(b);if(ok)*size=n;return ok;
}
/* WinHTTP follows HTTPS redirects by default and rejects HTTPS->HTTP downgrade.
 * Do not change certificate, TLS, zone or antivirus policies. */
static int fetch(const char*path,unsigned char*buf,unsigned max,unsigned expected,unsigned*len){
 H session=0,connect=0,request=0;int ok=0;W p[256];U code=0,z=4;*len=0;
 if(strlen(path)>=sizeof(p)/sizeof(p[0]))return 0;
 unsigned t=0;do{p[t]=(unsigned char)path[t];}while(path[t++]);
 session=WinHttpOpen((const W*)L"WardogsKitDownloader/1.0",4,0,0,0);if(!session)goto done;
 if(!WinHttpSetTimeouts(session,12000,12000,15000,15000))goto done;
 connect=WinHttpConnect(session,(const W*)L"github.com",443,0);if(!connect)goto done;
 request=WinHttpOpenRequest(connect,(const W*)L"GET",p,0,0,0,0x00800000u);if(!request)goto done;
 if(!WinHttpSendRequest(request,0,0,0,0,0,0)||!WinHttpReceiveResponse(request,0))goto done;
 if(!WinHttpQueryHeaders(request,19u|0x20000000u,0,&code,&z,0))goto done;
 if(code!=200){sprintf(resultMessage,"GitHub returned HTTP %u. Confirm the release assets are published.",code);goto done;}
 for(;;){unsigned got=0,room=max-*len;unsigned chunk=room<65536?room:65536;if(!chunk){unsigned char extra;if(!WinHttpReadData(request,&extra,1,&got)||got)goto done;break;}
  if(!WinHttpReadData(request,buf+*len,chunk,&got))goto done;if(!got)break;*len+=got;
  if(expected)PostMessageA(win,WM_PROGRESS,(WP)((U64)*len*100/expected),0);
 }
 ok=expected?*len==expected:*len>0;
done: if(request)WinHttpCloseHandle(request);if(connect)WinHttpCloseHandle(connect);if(session)WinHttpCloseHandle(session);return ok;
}
static void installed_version(const char*path,const Release*latestRelease,char hash[65],unsigned*n){
 *n=0;*hash=0;if(!exists(path)){strcpy(resultInstalled,"Not installed");return;}
 if(!file_sha(path,hash,n)){strcpy(resultInstalled,"Installed / unreadable");return;}
 if(latestRelease&&*n==latestRelease->size&&!strcmp(hash,latestRelease->hash)){sprintf(resultInstalled,"v%s",latestRelease->version);return;}
 char mp[PATHCAP],txt[MAX_MANIFEST];Release saved;
 if(join(mp,folder,metaName)&&parse_release(txt,read_small(mp,txt,sizeof txt),&saved)&&saved.size==*n&&!strcmp(saved.hash,hash)){sprintf(resultInstalled,"v%s",saved.version);return;}
 strcpy(resultInstalled,"Manual install / unknown version");
}
static int write_stage(const char*stage,const unsigned char*b,U n){
 H f=CreateFileA(stage,0x40000000u,0,0,2,0x80,0);if(f==INVALID_HANDLE)return 0;
 U got=0;int ok=WriteFile(f,b,n,&got,0)&&got==n&&FlushFileBuffers(f);CloseHandle(f);return ok;
}
/* Preserve the Internet-origin marker on the downloaded executable. Fail if
 * this location cannot retain the marker; never strip quarantine or bypass
 * Defender, SmartScreen, certificates, permissions, or sharing violations. */
static int mark_internet(const char*stage,const char*url){
 char mark[PATHCAP+32],content[512];sprintf(mark,"%s:Zone.Identifier",stage);
 sprintf(content,"[ZoneTransfer]\r\nZoneId=3\r\nHostUrl=https://github.com%s\r\n",url);
 return write_stage(mark,(const unsigned char*)content,(U)strlen(content));
}
static void check_job(void){
 char hash[65];unsigned size;unsigned len=0;unsigned char txt[MAX_MANIFEST];Release rel;
 installed_version(dest,0,hash,&size);strcpy(resultLatest,"Unavailable");strcpy(resultMessage,"Could not read the release. Check connectivity or publish the assets.");
 if(!fetch(MANIFEST_PATH,txt,sizeof txt,0,&len))return;
 if(!parse_release((const char*)txt,len,&rel)){strcpy(resultMessage,"The release manifest is invalid. No file was downloaded.");return;}
 sprintf(resultLatest,"v%s",rel.version);installed_version(dest,&rel,hash,&size);
 if(size==rel.size&&!strcmp(hash,rel.hash)){strcpy(resultMessage,"You're up to date. No download needed.");return;}
 if(resultInstalled[0]=='v'&&compare_versions(resultInstalled+1,rel.version)>0){strcpy(resultMessage,"Installed version is newer. Downgrade not offered.");return;}
 resultRelease=rel;resultReady=1;
 strcpy(resultMessage,"Release available. Close Kit Roulette and click Download & install.");
}
static void install_job(void){
 strcpy(resultLatest,latest);strcpy(resultInstalled,installed);
 int running=app_running();if(running!=0){strcpy(resultMessage,running>0?"Close all running copies of Kit Roulette, then retry.":"Could not check running apps. No update was installed.");resultReady=1;resultRelease=workRelease;return;}
 if(!exists(folder)){if(!eqi(folder,defaultDir)||!CreateDirectoryA(folder,0)){strcpy(resultMessage,"Choose an existing installation folder or use the default location.");return;}}
 U attr=GetFileAttributesA(folder);if(attr==0xffffffffu||!(attr&0x10)){strcpy(resultMessage,"The chosen installation folder is unavailable.");return;}
 char url[256],hash[65],stage[PATHCAP]={0},meta[PATHCAP],manifest[MAX_MANIFEST];unsigned len=0,size=0;int done=0;
 if(!release_path(&workRelease,url)){strcpy(resultMessage,"Invalid release version.");return;}
 unsigned char*b=malloc(workRelease.size);if(!b){strcpy(resultMessage,"Not enough memory for update.");return;}
 strcpy(resultMessage,"Download failed or the file size did not match. Existing app retained.");
 if(!fetch(url,b,workRelease.size,workRelease.size,&len))goto finish;
 if(len<2||b[0]!='M'||b[1]!='Z'||!sha(b,len,hash)||strcmp(hash,workRelease.hash)){strcpy(resultMessage,"Downloaded executable failed checksum verification. Existing app retained.");goto finish;}
 PostMessageA(win,WM_PROGRESS,100,0);
 if(!GetTempFileNameA(folder,"wdk",0,stage)||!write_stage(stage,b,len)){strcpy(resultMessage,"Could not stage the update. Existing app retained.");goto finish;}
 if(!mark_internet(stage,url)){strcpy(resultMessage,"Could not retain the download's Internet zone marker. Update stopped.");goto finish;}
 if(!file_sha(stage,hash,&size)||size!=workRelease.size||strcmp(hash,workRelease.hash)){strcpy(resultMessage,"Staged file failed verification. No replacement attempted.");goto finish;}
 if(app_running()!=0){strcpy(resultMessage,"Close Kit Roulette before replacing the app.");goto finish;}
 // Rename within the same folder: no deletion of the old executable first.
 if(!MoveFileExA(stage,dest,1|8)){sprintf(resultMessage,"Windows could not replace the existing app (error %u). Close it and check security notifications.",GetLastError());goto finish;}
 stage[0]=0;
 if(!file_sha(dest,hash,&size)||size!=workRelease.size||strcmp(hash,workRelease.hash)){strcpy(resultMessage,"Windows could not verify the installed file. Check security notifications; do not run it.");goto finish;}
 char zonePath[PATHCAP+32],zoneText[512];sprintf(zonePath,"%s:Zone.Identifier",dest);
 unsigned zoneSize=read_small(zonePath,zoneText,sizeof zoneText-1);zoneText[zoneSize]=0;
 if(!strstr(zoneText,"ZoneId=3")){strcpy(resultMessage,"Downloaded file's Internet marker could not be confirmed. Do not run the file.");goto finish;}
 sprintf(manifest,"WARDOGS_RELEASE_V1\nversion=%s\nsha256=%s\nsize=%u\n",workRelease.version,workRelease.hash,workRelease.size);
 if(join(meta,folder,metaName))write_file(meta,manifest,(unsigned)strlen(manifest));
 sprintf(resultInstalled,"v%s",workRelease.version);
 strcpy(resultMessage,"Update installed. Your existing settings were left untouched.");done=1;
finish:
 if(stage[0])DeleteFileA(stage);
 free(b);
 if(!done){resultReady=1;resultRelease=workRelease;}
}
static U worker(void*unused){(void)unused;resultReady=0;if(job==1)check_job();else install_job();PostMessageA(win,WM_DONE,0,0);return 0;}
static int capture_folder(void){
 char entered[PATHCAP];GetWindowTextA(pathEdit,entered,sizeof entered);
 if(!absolute_folder(entered,folder)||!join(dest,folder,APP_NAME)){status("Choose a valid local Windows folder (no network or relative paths).");return 0;}
 if(!eqi(folder,defaultDir)&&(!exists(folder)||!(GetFileAttributesA(folder)&0x10))){status("Choose an existing folder or use the default installation location.");return 0;}
 if(stateFile[0])write_file(stateFile,folder,(unsigned)strlen(folder));
 return 1;
}
static void start_job(unsigned op){
 if(busy||!capture_folder())return;
 if(op==2){if(!ready)return;char prompt[420];sprintf(prompt,"Install verified release v%s to:\n%s\n\nClose all copies of the app first. Continue?",available.version,folder);
  if(MessageBoxA(win,prompt,"Wardogs Kit Downloader",0x24)!=6)return;workRelease=available;
 }
 job=op;busy=1;ready=0;progress=0;status(op==1?"Checking GitHub Releases...":"Downloading release...");controls();
 H thread=CreateThread(0,0,worker,0,0,0);if(thread)CloseHandle(thread);else{busy=0;status("Could not start update check.");controls();}
}
static void browse(void){
 char file[PATHCAP]=APP_NAME;OpenName o={0};o.size=sizeof o;o.owner=win;o.filter="Wardogs Kit Roulette\0Wardogs_Kit_Roulette.exe\0\0";o.filterIndex=1;o.file=file;o.maxFile=PATHCAP;o.title="Select your existing Wardogs Kit Roulette executable";o.flags=0x1000|0x800|0x80000|0x8;
 if(GetOpenFileNameA(&o)){if(!eqi(file+o.fileOffset,APP_NAME)){status("Select Wardogs_Kit_Roulette.exe.");return;}if(o.fileOffset>3)file[o.fileOffset-1]=0;else file[o.fileOffset]=0;SetWindowTextA(pathEdit,file);}
}
static Rect rect(int x,int y,int w,int h){Rect r={x,y,x+w,y+h};return r;}
static void fill(H dc,int x,int y,int w,int h,U c){H b=CreateSolidBrush(c);Rect r=rect(x,y,w,h);FillRect(dc,&r,b);DeleteObject(b);}
static void txt(H dc,const char*t,int x,int y,int w,int h,H f,U c,U flags){Rect r=rect(x,y,w,h);H old=SelectObject(dc,f);SetTextColor(dc,c);SetBkMode(dc,1);DrawTextA(dc,t,-1,&r,flags|0x800);SelectObject(dc,old);}
static void scene(H dc){
 U muted=RGB(78,93,109),fg=RGB(25,40,54);fill(dc,0,0,640,410,RGB(245,247,249));
 fill(dc,0,0,640,85,RGB(22,38,49));txt(dc,"Wardogs Kit Downloader",22,16,596,34,titleFont,RGB(236,245,249),0x24);txt(dc,"Release updates for Wardogs Kit Roulette",24,53,594,20,smallFont,RGB(164,190,200),0x20);
 txt(dc,"INSTALLATION FOLDER",24,96,592,19,smallFont,muted,0x20);
 fill(dc,24,166,288,68,RGB(255,255,255));fill(dc,328,166,288,68,RGB(255,255,255));
 txt(dc,"INSTALLED",36,173,264,20,smallFont,muted,0x20);txt(dc,installed,36,193,264,32,font,fg,0x20|0x8000);
 txt(dc,"LATEST RELEASE",340,173,264,20,smallFont,muted,0x20);txt(dc,latest,340,193,264,32,font,fg,0x20|0x8000);
 fill(dc,24,246,592,8,RGB(216,224,230));if(progress>0)fill(dc,24,246,592*(progress>100?100:progress)/100,8,RGB(29,140,121));
 txt(dc,message,24,263,592,56,font,fg,0x10);
 txt(dc,"Source: github.com/HashiraLynx/Wardogs-Kit-Roulette",24,368,592,24,smallFont,muted,0x20|0x8000);
}
static H child(const char*cls,const char*caption,int id,int x,int y,int w,int h,U extra){H c=CreateWindowExA(0,cls,caption,WS_CHILD|WS_VISIBLE|WS_TABSTOP|extra,x,y,w,h,win,(H)(WP)id,inst,0);SendMessageA(c,WM_SETFONT,(WP)font,1);return c;}
static LR proc(H h,U m,WP w,LP l){
 (void)l;
 switch(m){
 case WM_CREATE:win=h;pathEdit=child("EDIT",defaultDir,ID_PATH,24,121,465,32,WS_BORDER|0x80);SendMessageA(pathEdit,0xc5,PATHCAP-48,0);
  browseBtn=child("BUTTON","Browse...",ID_BROWSE,500,121,116,32,0);
  checkBtn=child("BUTTON","Check for updates",ID_CHECK,24,320,190,36,0);
  installBtn=child("BUTTON","Download && install",ID_INSTALL,225,320,211,36,0);
  releasesBtn=child("BUTTON","View releases",ID_RELEASES,447,320,169,36,0);
  if(stateFile[0]){char prev[PATHCAP],valid[PATHCAP];unsigned n=read_small(stateFile,prev,sizeof prev-1);prev[n]=0;if(n&&absolute_folder(prev,valid)&&exists(valid)){syncing=1;SetWindowTextA(pathEdit,valid);syncing=0;}}
  controls();return 0;
 case WM_COMMAND:{int id=(int)(w&65535u),notification=(int)(w>>16);
  if(id==ID_PATH&&notification==0x300&&!syncing&&!busy){ready=0;strcpy(installed,"Not checked");strcpy(latest,"Not checked");progress=0;status("Folder changed. Check for updates again.");controls();}
  else if(id==ID_BROWSE&&!busy)browse();
  else if(id==ID_CHECK&&!busy)start_job(1);
  else if(id==ID_INSTALL&&!busy)start_job(2);
  else if(id==ID_RELEASES&&!busy)ShellExecuteA(win,"open","https://github.com/HashiraLynx/Wardogs-Kit-Roulette/releases",0,0,1);
  return 0;}
 case WM_PROGRESS:progress=(int)w;InvalidateRect(win,0,0);return 0;
 case WM_DONE:busy=0;ready=resultReady;available=resultRelease;strcpy(installed,resultInstalled);strcpy(latest,resultLatest);status(resultMessage);if(job==1||resultReady)progress=0;controls();return 0;
 case WM_CLOSE:if(busy){MessageBoxA(win,"Wait for the current download/check to finish.","Wardogs Kit Downloader",0x40);return 0;}break;
 case WM_PAINT:{Paint p;H dc=BeginPaint(h,&p);scene(dc);EndPaint(h,&p);return 0;}
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcA(h,m,w,l);
}
void start(void){
 char local[PATHCAP];U n=GetEnvironmentVariableA("LOCALAPPDATA",local,sizeof local);
 if(!n||n>=sizeof local||!join(defaultDir,local,"Wardogs Kit Roulette")||!join(configDir,local,"Wardogs Kit Downloader")){MessageBoxA(0,"Could not locate the per-user application folder.","Wardogs Kit Downloader",0x10);ExitProcess(1);}
 if(exists(configDir)||CreateDirectoryA(configDir,0))join(stateFile,configDir,"install_path.txt");
 inst=GetModuleHandleA(0);
 brush=CreateSolidBrush(RGB(245,247,249));
 font=CreateFontA(-16,0,0,0,400,0,0,0,1,0,0,5,0,"Segoe UI");titleFont=CreateFontA(-27,0,0,0,600,0,0,0,1,0,0,5,0,"Segoe UI");smallFont=CreateFontA(-13,0,0,0,400,0,0,0,1,0,0,5,0,"Segoe UI");
 WndClass cls={0};cls.proc=proc;cls.inst=inst;cls.cursor=LoadCursorA(0,(const char*)32512);cls.brush=brush;cls.name="WardogsKitDownloaderWindow";
 if(!RegisterClassA(&cls))ExitProcess(1);
 int sw=GetSystemMetrics(0),sh=GetSystemMetrics(1),ww=656,hh=449;
 win=CreateWindowExA(0,cls.name,"Wardogs Kit Downloader 1.0",0x00ca0000u|0x02000000u,(sw-ww)/2,(sh-hh)/2,ww,hh,0,0,inst,0);
 if(!win)ExitProcess(1);ShowWindow(win,1);UpdateWindow(win);
 Msg m;while(GetMessageA(&m,0,0,0)>0){if(!IsDialogMessageA(win,&m)){TranslateMessage(&m);DispatchMessageA(&m);}}
 DeleteObject(font);DeleteObject(titleFont);DeleteObject(smallFont);DeleteObject(brush);ExitProcess(0);
}
