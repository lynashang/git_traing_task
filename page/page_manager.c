#include "page_manager.h"
#include "string.h"
#include "common.h"

static PPageAction g_ptPages  = NULL;

void PageRegister(PPageAction ptPageAction)
{
    ptPageAction->ptnext = g_ptPages;
    g_ptPages = ptPageAction;
}

PPageAction Page(char *name)
{
    PPageAction ptTmp = g_ptPages;
    while(ptTmp!= NULL){
        if(strcmp(ptTmp->name, name) == 0)
        {
            return ptTmp;
        }
        ptTmp = ptTmp->ptnext;
    }
    return NULL;
}

void PageSystemRegister(void)
{
    extern void MainPageRegister(void);
    MainPageRegister();
}