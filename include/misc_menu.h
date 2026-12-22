#ifndef GUARD_MISC_MENU_H
#define GUARD_MISC_MENU_H

extern bool8 (*gMenuCallback2)(void);

void ShowReturnToFieldMiscMenu(void);
void Task_ShowMiscMenu(u8 taskId);
void ShowMiscMenu(void);
void HideMiscMenu(void);
void HideMiscMenuPC(void);
void HideMiscMenuAutoRun(void);
void HideMiscMenuFollowers(void);
void HideMiscMenuTimeChanger(void);
void HideMiscMenuInfiniteRepel(void);
void HideMiscMenuPokeVial(void);
void HideMiscMenuPokeVial2(void);
void HideMiscMenuNoWildMons(void);
void HideMiscMenuCurrentVersion(void);
void AppendToMiscList(u8 *list, u8 *pos, u8 newEntry);

#endif // GUARD_MISC_MENU_H
