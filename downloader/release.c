#include "release.h"
#include <stdio.h>
#include <string.h>
static int digits(const char**p,unsigned *v,unsigned cap){
 unsigned n=0;int count=0;while(**p>='0'&&**p<='9'){unsigned d=**p-'0';if(n>(cap-d)/10)return 0;n=n*10+d;(*p)++;if(++count>9)return 0;}
 *v=n;return count>0;
}
static int version(const char*s,unsigned parts[3]){
 const char*p=s;for(int j=0;j<3;j++){if(!digits(&p,&parts[j],99999))return 0;if(j!=2){if(*p++!='.')return 0;}}
 return !*p;
}
static int line(const char**p,const char*end,char*buf,unsigned max){
 unsigned n=0;while(*p<end&&**p!='\n'&&**p!='\r'){if(!**p||n+1>=max)return 0;buf[n++]=*(*p)++;}
 if(*p<end&&**p=='\r')(*p)++;
 if(*p<end&&**p=='\n')(*p)++;
 buf[n]=0;return 1;
}
int parse_release(const char*text,unsigned len,Release*out){
 if(!text||!out||!len||len>MAX_MANIFEST)return 0;
 char l[100];const char*p=text,*end=text+len;Release r={0};unsigned parts[3];if(!line(&p,end,l,sizeof l)||strcmp(l,"WARDOGS_RELEASE_V1"))return 0;
 if(!line(&p,end,l,sizeof l)||strncmp(l,"version=",8)||strlen(l+8)>=sizeof r.version||!version(l+8,parts))return 0;strcpy(r.version,l+8);
 if(!line(&p,end,l,sizeof l)||strncmp(l,"sha256=",7)||strlen(l+7)!=64)return 0;
 for(int j=0;j<64;j++){char c=l[j+7];if(c>='A'&&c<='F')c+=32;if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return 0;r.hash[j]=c;}
 if(!line(&p,end,l,sizeof l)||strncmp(l,"size=",5))return 0;
 const char*q=l+5;if(!digits(&q,&r.size,MAX_RELEASE_SIZE)||*q||r.size<512||p!=end)return 0;
 *out=r;return 1;
}
int compare_versions(const char*a,const char*b){unsigned x[3],y[3];if(!version(a,x)||!version(b,y))return 0;for(int j=0;j<3;j++){if(x[j]!=y[j])return x[j]>y[j]?1:-1;}return 0;}
int release_path(const Release*r,char out[256]){unsigned parts[3];if(!version(r->version,parts))return 0;sprintf(out,REPO_PATH "/releases/download/v%s/" APP_NAME,r->version);return 1;}
