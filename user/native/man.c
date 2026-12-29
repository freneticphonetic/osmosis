#include "lib.h"
void _start(const char *arg){
 int plain=0;if(arg[0]=='-'&&arg[1]=='c'&&arg[2]==' '){plain=1;arg+=3;}
 const char *section="1";if(arg[0]>='1'&&arg[0]<='9'&&arg[1]==' '){static char sec[2];sec[0]=arg[0];section=sec;arg+=2;}
 if(!*arg){say("usage: man [-c] [SECTION] NAME\n");quit(2);}
 for(const char *p=arg;*p;p++)if(!((*p>='a'&&*p<='z')||(*p>='0'&&*p<='9')||*p=='_'||*p=='-')){say("man: invalid name\n");quit(2);}
 char path[OS_PATH_MAX],args[OS_ARG_MAX];const char *prefix="/usr/share/man/man";
 if(length(prefix)+length(arg)+5>=sizeof path)quit(2);
 size_t n=strlcpy(path,prefix,sizeof path);path[n++]=section[0];path[n++]='/';n+=strlcpy(path+n,arg,sizeof path-n);path[n++]='.';path[n++]=section[0];path[n]=0;
 long fd=call(OS_OPEN,(long)path,0,0);if(fd<0){say("man: no manual entry for ");say(arg);say("\n");quit(1);}call(OS_CLOSE,fd,0,0);
 if(plain){strlcpy(args,"-c ",sizeof args);strlcpy(args+3,path,sizeof args-3);}else strlcpy(args,path,sizeof args);
 long pid=spawn("/bin/less",args);if(pid<0)quit(1);long status=waitpid(pid);quit(status<0?1:(int)status);
}
