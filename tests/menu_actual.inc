static short int UIGetSelectableItem(struct UIMenu *menu, short int id)
{
    short int result;
    int i;

    result = -1;
    for (i = 0; menu->items[i].type != MITEM_TERMINATOR; i++) {
        if (menu->items[i].id == id) {
            if (menu->items[i].type > MITEM_LABEL && !(menu->items[i].flags & MITEM_FLAG_DISABLED) && !(menu->items[i].flags & MITEM_FLAG_HIDDEN) && !(menu->items[i].flags & MITEM_FLAG_READONLY))
                result = i;

            break;
        }
    }

    return result;
}

static short int UIGetNextSelectableItem(struct UIMenu *menu, short int index)
{
    short int result;
    int i;

    index = (index < 0) ? 0 : index + 1;
    result = -1;
    for (i = index; menu->items[i].type != MITEM_TERMINATOR; i++) {
        if (menu->items[i].type > MITEM_LABEL && !(menu->items[i].flags & MITEM_FLAG_DISABLED) && !(menu->items[i].flags & MITEM_FLAG_HIDDEN) && !(menu->items[i].flags & MITEM_FLAG_READONLY)) {
            result = i;
            break;
        }
    }

    return result;
}

static short int UIGetPrevSelectableItem(struct UIMenu *menu, short int index)
{
    short int result;
    int i;

    index = (index < 0) ? 0 : index - 1;
    result = -1;
    for (i = index; i >= 0; i--) {
        if (menu->items[i].type > MITEM_LABEL && !(menu->items[i].flags & MITEM_FLAG_DISABLED) && !(menu->items[i].flags & MITEM_FLAG_HIDDEN) && !(menu->items[i].flags & MITEM_FLAG_READONLY)) {
            result = i;
            break;
        }
    }

    return result;
}

static short int UIGetNextButtonItem(struct UIMenu *menu, short int index)
{
    short int result;
    int i;

    index = (index < 0) ? 0 : index + 1;
    result = -1;
    for (i = index; menu->items[i].type != MITEM_TERMINATOR; i++) {
        if (menu->items[i].type == MITEM_BUTTON && !(menu->items[i].flags & MITEM_FLAG_DISABLED) && !(menu->items[i].flags & MITEM_FLAG_HIDDEN)) {
            result = i;
            break;
        }
    }

    return result;
}

static short int UIGetPrevButtonItem(struct UIMenu *menu, short int index)
{
    short int result;
    int i;

    index = (index < 0) ? 0 : index - 1;
    result = -1;
    for (i = index; i >= 0; i--) {
        if (menu->items[i].type == MITEM_BUTTON && !(menu->items[i].flags & MITEM_FLAG_DISABLED) && !(menu->items[i].flags & MITEM_FLAG_HIDDEN)) {
            result = i;
            break;
        }
    }

    return result;
}

