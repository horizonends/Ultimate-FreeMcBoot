#include <assert.h>
#include <stdio.h>
#include "../installer/lang.h"
enum {MBOX_SCREEN_ID_TITLE=1,MBOX_SCREEN_ID_MESSAGE,MBOX_SCREEN_ID_BTN1,MBOX_SCREEN_ID_BTN2,MBOX_SCREEN_ID_BTN3,MBOX_SCREEN_ID_BTN4};
enum {BUTTON_TYPE_SYS_SELECT=1,BUTTON_TYPE_SYS_CANCEL=2};
#define UI_OFFSET_X 8
#define UI_OFFSET_Y 8
struct Menu {struct {int button,label;} hints[2];};
static struct Menu MessageBoxMenu;
static int UIDrawGlobal,selected,raw_calls,raw_held;
static void UISetLabel(struct Menu*m,int id,int label){}
static void UISetString(struct Menu*m,int id,const char*text){}
static void UISetVisible(struct Menu*m,int id,int value){}
static void UIDrawMenu(struct Menu*m,int a,int b,int c,int d){}
static void SyncFlipFB(int*g){}
static int ReadCombinedPadStatus_raw(void){raw_calls++;return raw_held-->0;}
static int ReadCombinedPadStatus(void){return 0;}
static int UIExecMenu(struct Menu*m,int item,void*c,void*d){selected=item;return item?item:MBOX_SCREEN_ID_BTN1;}
#include "prompt_actual.inc"
int main(void){
raw_held=3;assert(ShowMessageBox(SYS_UI_LBL_NO,SYS_UI_LBL_YES,-1,-1,"warning",SYS_UI_LBL_WARNING)==2);assert(selected==MBOX_SCREEN_ID_BTN2 && raw_calls==4);
assert(ShowMessageBox(SYS_UI_LBL_YES,SYS_UI_LBL_NO,-1,-1,"warning",SYS_UI_LBL_WARNING)==1);assert(selected==MBOX_SCREEN_ID_BTN1);
assert(ShowMessageBox(SYS_UI_LBL_SLOT1,SYS_UI_LBL_SLOT2,-1,-1,"slots",SYS_UI_LBL_CONFIRM)==1 && selected==0);
assert(ShowMessageBox(SYS_UI_LBL_OK,-1,-1,-1,"summary",SYS_UI_LBL_INFO)==1);
puts("PASS: actual prompt function defaults to Yes in both button orders; held buttons released; slot choice and summaries unchanged.");return 0;}
