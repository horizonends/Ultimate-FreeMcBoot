/* Native GS artwork with live text, not images baked with an assumed card size. */
#include <stdio.h>
#include <string.h>
#include <wchar.h>
#ifndef MAINMENU_HOST_TEST
#include <libgs.h>
#include <libpad.h>
#include "main.h"
#include "graphics.h"
#include "font.h"
#include "UI.h"
#endif
#include "card_info.h"
#include "main_menu_draw.h"

extern unsigned short int SelectButton, CancelButton;

static void FittedText(struct UIDrawGlobal *gs,int x,int y,int width,float scale,
                       GS_RGBAQ colour,const char *text)
{
    unsigned int i;int pixels=0;
    if(!text)return;
    for(i=0;text[i];i++)pixels+=FontGetGlyphWidth(gs,(unsigned char)text[i]);
    if(pixels && pixels*scale>width)scale=(float)width/pixels;
    FontPrintf(gs,x,y,0,scale,colour,text);
}

static void CardPicture(struct UIDrawGlobal *gs,int slot,int y)
{
    const struct CardInfoSnapshot *card=CardInfoGet(slot);
    const int x=400,w=216,h=126;
    char line[80];
    GS_RGBAQ shell=GS_SETREG_RGBAQ(0x14,0x16,0x1a,0x80,0);
    GS_RGBAQ edge=GS_SETREG_RGBAQ(0x38,0x45,0x53,0x80,0);
    GS_RGBAQ accent=GS_SETREG_RGBAQ(0x40,0x75,0x80,0x80,0);
    /* Stepped shoulders, inset label and bottom connector form a PS2-style card. */
    DrawSprite(gs,x+8,y,x+w-8,y+h,2,edge);
    DrawSprite(gs,x,y+8,x+w,y+h-8,2,edge);
    DrawSprite(gs,x+10,y+2,x+w-10,y+h-2,1,shell);
    DrawSprite(gs,x+2,y+10,x+w-2,y+h-10,1,shell);
    DrawSprite(gs,x+18,y+44,x+w-18,y+h-12,1,GS_BLACK);
    DrawSprite(gs,x+54,y+h,x+w-54,y+h+7,2,GS_GREY);
    DrawLine(gs,x+18,y+41,x+w-18,y+41,0,edge);
    FittedText(gs,x+18,y+8,w-36,0.90f,GS_WHITE_FONT,"PS2 MEMORY CARD");
    if(card->state==CARDINFO_READY && card->capacityKB)
        snprintf(line,sizeof(line),"%uMB  -  SLOT %d",card->capacityKB/1024,slot+1);
    else snprintf(line,sizeof(line),"SLOT %d",slot+1);
    FittedText(gs,x+18,y+25,w-36,1.0f,accent,line);
    if(card->state==CARDINFO_ABSENT){
        FittedText(gs,x+22,y+63,w-44,0.90f,GS_WHITE_FONT,"No PS2 card detected");return;
    }
    if(card->state==CARDINFO_CHECKING || card->state==CARDINFO_SLOW || card->state==CARDINFO_UNAVAILABLE){
        const char *status=card->state==CARDINFO_SLOW?"Card check is slow":
            card->state==CARDINFO_UNAVAILABLE?"Details unavailable":"Checking card...";
        FittedText(gs,x+22,y+62,w-44,0.90f,GS_WHITE_FONT,status);
        FittedText(gs,x+22,y+84,w-44,0.80f,GS_WHITE_FONT,"Menu remains available");return;
    }
    if(!card->formatted){
        FittedText(gs,x+22,y+63,w-44,0.90f,GS_WHITE_FONT,"Unformatted card");return;
    }
    if(card->capacityKB && card->freeKB<=card->capacityKB)
        snprintf(line,sizeof(line),"Used: %u KB",card->capacityKB-card->freeKB);
    else snprintf(line,sizeof(line),"Used: unavailable");
    FittedText(gs,x+22,y+50,w-44,0.85f,GS_WHITE_FONT,line);
    snprintf(line,sizeof(line),"Free: %u KB",card->freeKB);
    FittedText(gs,x+22,y+67,w-44,0.85f,GS_WHITE_FONT,line);
    FittedText(gs,x+22,y+85,w-44,0.80f,GS_WHITE_FONT,card->loader?"FMCB loader: found":"FMCB loader: not found");
    FittedText(gs,x+22,y+102,w-44,0.80f,GS_WHITE_FONT,card->config?"FMCB config: found":"FMCB config: not found");
}

void DrawUltimateMenu(struct UIDrawGlobal *gs,GS_IMAGE *background,
                     struct ClutImage *pad,struct UIMenu *menu,int selection)
{
    int i,row=0,stringRow=0,offset=(gs->height-448)/2;
    struct UIMenuItem *item;
    const char *description=NULL,*version=NULL;
    const GS_RGBAQ white=GS_SETREG_RGBAQ(0x80,0x80,0x80,0x80,0);
    DrawSprite(gs,0,0,gs->width,gs->height,9,GS_BLACK);
    /* Text-free part of the original blue background fills the body.
       Its original title/URL strip is displayed separately, unchanged. */
    DrawSpriteTextured(gs,background,0,0,0,280,gs->width,gs->height,
                       background->width,background->height,8,white);
    DrawSpriteTextured(gs,background,0,offset+12,0,180,gs->width,offset+104,
                       background->width,272,7,white);
    for(i=0;menu->items[i].type!=MITEM_TERMINATOR;i++){
        item=&menu->items[i];
        if(item->type==MITEM_BUTTON && !(item->flags&MITEM_FLAG_HIDDEN)){
            const char *label=GetUILabel(item->label.id);
            int y=offset+124+row*34;
            int selected=i==selection;
            DrawSprite(gs,20,y,376,y+28,2,selected?GS_LGREY:GS_GREY);
            if(selected){
                DrawSprite(gs,20,y,25,y+28,1,GS_BLUE);
                DrawLine(gs,20,y,376,y,1,GS_WHITE);
                DrawLine(gs,20,y+28,376,y+28,1,GS_WHITE);
            }
            FittedText(gs,36,y+6,324,1.0f,selected?GS_YELLOW_FONT:GS_WHITE_FONT,label);
            row++;
        }else if(item->type==MITEM_STRING){
            if(stringRow++==0)description=item->string.buffer;
            else version=item->string.buffer;
        }
    }
    CardPicture(gs,0,offset+116);
    CardPicture(gs,1,offset+256);
    FittedText(gs,20,offset+398,596,0.90f,GS_WHITE_FONT,description);
    DrawButtonLegend(gs,pad,SelectButton==PAD_CIRCLE?BUTTON_TYPE_CIRCLE:BUTTON_TYPE_CROSS,20,offset+420,0);
    FittedText(gs,48,offset+422,120,0.90f,GS_WHITE_FONT,"Select");
    DrawButtonLegend(gs,pad,CancelButton==PAD_CIRCLE?BUTTON_TYPE_CIRCLE:BUTTON_TYPE_CROSS,132,offset+420,0);
    FittedText(gs,160,offset+422,120,0.90f,GS_WHITE_FONT,"Exit");
    FittedText(gs,548,offset+422,68,0.85f,GS_WHITE_FONT,version);
}
