/* Linux-side mocked Win32 tests for the real downloader's release workflow.
 * Not a live Windows integration test. The fake HTTP server never connects. */
#include <assert.h>
#include <errno.h>
#include <unistd.h>
#include <sys/stat.h>
#include <openssl/sha.h>
#include "downloader.c"
static unsigned char payload[1024], served[1024];static char body[MAX_MANIFEST],lastPath[256];
static unsigned pos,bodySize,servedSize=sizeof served,serial,moved,requested;
static int mockRunning=0,mockLock=0,mockZoneFail=0,manifestRequest=0;
static unsigned httpCode=200;
static const H snapshot=(H)1;
int PostMessageA(H h,U m,WP w,LP l){(void)h;(void)m;(void)w;(void)l;return 1;}
H CreateToolhelp32Snapshot(U a,U b){(void)a;(void)b;return snapshot;}
int Process32First(H h,ProcessEntry*e){(void)h;strcpy(e->exe,mockRunning?APP_NAME:"other.exe");return 1;}
int Process32Next(H h,ProcessEntry*e){(void)h;(void)e;return 0;}
int CloseHandle(H h){return h==snapshot?1:fclose((FILE*)h)==0;}
U GetFileAttributesA(const char*p){struct stat s;return stat(p,&s)?0xffffffffu:S_ISDIR(s.st_mode)?0x10:0x80;}
U GetLastError(void){return 32;}
int CreateDirectoryA(const char*p,void*dummy){(void)dummy;return mkdir(p,0700)==0;}
U GetTempFileNameA(const char*f,const char*p,U u,char*out){(void)p;(void)u;sprintf(out,"%s\\stage%u.tmp",f,++serial);return write_file(out,"",0)?serial:0;}
H CreateFileA(const char*p,U a,U b,void*c,U d,U e,H f){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;if(mockZoneFail&&strstr(p,":Zone.Identifier"))return INVALID_HANDLE;FILE*r=fopen(p,"wb");return r?(H)r:INVALID_HANDLE;}
int WriteFile(H f,const void*b,U n,U*w,void*x){(void)x;*w=(U)fwrite(b,1,n,(FILE*)f);return *w==n;}
int FlushFileBuffers(H f){return fflush((FILE*)f)==0;}
int MoveFileExA(const char*a,const char*b,U f){(void)f;if(mockLock)return 0;char x[300],y[300];sprintf(x,"%s:Zone.Identifier",a);sprintf(y,"%s:Zone.Identifier",b);assert(!rename(x,y));if(rename(a,b))return 0;moved++;return 1;}
int DeleteFileA(const char*p){char mark[300];sprintf(mark,"%s:Zone.Identifier",p);unlink(mark);return !unlink(p);}
I BCryptOpenAlgorithmProvider(H*a,const W*b,const W*c,U d){(void)b;(void)c;(void)d;*a=(H)1;return 0;}
I BCryptHash(H a,unsigned char*b,U c,unsigned char*d,U e,unsigned char*f,U g){(void)a;(void)b;(void)c;assert(g==32);return SHA256(d,e,f)?0:-1;}
I BCryptCloseAlgorithmProvider(H a,U b){(void)a;(void)b;return 0;}
H WinHttpOpen(const W*a,U b,const W*c,const W*d,U e){(void)a;(void)b;(void)c;(void)d;(void)e;return (H)1;}
H WinHttpConnect(H a,const W*b,unsigned short c,U d){(void)a;(void)b;(void)d;assert(c==443);return (H)2;}
H WinHttpOpenRequest(H a,const W*b,const W*c,const W*d,const W*e,const W**f,U g){(void)a;(void)b;(void)d;(void)e;(void)f;assert(g&0x00800000u);unsigned i=0;while(c[i]&&i<255){lastPath[i]=(char)c[i];i++;}lastPath[i]=0;manifestRequest=!strcmp(lastPath,MANIFEST_PATH);pos=0;requested++;return (H)3;}
int WinHttpSetTimeouts(H a,int b,int c,int d,int e){(void)a;(void)b;(void)c;(void)d;(void)e;return 1;}
int WinHttpSendRequest(H a,const W*b,U c,void*d,U e,U f,WP g){(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;return 1;}
int WinHttpReceiveResponse(H a,void*b){(void)a;(void)b;return 1;}
int WinHttpQueryHeaders(H a,U b,const W*c,void*d,U*e,U*f){(void)a;(void)b;(void)c;(void)e;(void)f;*(U*)d=httpCode;return 1;}
int WinHttpReadData(H a,void*b,U c,U*d){(void)a;unsigned total=manifestRequest?bodySize:servedSize;unsigned n=total-pos;if(n>c)n=c;memcpy(b,(manifestRequest?(const unsigned char*)body:served)+pos,n);pos+=n;*d=n;return 1;}
int WinHttpCloseHandle(H a){(void)a;return 1;}
static void reset_result(void){resultReady=0;memset(&resultRelease,0,sizeof resultRelease);}
static void release_text(const char*v,const unsigned char*buf,unsigned n){char h[65];assert(sha(buf,n,h));bodySize=(unsigned)sprintf(body,"WARDOGS_RELEASE_V1\nversion=%s\nsha256=%s\nsize=%u\n",v,h,n);}
static void no_replace(unsigned before){assert(moved==before);char old[8];assert(read_small(dest,old,sizeof old)==3&&!memcmp(old,"OLD",3));}
int main(void){
 char temp[]="/tmp/wd-dl-test-XXXXXX";assert(mkdtemp(temp));assert(!chdir(temp));
 strcpy(defaultDir,"app");strcpy(folder,"app");assert(CreateDirectoryA(folder,0));assert(join(dest,folder,APP_NAME));assert(write_file(dest,"OLD",3));
 char settings[260];assert(join(settings,folder,"settings.ini"));assert(write_file(settings,"my settings",11));
 memset(payload,42,sizeof payload);payload[0]='M';payload[1]='Z';memcpy(served,payload,sizeof served);release_text("3.4.0",payload,sizeof payload);
 Release r;assert(parse_release(body,bodySize,&r)&&r.size==sizeof payload&&!strcmp(r.version,"3.4.0"));assert(compare_versions("3.4.1","3.4.0")>0);
 char url[256];assert(release_path(&r,url)&&!strcmp(url,REPO_PATH "/releases/download/v3.4.0/" APP_NAME));
 const char *bad[]={"", "WARDOGS_RELEASE_V1\nversion=../bad\nsha256=0\nsize=1024\n","WARDOGS_RELEASE_V1\nversion=3.4.0\nsha256=bad\nsize=1024\n"};
 for(unsigned i=0;i<sizeof bad/sizeof bad[0];i++)assert(!parse_release(bad[i],strlen(bad[i]),&r));
 char invalid[MAX_MANIFEST];strcpy(invalid,body);strcat(invalid,"extra");assert(!parse_release(invalid,strlen(invalid),&r));
 reset_result();httpCode=404;check_job();assert(!resultReady&&strstr(resultMessage,"404"));
 reset_result();httpCode=200;check_job();assert(resultReady&&!strcmp(resultRelease.version,"3.4.0")&&strstr(resultInstalled,"unknown"));workRelease=resultRelease;strcpy(latest,resultLatest);strcpy(installed,resultInstalled);
 unsigned before=moved,requests=requested;mockRunning=1;reset_result();install_job();assert(requested==requests);no_replace(before);mockRunning=0;
 served[500]^=1;reset_result();install_job();assert(strstr(resultMessage,"checksum"));no_replace(before);served[500]^=1;
 servedSize--;reset_result();install_job();no_replace(before);servedSize++;
 mockZoneFail=1;reset_result();install_job();assert(strstr(resultMessage,"zone marker"));no_replace(before);mockZoneFail=0;
 mockLock=1;reset_result();install_job();assert(strstr(resultMessage,"could not replace"));no_replace(before);mockLock=0;
 reset_result();install_job();assert(!resultReady&&moved==before+1&&!strcmp(resultInstalled,"v3.4.0")&&strstr(resultMessage,"installed"));assert(!strcmp(lastPath,url));
 unsigned char actual[1024];assert(read_small(dest,(char*)actual,sizeof actual)==sizeof payload&&!memcmp(payload,actual,sizeof payload));
 char sz[25];assert(read_small(settings,sz,sizeof sz)==11&&!memcmp(sz,"my settings",11));
 reset_result();check_job();assert(!resultReady&&strstr(resultMessage,"up to date"));
 release_text("3.3.0",payload,512);reset_result();check_job();assert(!resultReady&&strstr(resultMessage,"Downgrade"));
 puts("Passed manifest/URL, HTTP error, locked/running app, wrong digest/size, Internet marker failure, replacement, settings preservation, up-to-date and downgrade checks.");
 return 0;
}
