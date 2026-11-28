#ifndef ULTIMATE_MAIN_MENU_DRAW_H
#define ULTIMATE_MAIN_MENU_DRAW_H
struct UIDrawGlobal;
struct UIMenu;
struct ClutImage;
void DrawUltimateMenu(struct UIDrawGlobal *gs, GS_IMAGE *background,
                     struct ClutImage *pad, struct UIMenu *menu, int selection);
#endif
