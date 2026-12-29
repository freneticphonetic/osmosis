#include "lib.h"
/* Line-submitted modal editor for the serial console. Archive is read-only. */
#define CAP 8192
static char buf[CAP],input[256];
static size_t len,pos;
static int dirty;
static long read_line(void){
 size_t n=0;int overflow=0;
 for(;;){char c;long r=call(OS_READ,0,(long)&c,1);
 if(r==-11){call(OS_YIELD,0,0,0);continue;}if(r!=1)return -1;
 if(c=='\n'||c=='\r'){input[n]=0;return overflow?-2:(long)n;}
 if(c==8||c==127){if(n)n--;continue;}
 if(n+1<sizeof input)input[n++]=c;else overflow=1;}
}
static size_t start(size_t p){while(p&&buf[p-1]!='\n')p--;return p;}
static size_t end(size_t p){while(p<len&&buf[p]!='\n')p++;return p;}
static void insert(const char *s,size_t n){if(n>CAP-len){say("vi: buffer full\n");return;}for(size_t i=len;i>pos;i--)buf[i+n-1]=buf[i-1];for(size_t i=0;i<n;i++)buf[pos+i]=s[i];pos+=n;len+=n;dirty=1;}
static void erase(size_t a,size_t b){if(a>=b)return;for(size_t i=b;i<len;i++)buf[a+i-b]=buf[i];len-=b-a;pos=a;dirty=1;}
static void show(void){size_t a=start(pos),b=end(pos);say("line: ");write_bytes(buf+a,b-a);say("\n");}
void _start(const char *arg){
 if(equal(arg,"-h")){say("usage: vi [PATH]\nCommands: h l j k 0 $ i a dd x G gg :p :q :q! :w\nInsert mode: submit text lines; . returns to command mode.\n");quit(0);}
 if(*arg){long fd=call(OS_OPEN,(long)arg,0,0);if(fd<0){say("vi: cannot open file\n");quit(1);}long n=0;while(len<CAP&&(n=call(OS_READ,fd,(long)(buf+len),CAP-len>4096?4096:CAP-len))>0)len+=(size_t)n;
 char extra;if(len==CAP&&call(OS_READ,fd,(long)&extra,1)!=0){say("vi: file too large\n");quit(1);}if(len<CAP&&n<0){say("vi: read failed\n");quit(1);}call(OS_CLOSE,fd,0,0);}
 say("vi: serial modal editor (read-only filesystem; edits in RAM)\n");show();
 int mode=0;
 for(;;){say(mode?"-- INSERT -- > ":"vi> ");long n=read_line();if(n==-2){say("vi: input line too long\n");continue;}if(n<0)quit(1);
 if(mode){if(equal(input,".")){mode=0;show();}else if((size_t)n+1<=CAP-len){insert(input,(size_t)n);insert("\n",1);}else say("vi: buffer full\n");continue;}
 if(equal(input,":q!"))quit(0);
 if(equal(input,":q")){if(dirty){say("vi: unsaved changes; :q! to discard\n");continue;}quit(0);}
 if(equal(input,":w")||equal(input,":wq")){say("vi: read-only filesystem; cannot save\n");continue;}
 if(equal(input,":p")){write_bytes(buf,len);say("\n");continue;}
 if(equal(input,"i")||equal(input,"a")){if(input[0]=='a'&&pos<len&&buf[pos]!='\n')pos++;mode=1;continue;}
 if(equal(input,"dd")){size_t a=start(pos),b=end(pos);erase(a,b<len?b+1:b);}
 else if(equal(input,"x")){if(pos<len&&buf[pos]!='\n')erase(pos,pos+1);}
 else if(equal(input,"h")){if(pos>start(pos))pos--;}
 else if(equal(input,"l")){if(pos<end(pos))pos++;}
 else if(equal(input,"0"))pos=start(pos);
 else if(equal(input,"$"))pos=end(pos);
 else if(equal(input,"gg"))pos=0;
 else if(equal(input,"G"))pos=len?start(len-1):0;
 else if(equal(input,"j")){size_t b=end(pos);if(b<len)pos=b+1;}
 else if(equal(input,"k")){size_t a=start(pos);if(a)pos=start(a-1);}
 else {say("vi: unknown command (try :p or :q!)\n");continue;}
 show();}
}
