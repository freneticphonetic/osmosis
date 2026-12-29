#include "lib.h"
static void help(void){
    say("Commands: help, man NAME, more PATH, less PATH, vi [PATH], mist, ls, cat PATH, echo TEXT, selftest, uname, pid, uptime, wc PATH, head PATH, posixprobe alpha beta, cd [PATH], pwd, status, run /bin/PROGRAM [ARG], exit\n");
}
static long last_status;
static void execute(char *line){
    while(*line==' ')line++;
    if(!*line)return;
    char *arg=line;
    while(*arg&&*arg!=' ')arg++;
    if(*arg)*arg++=0;
    while(*arg==' ')arg++;
    if(equal(line,"help")){help();return;}
    if(equal(line,"pwd")){
        char cwd[OS_PATH_MAX];long rc=call(OS_GETCWD,(long)cwd,sizeof cwd,0);
        last_status=rc<0?rc:0;if(rc>=0){say(cwd);say("\n");}return;
    }
    if(equal(line,"cd")){
        last_status=call(OS_CHDIR,(long)(*arg?arg:"/"),0,0);
        if(last_status<0){say("cd: ");num(last_status);say("\n");}return;
    }
    if(equal(line,"status")){num(last_status);say("\n");return;}
    if(equal(line,"exit")){say("shell exit\n");quit(0);}
    char path[OS_PATH_MAX];
    if(equal(line,"run")){
        char *end=arg;while(*end&&*end!=' ')end++;
        if(*end)*end++=0;
        if(!*arg||length(arg)>=sizeof path){say("usage: run /PATH [ARG]\n");return;}
        strlcpy(path,arg,sizeof path);
        arg=end;while(*arg==' ')arg++;
    }else if(line[0]=='/'||line[0]=='.'){
        if(length(line)>=sizeof path){say("command too long\n");last_status=2;return;}
        strlcpy(path,line,sizeof path);
    }else{
        if(length(line)+5>=sizeof path){say("command too long\n");return;}
        path[0]='/';path[1]='b';path[2]='i';path[3]='n';path[4]='/';
        strlcpy(path+5,line,sizeof path-5);
    }
    long child=spawn(path,arg);
    if(child<0){last_status=child;say("cannot launch ");say(path);say(": ");num(child);say("\n");return;}
    long status=waitpid(child);last_status=status;
    say("status ");num(status);say("\n");
}
void _start(const char *arg){
    (void)arg;
    say("OS/mosis native userspace shell\n");help();
    char line[OS_ARG_MAX];size_t len=0;int overflow=0,last_cr=0;
    say("osmosis> ");
    for(;;){
        char c;long r=call(OS_READ,0,(long)&c,1);
        if(r==-11){call(OS_YIELD,0,0,0);continue;}
        if(r!=1)quit(1);
        if(c=='\n'&&last_cr){last_cr=0;continue;}
        last_cr=c=='\r';
        if(c=='\r'||c=='\n'){
            say("\n");
            if(overflow)say("line too long\n");else{line[len]=0;execute(line);}
            len=0;overflow=0;say("osmosis> ");
        }else if(c==8||c==127){
            if(!overflow&&len){len--;say("\b \b");}
        }else if(c>=32&&c<127){
            if(len+1<sizeof line&&!overflow){line[len++]=c;write_bytes(&c,1);}
            else overflow=1;
        }
    }
}
