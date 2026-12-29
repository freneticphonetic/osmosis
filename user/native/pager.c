#include "lib.h"
#ifndef BACKWARD
#define BACKWARD 0
#endif
static long key(void){
 char c;
 for(;;){long n=call(OS_READ,0,(long)&c,1);if(n==-11){call(OS_YIELD,0,0,0);continue;}if(n!=1)return -1;if(c=='\n'||c=='\r')return '\n';
  if(c=='q'||c=='b'||c==' '){char tail;for(;;){long r=call(OS_READ,0,(long)&tail,1);if(r==-11){call(OS_YIELD,0,0,0);continue;}if(r!=1)return -1;if(tail=='\n'||tail=='\r')break;}return (unsigned char)c;}
  return (unsigned char)c;}
}
static long page(long fd,long offset,int rows){
 if(call(OS_SEEK,fd,offset,0)<0)return -1;
 char c;int lines=0,col=0;long n;
 while(lines<rows&&(n=call(OS_READ,fd,(long)&c,1))==1){
  write_bytes(&c,1);offset++;
  if(c=='\n'){lines++;col=0;}else if(c!='\r'&&++col==80){lines++;col=0;}
 }
 if(lines<rows)return n<0?-1:offset;
 return offset;
}
void _start(const char *arg){
 int plain=0;
 if(arg[0]=='-'&&arg[1]=='c'&&arg[2]==' '){plain=1;arg+=3;}
 if(!*arg){say(BACKWARD?"usage: less [-c] PATH\n":"usage: more [-c] PATH\n");quit(2);}
 long fd=call(OS_OPEN,(long)arg,0,0);
 if(fd<0){say("pager: cannot open file\n");quit(1);}
 long end=call(OS_SEEK,fd,0,2),pos=0,history[256];unsigned used=0;
 if(end<0)quit(1);
 if(plain){char b[128];call(OS_SEEK,fd,0,0);long n;while((n=call(OS_READ,fd,(long)b,sizeof b))>0)write_bytes(b,(size_t)n);call(OS_CLOSE,fd,0,0);quit(n<0);}
 int rows=20;
 while(pos<end){
  long start=pos;pos=page(fd,pos,rows);if(pos<0)quit(1);
  if(pos>=end&&!BACKWARD)break;
  if(used<256)history[used++]=start;
  for(;;){
   say(pos>=end?"(END) [q quit, b back; Enter to submit]\n":"--More-- [Enter line, space+Enter page, q+Enter quit, b+Enter back]\n");
   long c=key();if(c<0)quit(1);
   if(c=='q'){call(OS_CLOSE,fd,0,0);quit(0);}
   if(c=='b'&&BACKWARD){if(used>1)used--;pos=used?history[--used]:0;rows=20;break;}
   if(pos>=end)continue;
   if(c=='\n'||c==' '){rows=c=='\n'?1:20;break;}
  }
 }
 call(OS_CLOSE,fd,0,0);quit(0);
}
