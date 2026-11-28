int ShowMessageBox(int Option1Label, int Option2Label, int Option3Label, int Option4Label, const char *message, int title)
{
    short int numButtons, defaultButton=0;

    UISetLabel(&MessageBoxMenu, MBOX_SCREEN_ID_TITLE, title);
    UISetString(&MessageBoxMenu, MBOX_SCREEN_ID_MESSAGE, message);

    UISetLabel(&MessageBoxMenu, MBOX_SCREEN_ID_BTN1, Option1Label);
    UISetVisible(&MessageBoxMenu, MBOX_SCREEN_ID_BTN1, Option1Label != -1);
    UISetLabel(&MessageBoxMenu, MBOX_SCREEN_ID_BTN2, Option2Label);
    UISetVisible(&MessageBoxMenu, MBOX_SCREEN_ID_BTN2, Option2Label != -1);
    UISetLabel(&MessageBoxMenu, MBOX_SCREEN_ID_BTN3, Option3Label);
    UISetVisible(&MessageBoxMenu, MBOX_SCREEN_ID_BTN3, Option3Label != -1);
    UISetLabel(&MessageBoxMenu, MBOX_SCREEN_ID_BTN4, Option4Label);
    UISetVisible(&MessageBoxMenu, MBOX_SCREEN_ID_BTN4, Option4Label != -1);

    numButtons = 0;
    if (Option1Label != -1)
        numButtons++;
    if (Option2Label != -1)
        numButtons++;
    if (Option3Label != -1)
        numButtons++;
    if (Option4Label != -1)
        numButtons++;

    if (numButtons > 0) {
        MessageBoxMenu.hints[0].button = BUTTON_TYPE_SYS_SELECT;
        if (numButtons == 1) {
            MessageBoxMenu.hints[1].button = -1;
        } else {
            MessageBoxMenu.hints[1].button = BUTTON_TYPE_SYS_CANCEL;
            /* Multi-choice dialogs: Circle goes back to the previous step, not "cancel install". */
            MessageBoxMenu.hints[1].label = (numButtons >= 3) ? SYS_UI_LBL_BACK : SYS_UI_LBL_CANCEL;
        }

        /* Preserve return values/order, but highlight Yes in every Yes/No prompt. */
        if(Option1Label==SYS_UI_LBL_YES)defaultButton=MBOX_SCREEN_ID_BTN1;
        else if(Option2Label==SYS_UI_LBL_YES)defaultButton=MBOX_SCREEN_ID_BTN2;
        else if(Option3Label==SYS_UI_LBL_YES)defaultButton=MBOX_SCREEN_ID_BTN3;
        else if(Option4Label==SYS_UI_LBL_YES)defaultButton=MBOX_SCREEN_ID_BTN4;
        /* A held confirm from the previous screen must not answer this warning. */
        do {
            UIDrawMenu(&MessageBoxMenu,0,UI_OFFSET_X,UI_OFFSET_Y,-1);
            SyncFlipFB(&UIDrawGlobal);
        } while(ReadCombinedPadStatus_raw()!=0);
        ReadCombinedPadStatus();
        switch (UIExecMenu(&MessageBoxMenu, defaultButton, NULL, NULL)) {
            case MBOX_SCREEN_ID_BTN1:
                return 1;
            case MBOX_SCREEN_ID_BTN2:
                return 2;
            case MBOX_SCREEN_ID_BTN3:
                return 3;
            case MBOX_SCREEN_ID_BTN4:
                return 4;
            default:
                return 0;
        }
    } else {
        MessageBoxMenu.hints[0].button = -1;
        MessageBoxMenu.hints[1].button = -1;
        UIDrawMenu(&MessageBoxMenu, 0, UI_OFFSET_X, UI_OFFSET_Y, -1);
        SyncFlipFB(&UIDrawGlobal);
    }
}

