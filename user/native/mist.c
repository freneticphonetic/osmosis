#include "lib.h"
struct phrase { const char *de,*en; int level,mode; };
static const struct phrase phrases[]={
{"Mist!","Crap!",1,0},{"Verflixt!","Blast it!",1,0},{"Quatsch!","Nonsense!",1,0},
{"Verdammt!","Damn it!",2,0},{"Sauerei!","What an outrage!",2,0},{"Zum Teufel!","To hell with it!",2,0},
{"Scheiße!","Shit!",3,0},{"Arschloch!","Asshole!",3,0},{"Scheiß drauf!","Fuck it!",3,0},
{"Verdammte Scheiße!","Fucking hell!",4,0},{"Verpiss dich!","Fuck off!",4,0},{"Leck mich am Arsch!","Kiss my ass!",4,0},{"Fick dich!","Fuck you!",4,0},
{"Na toll, ein Mercedes.","Oh great, a Mercedes.",1,1},{"Fahr doch endlich!","Get moving already!",2,1},{"Was soll der Scheiß?","What the fuck is this?",3,1},{"Auf Wiedersehen, du Arschloch!","Goodbye, asshole!",4,1},
{"Mist! Schon wieder ein Fehler.","Crap! Another error.",1,2},{"Verdammt, wo ist die Datei?","Damn it, where is the file?",2,2},{"Dieser Scheißcode!","This fucking code!",3,2},{"Verdammte Scheiße! Schon wieder ein Absturz!","Fucking hell! Another crash!",4,2}};
static void out(int fd,const char *s){if(call(OS_WRITE,fd,(long)s,length(s))!=(long)length(s))quit(1);}
static int number(const char *s,int max){int n=0;if(!*s)return -1;while(*s){if(*s<'0'||*s>'9')return -1;n=n*10+*s++-'0';if(n>max)return -1;}return n;}
static void usage(void){out(1,"mist 1.0.0: German profanity\nusage: mist [-1|-2|-3|-4] [-r|-d] [-e] [-t] [-n count] [-x status] [-l] [-h] [-v]\n");}
static void bad(void){out(2,"mist: invalid option or argument\n");quit(2);}
void _start(const char *arg){
 char buf[OS_ARG_MAX];char *args[OS_ARG_MAX/2+1];int argc=0;
 if(length(arg)>=sizeof buf)bad();
 strlcpy(buf,arg,sizeof buf);char *p=buf;
 while(*p){while(*p==' '||*p=='\t')p++;if(!*p)break;args[argc++]=p;while(*p&&*p!=' '&&*p!='\t')p++;if(*p)*p++=0;}
 int level=0,mode=0,fd=1,translate=0,count=1,status=0,list=0;
 for(int i=0;i<argc;i++){const char *a=args[i];
 if(a[0]!='-'||!a[1]||a[2])bad();
 switch(a[1]){
 case '1':case '2':case '3':case '4':level=a[1]-'0';break;
 case 'r':mode=1;break;case 'd':mode=2;break;case 'e':fd=2;break;case 't':translate=1;break;case 'l':list=1;break;
 case 'n':if(++i>=argc||(count=number(args[i],10000))<1)bad();break;
 case 'x':if(++i>=argc||(status=number(args[i],255))<0)bad();break;
 case 'h':usage();quit(0);case 'v':out(1,"mist 1.0.0\n");quit(0);default:bad();}}
 unsigned pool[sizeof phrases/sizeof phrases[0]],n=0;
 for(unsigned i=0;i<sizeof phrases/sizeof phrases[0];i++)if(list||(phrases[i].mode==mode&&(!level||phrases[i].level==level)))pool[n++]=i;
 uint64_t seed=(uint64_t)call(OS_TICKS,0,0,0)^((uint64_t)call(OS_GETPID,0,0,0)<<32);
 if(!seed)seed=1;
 for(unsigned i=0;i<(list?n:(unsigned)count);i++){seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;const struct phrase *v=&phrases[pool[list?i:seed%n]];out(fd,v->de);if(translate){out(fd," — ");out(fd,v->en);}out(fd,"\n");}
 quit(status);
}
