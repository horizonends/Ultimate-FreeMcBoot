void DrawFileCopyProgressScreen(float PercentageComplete)
{
    int target = (int)(PercentageComplete * 100);
    int frame;
    if (target < 0) target = 0;
    if (target > 100) target = 100;
    while (CopyProgressDisplayed < target) {
        ++CopyProgressDisplayed;
        UISetValue(&ProgressScreen, PRG_SCREEN_ID_PROGRESS, CopyProgressDisplayed);
        /* Five PAL frames (~100 ms) make every individual number visible. */
        for (frame = 0; frame < 5; ++frame) {
            UIDrawMenu(&ProgressScreen, 0, 0, 0, -1);
            SyncFlipFB(&UIDrawGlobal);
        }
    }
}

