#pragma once

#include <stdint.h>
#include "sealedkey.h"
#include "file.h"

typedef struct {
	uint64_t magic; // =PS5PARAM
	uint32_t version; // =0
	uint32_t sfo_size;
	uint32_t header_size; // =20
	uint8_t sfo[0x8000 - 20];
} PS5Param;

typedef enum {
	PS4 = 0,
	PS5_1 = 1,
	PS5_2 = 2
} SaveDataType;

typedef struct {
	char image_path[MAX_PATH_LEN];
	SaveDataType type;
	uint32_t key_ver;
	SealedKey sk;
	PS5Param pp;
} SaveData;

const char *savedata_maxver_get_str(void);
int savedata_maxver_init(void);
int savedata_mount(SaveData *sd, const char *image_path, const char *mount_path);
int savedata_commit(SaveData *sd, const char *mount_path);
int savedata_umount(const char *mount_path);
int savedata_create(const char *image_path, uint32_t blocks);
int savedata_ppr_create(const char *image_path, uint32_t savedata_blocks, uint32_t system_blocks);

