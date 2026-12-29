#ifndef OSMOSIS_IOCTL_H
#define OSMOSIS_IOCTL_H
#define TIOCGWINSZ 0x5413U
#define TIOCSWINSZ 0x5414U
struct winsize {unsigned short ws_row,ws_col,ws_xpixel,ws_ypixel;};
int ioctl(int,unsigned long,...);
#endif
