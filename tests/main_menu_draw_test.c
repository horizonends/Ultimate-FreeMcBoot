/* Execute the actual GS renderer with native-font metrics and SVG draw sinks. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#define MAINMENU_HOST_TEST
typedef unsigned int u32;
typedef struct {unsigned char r,g,b,a;float q;} GS_RGBAQ;
typedef struct {int width,height;} GS_IMAGE;
struct UIDrawGlobal {int width,height;};
struct ClutImage {int unused;};
#define GS_SETREG_RGBAQ(r,g,b,a,q) (GS_RGBAQ){r,g,b,a,q}
#define GS_BLACK GS_SETREG_RGBAQ(0,0,0,128,0)
#define GS_GREY GS_SETREG_RGBAQ(48,48,48,128,0)
#define GS_LGREY GS_SETREG_RGBAQ(80,80,80,128,0)
#define GS_BLUE GS_SETREG_RGBAQ(0,0,128,128,0)
#define GS_WHITE GS_SETREG_RGBAQ(128,128,128,128,0)
#define GS_WHITE_FONT GS_WHITE
#define GS_YELLOW_FONT GS_SETREG_RGBAQ(0,112,255,128,0)
#define PAD_CIRCLE 1
#define PAD_CROSS 2
#define BUTTON_TYPE_CIRCLE 0
#define BUTTON_TYPE_CROSS 1
#include "../installer/UI.h"
#include "../installer/card_info.h"
#include "main_menu_data_actual.inc"
unsigned short SelectButton=PAD_CROSS,CancelButton=PAD_CIRCLE;
static struct CardInfoSnapshot snapshots[2];
static FT_Library library;
static FT_Face face;
static FILE *svg;
static int textCount,legendCount,highlightCount;
static const char *labels[]={"Install Ultimate Free McBoot","Format Memory Card","PS2 Memory Card Duplicator","Uninstall FMCB","Memory Card to USB Backup","Restore USB Backup to Card","Exit"};
const struct CardInfoSnapshot *CardInfoGet(int slot){return &snapshots[slot];}
const char *GetUILabel(unsigned int id){
    switch(id){
        case SYS_UI_LBL_INSTALL:return labels[0];
        case SYS_UI_LBL_FORMAT_MC:return labels[1];
        case SYS_UI_LBL_DUPLICATE_CARD:return labels[2];
        case SYS_UI_LBL_UINSTALL:return labels[3];
        case SYS_UI_LBL_USB_BACKUP:return labels[4];
        case SYS_UI_LBL_USB_RESTORE:return labels[5];
        case SYS_UI_LBL_EXIT:return labels[6];
    }assert(0);return NULL;
}
static void Xml(const char *s){while(*s){switch(*s){case '&':fputs("&amp;",svg);break;case '<':fputs("&lt;",svg);break;case '>':fputs("&gt;",svg);break;default:fputc(*s,svg);}s++;}}
int FontGetGlyphWidth(struct UIDrawGlobal*gs,wint_t c){assert(!FT_Load_Char(face,c,FT_LOAD_DEFAULT));return face->glyph->advance.x>>6;}
void FontPrintf(struct UIDrawGlobal*gs,short x,short y,short z,float scale,GS_RGBAQ colour,const char *s){
    int width=0;for(unsigned i=0;s[i];i++)width+=(int)(FontGetGlyphWidth(gs,(unsigned char)s[i])*scale);
    assert(x>=0 && y>=0 && x+width<=gs->width && y+16*scale<=gs->height);
    if(x==36)assert(x+width<=360);
    if(x>=418 && y<gs->height-50)assert(x+width<=598);
    textCount++;
    int r=colour.r*2,g=colour.g*2,b=colour.b*2;
    fprintf(svg,"<text x='%d' y='%.2f' font-family='Kimberley' font-size='%.2f' fill='rgb(%d,%d,%d)'>",x,y+16*scale,16*scale,r>255?255:r,g>255?255:g,b>255?255:b);Xml(s);fputs("</text>\n",svg);
}
void DrawSprite(struct UIDrawGlobal*gs,short x,short y,short xx,short yy,short z,GS_RGBAQ c){
    assert(x>=0 && y>=0 && xx<=gs->width && yy<=gs->height && xx>x && yy>y);
    if(x==20 && xx==25)highlightCount++;
    fprintf(svg,"<rect x='%d' y='%d' width='%d' height='%d' fill='rgb(%d,%d,%d)'/>\n",x,y,xx-x,yy-y,c.r,c.g,c.b);
}
void DrawLine(struct UIDrawGlobal*gs,short x,short y,short xx,short yy,short z,GS_RGBAQ c){fprintf(svg,"<path d='M %d %d L %d %d' stroke='rgb(%d,%d,%d)'/>\n",x,y,xx,yy,c.r,c.g,c.b);}
void DrawSpriteTextured(struct UIDrawGlobal*gs,GS_IMAGE*bg,short x,short y,short u,short v,short xx,short yy,short uu,short vv,short z,GS_RGBAQ c){
    assert(u>=0 && v>=0 && uu<=bg->width && vv<=bg->height);
    fprintf(svg,"<svg x='%d' y='%d' width='%d' height='%d' viewBox='%d %d %d %d' preserveAspectRatio='none'><image width='640' height='448' href='background.png'/></svg>\n",x,y,xx-x,yy-y,u,v,uu-u,vv-v);
}
void DrawButtonLegend(struct UIDrawGlobal*gs,struct ClutImage*pad,unsigned char button,short x,short y,short z){
    assert(button==BUTTON_TYPE_CROSS || button==BUTTON_TYPE_CIRCLE);legendCount++;
    fprintf(svg,"<text x='%d' y='%d' fill='white' font-family='sans-serif' font-size='16'>%s</text>\n",x,y+17,button==BUTTON_TYPE_CROSS?"X":"O");
}
#include "../installer/main_menu_draw.c"
static void Render(const char *folder,const char *name,int height,int selected){
    char path[1024];struct UIDrawGlobal gs={640,height};GS_IMAGE bg={640,448};struct ClutImage pad={0};
    struct UIMenu menu={.items=MainMenuItems};
    snprintf(path,sizeof(path),"%s/%s.svg",folder,name);svg=fopen(path,"w");assert(svg);
    fprintf(svg,"<svg xmlns='http://www.w3.org/2000/svg' width='640' height='%d'>\n",height);
    for(int i=0;MainMenuItems[i].type!=MITEM_TERMINATOR;i++)if(MainMenuItems[i].type==MITEM_STRING)
        MainMenuItems[i].string.buffer=MainMenuItems[i].id==MAIN_MENU_ID_VERSION?"v0.4.5":"Create a new numbered FAT32/exFAT USB backup. Never format USB.";
    textCount=legendCount=highlightCount=0;
    DrawUltimateMenu(&gs,&bg,&pad,&menu,selected);
    fputs("</svg>",svg);assert(!fclose(svg));
    assert(legendCount==2 && highlightCount==1 && textCount>=15);
}
int main(int argc,char **argv){
    assert(argc==3 && !FT_Init_FreeType(&library) && !FT_New_Face(library,argv[2],0,&face));
    assert(!FT_Set_Pixel_Sizes(face,16,16));
    snapshots[0]=(struct CardInfoSnapshot){CARDINFO_READY,1,1,1,0,8192,430};
    snapshots[1]=(struct CardInfoSnapshot){CARDINFO_READY,1,1,0,0,16384,12000};
    Render(argv[1],"menu-8-and-16",448,3);
    snapshots[0].capacityKB=128*1024;snapshots[0].freeKB=128*1024-7000;
    snapshots[1].state=CARDINFO_ABSENT;
    Render(argv[1],"menu-128-and-empty-PAL",512,15);
    snapshots[0].formatted=0;snapshots[1].state=CARDINFO_SLOW;
    Render(argv[1],"menu-unformatted-and-slow",448,9);
    puts("PASS: actual native menu renderer; 3 layouts, 8/16/128MB labels, absent/unformatted/slow cards, text bounds, selection and no L1/R1 hints.");
    FT_Done_Face(face);FT_Done_FreeType(library);return 0;
}
