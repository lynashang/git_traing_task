#ifndef _CONFIG_
#define _CONFIG_

#define ITEMCFG_MAX_NUM 30
#define CFG_FILE "/etc/test_gui/gui.conf"

typedef struct ItemCfg {
    int index;
    char name[100];
    int bCanBeTouch;
    char command[100];
}ItemCfg, *PItemCfg;

int GetItemCfgCount(void);
PItemCfg GetItemCfgByIndex(int index);
PItemCfg GetItemCfgByName(char *name);
int ParseConfigFile(void);

#endif