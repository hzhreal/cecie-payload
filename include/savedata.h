#pragma once

#include <stdint.h>

const char *savedata_maxver_get_str(void);
int savedata_maxver_init(void);
int savedata_mount(const char *folderpath, const char *savename, const char *mountpath);
int savedata_umount(const char *mountpath);
int savedata_create(const char *folderpath, const char *savename, unsigned int blocks);
#ifdef PS5
int savedata_ppr_create(const char *folderpath, const char *savename, unsigned int blocks);
#endif

