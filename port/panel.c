#include "panel.h"
#include "gl98.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

// Five columns, low bit at the top. No host font or desktop renderer required.
static const unsigned char glyph[128][5] = {
 ['A']={126,9,9,9,126}, ['B']={127,73,73,73,54}, ['C']={62,65,65,65,34},
 ['D']={127,65,65,65,62}, ['E']={127,73,73,73,65}, ['F']={127,9,9,9,1},
 ['G']={62,65,73,73,122}, ['H']={127,8,8,8,127}, ['I']={65,65,127,65,65},
 ['J']={32,64,65,63,1}, ['K']={127,8,20,34,65}, ['L']={127,64,64,64,64},
 ['M']={127,2,12,2,127}, ['N']={127,4,8,16,127}, ['O']={62,65,65,65,62},
 ['P']={127,9,9,9,6}, ['Q']={62,65,81,33,94}, ['R']={127,9,25,41,70},
 ['S']={70,73,73,73,49}, ['T']={1,1,127,1,1}, ['U']={63,64,64,64,63},
 ['V']={31,32,64,32,31}, ['W']={127,32,24,32,127}, ['X']={99,20,8,20,99},
 ['Y']={3,4,120,4,3}, ['Z']={97,81,73,69,67}, ['0']={62,81,73,69,62},
 ['1']={0,66,127,64}, ['2']={98,81,73,73,70}, ['3']={34,65,73,73,54},
 ['4']={24,20,18,127,16}, ['5']={39,69,69,69,57}, ['6']={62,73,73,73,48},
 ['7']={1,1,113,9,7}, ['8']={54,73,73,73,54}, ['9']={6,73,73,73,62},
 ['-']={8,8,8,8,8}, ['+']={8,8,62,8,8}, ['.']={0,96,96}, [',']={0,64,32},
 ['/']={64,48,8,6,1}, ['\\']={1,6,8,48,64}, ['%']={67,51,8,102,97},
 ['!']={0,0,95}, ['?']={2,1,89,9,6}, ['(']={0,28,34,65}, [')']={0,65,34,28},
 ['[']={0,127,65,65}, [']']={0,65,65,127}, ['=']={20,20,20,20,20},
 ['<']={8,20,34,65}, ['>']={65,34,20,8}, [':']={0,54,54}, [';']={0,86,54},
 ['*']={20,8,62,8,20}, ['_']={64,64,64,64,64}, ['\'']={0,0,3}, ['|']={0,0,127}
};
static uint32_t image[480][640];
enum { bg=0x060f1b, line=0x26485c, cyan=0x5cdef2, white=0xe6f4fa,
       gold=0xffbc53, dim=0x98b4c6, ink=0x061625 };
static void box(int x, int y, int w, int h, uint32_t rgb)
{
    uint32_t c=0xff000000 | (rgb<<16 & 0xff0000) | (rgb & 0xff00) | rgb>>16;
    for (int j=y; j<y+h; ++j)
        for (int i=x; i<x+w; ++i)
            if ((unsigned)i<640 && (unsigned)j<480) image[j][i]=c;
}

static void text(int x, int y, const char *s, int max, int color, int scale)
{
    for (; *s && max-->0; ++s,x+=6*scale) {
        unsigned c=toupper((unsigned char)*s);
        for (int i=0;i<5;i++)
            for (int j=0;j<7;j++)
                if (glyph[c<128?c:'?'][i] & (1<<j))
                    box(x+i*scale,y+j*scale,scale,scale,color);
    }
}

const char *const pages[] = {"Game","Video","Audio","Pad","Keys","Mouse"};

void panel_paint(const Panel *p)
{
    box(0,0,640,480,bg);
    box(0,0,640,58,0x0c2032);
    for (int i=0;i<4;i++) box(22+i*6,20-i*2,4,12+i*4, i==3?gold:cyan);
    text(58,17,"OPENXW",6,white,3);
    text(184,21,"Settings",8,cyan,2);
    text(348,22,p->status,23,dim,2);
    for (int i=0;i<6;i++) {
        int x=20+i*100;
        box(x,62,98,33,i==p->page?cyan:0x102d43);
        text(x+50-(int)strlen(pages[i])*6,72,pages[i],8,i==p->page?ink:dim,2);
    }
    for (int i=0;i<PANEL_ROWS && p->first+i<p->count;i++) {
        int y=108+27*i, active=p->first+i==p->selected;
        const PanelRow *r=&p->rows[i];
        int n=(int)strlen(r->value);
        if(n>24)n=24;
        box(21,y,592,26,active?0x16465b:i%2?0x0d2032:0x0b1b2b);
        if (active) box(21,y,5,26,gold);
        text(35,y+6,r->label,46-n,active?white:dim,2);
        text(598-n*12,y+6,r->value,n,active?gold:cyan,2);
    }
    if (p->count>PANEL_ROWS) {
        box(617,108,3,270,line);
        box(617,108+p->first*270/p->count,3,PANEL_ROWS*270/p->count,cyan);
    }
    box(20,390,600,1,line);
    text(23,403,p->help,50,gold,2);
    text(23,431,p->footer,50,white,2);
    text(23,455,"Tab / L1 R1   Pages     Esc / Select   Save+close",50,dim,2);
    if (*p->prompt) {
        box(36,179,568,128,gold);
        box(38,181,564,124,ink);
        text(54,199,p->prompt,44,gold,2);
        text(54,235,p->detail,44,white,2);
        text(54,276,p->hint,44,cyan,2);
    }
    if (p->cursor) {
        for(int i=0;i<16;++i){
            box(p->x,p->y+i,i*2/3+2,1,ink);
            if(i>1 && i<14) box(p->x+1,p->y+i,i*2/3,1,white);
        }
    }
}

void panel_present(int changed) { gl98_panel(changed ? &image[0][0] : NULL); }
