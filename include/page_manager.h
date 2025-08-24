#ifndef _PAGE_MANAGER_H
#define _PAGE_MANAGER_H
#include "ui.h"

#define X_GAP 5
#define Y_GAP 5

/* 显示信息窗口 */
#define WIDTH  600
#define HEIGHT 300

typedef struct PageAction {
    char *name;
    void (*Run)(void *pParams);
    struct PageAction *ptnext;
}PageAction, *PPageAction;

void PageRegister(PPageAction ptPageAction);
PPageAction Page(char *name);
void PageSystemRegister(void);
void scroll_display(MessageBox *pMessageBox) ;
/*PButton GetButtonByInputEvent(PInputEvent ptInputEvent);
PButton GetButtonByName(char *name);
int isTouchPointRegion(int iX, int iY, PRegion ptRegion);
void GenerateButtons(void);
int MainPageOnPressed(struct Button *ptButton, PDispBuff ptDispBuff, PInputEvent ptInputEvent);
int GetFontSizeForAllButton(void);
*/
#endif