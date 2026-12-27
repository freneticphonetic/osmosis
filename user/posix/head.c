#include <unistd.h>
#include <fcntl.h>
#include <string.h>
int main(int argc,char **argv){
    if(argc!=2){const char *s="usage: head PATH\n";write(2,s,strlen(s));return 2;}
    int fd=open(argv[1],O_RDONLY);if(fd<0)return 1;
    char b[128];int lines=0;ssize_t n;
    while(lines<10&&(n=read(fd,b,sizeof b))>0){
        size_t k=0;while(k<(size_t)n){if(b[k++]=='\n'&&++lines==10)break;}
        size_t off=0;while(off<k){ssize_t w=write(1,b+off,k-off);if(w<=0){close(fd);return 1;}off+=(size_t)w;}
    }
    int rc=lines<10&&n<0;return close(fd)<0||rc;
}
