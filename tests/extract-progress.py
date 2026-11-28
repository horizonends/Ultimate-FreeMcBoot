"""Mechanically include the ACTUAL UI progress function in the host test."""
from pathlib import Path
repo=Path(__file__).resolve().parents[1]
text=(repo/'installer/menu.c').read_text()
start=text.index('void DrawFileCopyProgressScreen(float PercentageComplete)')
end=text.index('\nvoid DrawMemoryCardDumpingProgressScreen',start)
(repo/'tests/progress_actual.inc').write_text(text[start:end]+'\n')
graphics=(repo/'installer/graphics.c').read_text()
start=graphics.index('snprintf(CharBuffer, sizeof(CharBuffer), "%u%%"')
end=graphics.index(';',start)+1
number='static unsigned int RenderProgressNumber(float percentage) { char CharBuffer[12]; '+graphics[start:end]+' return strtoul(CharBuffer,NULL,10); }\n'
(repo/'tests/progress_number_actual.inc').write_text(number)
ui=(repo/'installer/UI.c').read_text()
start=ui.index('int ShowMessageBox(int Option1Label')
end=ui.index('\nvoid DisplayWarningMessage',start)
(repo/'tests/prompt_actual.inc').write_text(ui[start:end]+'\n')
