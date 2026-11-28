"""Extract the actual menu navigation loop, not a reimplementation."""
from pathlib import Path
repo=Path(__file__).resolve().parents[1]
ui=(repo/'installer/UI.c').read_text()
start=ui.index('static short int UIGetSelectableItem(')
(repo/'tests/menu_actual.inc').write_text(ui[start:])
menu=(repo/'installer/menu.c').read_text()
callback=menu[menu.index('static int MainMenuUpdateCallback('):menu.index('\nvoid MainMenu(void)')]
assert 'GetCardInformation(' not in callback
assert 'mcSync(' not in callback and 'MCToolsGetMCInfo(' not in callback
assert 'CardInfoTick(' in callback
assert 'ExtraMenuItems' not in menu and 'MCMenuItems' not in menu
assert 'static struct UIMenu InstallMainMenu = {NULL, NULL,' in menu
assert 'MAIN_MENU_ID_CARD1_INFO,' not in menu[menu.index('static struct UIMenuItem MainMenuItems'):menu.index('static struct UIMenuItem ProgressScreenItems')]
enum=menu[menu.index('enum MAIN_MENU_ID {'):menu.index('\nenum PRG_SCREEN_ID')]
items=menu[menu.index('static struct UIMenuItem MainMenuItems[]'):menu.index('\nstatic struct UIMenuItem ProgressScreenItems')]
(repo/'tests/main_menu_data_actual.inc').write_text(enum+items)
assert 'RedrawLoadingScreen' not in menu and 'BootSplashTexture' not in menu
main=(repo/'installer/main.c').read_text()
assert 'FrameNum<150' not in main and 'RedrawLoadingScreen' not in main
assert menu.index('if (!CardInfoPause())') < menu.index('RunCardDuplicator();')
assert menu.index('if (!CardInfoPause())') < menu.index('McPort = option==MAIN_MENU_ID_BTN_EXIT')
rpc=(repo/'installer/mctools_rpc.c').read_text()
start=rpc.index('int MCToolsStartMCInfo(')
end=rpc.index('\nint MCToolsInitPageCache(',start)
(repo/'tests/card_info_rpc_actual.inc').write_text(rpc[start:end])
print('PASS: actual main callback has no synchronous card scan; writers gated; installer intro removed.')
