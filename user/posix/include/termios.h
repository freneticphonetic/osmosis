#ifndef OSMOSIS_TERMIOS_H
#define OSMOSIS_TERMIOS_H
typedef unsigned tcflag_t;
#define ICANON 1U
#define ECHO 2U
#define TCSANOW 0
#define TCSADRAIN 1
#define TCSAFLUSH 2
struct termios {tcflag_t c_iflag,c_oflag,c_cflag,c_lflag;unsigned char c_cc[16];};
int tcgetattr(int,struct termios *);
int tcsetattr(int,int,const struct termios *);
void cfmakeraw(struct termios *);
#endif