int UIExecMenu(struct UIMenu *FirstMenu, short int SelectedItem, struct UIMenu **CurrentMenu, int (*callback)(struct UIMenu *menu, unsigned short int frame, int selection, u32 padstatus))
{
    struct UIMenu *menu;
    int result;
    u32 PadStatus;
    struct UIMenuItem *item;
    short int selection, NextSel;
    unsigned short int frame;
    u32 PadRepeatStatus, PadRepeatStatusOld, PadStatusTemp;
    unsigned short int PadRepeatDelayTicks, PadRepeatRateTicks;

    PadStatus = 0;
    PadRepeatStatusOld = 0;
    PadRepeatDelayTicks = UI_PAD_REPEAT_START_DELAY;
    PadRepeatRateTicks = UI_PAD_REPEAT_DELAY;
    frame = 0;
    menu = FirstMenu;

    if ((selection = UIGetSelectableItem(menu, SelectedItem)) >= 0) { // If the item selected is specified, select it.
        item = &menu->items[selection];
    } else
        // Find first selectable option.
        item = ((selection = UIGetNextSelectableItem(menu, -1)) >= 0) ? &menu->items[selection] : NULL;

    if (callback != NULL) {
        if ((result = callback(menu, frame, selection, 0)) != 0)
            goto exit_menu;
    }

    while (1) {
        PadStatus = ReadCombinedPadStatus();

        // For the pad repeat delay effect.
        PadRepeatStatus = ReadCombinedPadStatus_raw();
        if (PadRepeatStatus == 0 || ((PadRepeatStatusOld != 0) && (PadRepeatStatus != PadRepeatStatusOld))) {
            PadRepeatDelayTicks = UI_PAD_REPEAT_START_DELAY;
            PadRepeatRateTicks = UI_PAD_REPEAT_DELAY;

            PadStatusTemp = PadRepeatStatus & ~PadRepeatStatusOld;
            PadRepeatStatusOld = PadRepeatStatus;
            PadRepeatStatus = PadStatusTemp;
        } else {
            if (PadRepeatDelayTicks == 0) {
                // Allow the pad presses to repeat, but only after the pad repeat delay expires.
                if (PadRepeatRateTicks == 0) {
                    PadRepeatRateTicks = UI_PAD_REPEAT_DELAY;
                } else {
                    PadStatusTemp = PadRepeatStatus & ~PadRepeatStatusOld;
                    PadRepeatStatusOld = PadRepeatStatus;
                    PadRepeatStatus = PadStatusTemp;
                }

                PadRepeatRateTicks--;
            } else {
                PadStatusTemp = PadRepeatStatus & ~PadRepeatStatusOld;
                PadRepeatStatusOld = PadRepeatStatus;
                PadRepeatStatus = PadStatusTemp;

                PadRepeatDelayTicks--;
            }
        }

        if (PadRepeatStatus & PAD_UP) {
            // Try to find the previous selectable option.
            if ((NextSel = UIGetPrevSelectableItem(menu, selection)) >= 0) {
                selection = NextSel;
                item = &menu->items[selection];
            }
        } else if (PadRepeatStatus & PAD_DOWN) {
            // Try to find the next selectable option.
            if ((NextSel = UIGetNextSelectableItem(menu, selection)) >= 0) {
                selection = NextSel;
                item = &menu->items[selection];
            }
        } else if (PadRepeatStatus & PAD_LEFT) {
            if (item != NULL && item->type == MITEM_BUTTON) {
                if ((NextSel = UIGetPrevButtonItem(menu, selection)) >= 0) {
                    selection = NextSel;
                    item = &menu->items[selection];
                }
            } else if (item != NULL && !(item->flags & MITEM_FLAG_READONLY) && !(item->flags & MITEM_FLAG_DISABLED)) {
                switch (item->type) {
                    case MITEM_VALUE:
                        if (item->value.value - 1 >= item->value.min)
                            item->value.value--;
                        else
                            item->value.value = item->value.max;
                        break;
                    case MITEM_TOGGLE:
                        item->value.value = !item->value.value;
                        break;
                    case MITEM_ENUM:
                        if (item->enumeration.selectedIndex > 0)
                            item->enumeration.selectedIndex--;
                        else
                            item->enumeration.selectedIndex = item->enumeration.count - 1;
                        break;
                }
            }
        } else if (PadRepeatStatus & PAD_RIGHT) {
            if (item != NULL && item->type == MITEM_BUTTON) {
                if ((NextSel = UIGetNextButtonItem(menu, selection)) >= 0) {
                    selection = NextSel;
                    item = &menu->items[selection];
                }
            } else if (item != NULL && !(item->flags & MITEM_FLAG_READONLY) && !(item->flags & MITEM_FLAG_DISABLED)) {
                switch (item->type) {
                    case MITEM_VALUE:
                        if (item->value.value + 1 <= item->value.max)
                            item->value.value++;
                        else
                            item->value.value = item->value.min;
                        break;
                    case MITEM_TOGGLE:
                        item->value.value = !item->value.value;
                        break;
                    case MITEM_ENUM:
                        if (item->enumeration.selectedIndex + 1 < item->enumeration.count)
                            item->enumeration.selectedIndex++;
                        else
                            item->enumeration.selectedIndex = 0;
                        break;
                }
            }
        }

        if (PadStatus & SelectButton) {
            if (item != NULL && !(item->flags & MITEM_FLAG_READONLY) && !(item->flags & MITEM_FLAG_DISABLED)) {
                switch (item->type) {
                    case MITEM_BUTTON:
                        result = item->id;
                        goto exit_menu;
                    case MITEM_TOGGLE:
                        item->value.value = !item->value.value;
                        break;
                }
            }
        } else if (PadStatus & CancelButton) {
            // User aborted.
            result = 1;
            break;
        }

        if (PadStatus & PAD_R1) {
            if (menu->next != NULL) {
                UITransition(menu, UIMT_RIGHT_OUT, selection);

                menu = menu->next;
                // Find first selectable option.
                item = ((selection = UIGetNextSelectableItem(menu, -1)) >= 0) ? &menu->items[selection] : NULL;

                UITransition(menu, UIMT_LEFT_IN, selection);
            }
        } else if (PadStatus & PAD_L1) {
            if (menu->prev != NULL) {
                UITransition(menu, UIMT_LEFT_OUT, selection);

                menu = menu->prev;
                // Find first selectable option.
                item = ((selection = UIGetNextSelectableItem(menu, -1)) >= 0) ? &menu->items[selection] : NULL;

                UITransition(menu, UIMT_RIGHT_IN, selection);
            }
        }

        UIDrawMenu(menu, frame, UI_OFFSET_X, UI_OFFSET_Y, selection);

        if (callback != NULL) {
            if ((result = callback(menu, frame, selection, PadStatus)) != 0)
                break;
        }

        SyncFlipFB(&UIDrawGlobal);
        frame++;
    }

exit_menu:
    if (CurrentMenu != NULL)
        *CurrentMenu = menu;

    return result;
}
