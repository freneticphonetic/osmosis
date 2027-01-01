#include <unistd.h>
#include <string.h>
extern char **environ;
int main(int argc,char **argv){
    if(argc!=3||strcmp(argv[0],"custom-name")||strcmp(argv[1],"a b")||strcmp(argv[2],"two"))return 21;
    if(!environ||!environ[0]||strcmp(environ[0],"OSMOSIS_TEST=ok")||environ[1])return 22;
    const char *ok="EXEC ARGV/ENV PASS\n";
    return write(1,ok,strlen(ok))==(ssize_t)strlen(ok)?0:23;
}
