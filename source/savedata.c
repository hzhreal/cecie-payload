#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <inttypes.h>

#include "../include/file.h"
#include "../include/sealedkey.h"
#include "../include/savedata.h"

#define DEFAULT_BLOCKSIZE_PS4 0x8000
#define DEFAULT_BLOCKSIZE_PS5 0x10000
#define MIN_BLOCKS_PS4 32
#define MIN_BLOCKS_PS5 20

typedef struct {
	uint32_t block_size;
	uint8_t reserved;
	uint8_t flag; // gets passed to pfs_format struct
} SceFsCreatePfsSaveDataOpt;

typedef struct {
	bool read_only;
	char *budget_id;
} SceFsMountSaveDataOpt;

typedef struct {
	uint8_t dummy;
} SceFsUmountSaveDataOpt;

#ifdef PS5
typedef struct {
	// ( (flag & 0x7F) != 0 ) | ( (flag >> 7) << 19 ) gets passed as flags to nmount
	// for example if flags = 0x80, then 1 << 19 gets passed
	uint8_t flag;
	char *budget_id;
} SceFsTransactionSaveDataMountOpt;

typedef struct {
	uint32_t block_size;
	uint8_t reserved;
	uint8_t flag; // gets passed to pfs_format struct
} SceFsCreatePprPfsSaveDataOpt;
#endif

int sceFsUfsAllocateSaveData(int fd, uint64_t image_size, uint64_t image_flags, int ext);
int sceFsInitCreatePfsSaveDataOpt(SceFsCreatePfsSaveDataOpt *opt);
// unk gets passed in PFS_IOCTL_FORMAT struct rounded up to a multiple of the blocksize
int sceFsCreatePfsSaveDataImage(SceFsCreatePfsSaveDataOpt *opt, const char *volume_path, int unk, uint64_t volume_size, uint8_t dec_sealedkey[32]);
int sceFsInitMountSaveDataOpt(SceFsMountSaveDataOpt *opt);
int sceFsMountSaveData(SceFsMountSaveDataOpt *opt, const char *volume_path, const char *mount_path, uint8_t dec_sealedkey[32]);
int sceFsInitUmountSaveDataOpt(SceFsUmountSaveDataOpt *opt);
// if flag, then 1 << 19 gets passed to second arg of unmount
int sceFsUmountSaveData(SceFsUmountSaveDataOpt *opt, const char *mount_path, int lvd_handle, bool flag);

#ifdef PS5
// flag_seed is 0 or -1, sets opt->flags to 0, 0x80 respectively
int sceFsTransactionSaveDataInitMountOpt(SceFsTransactionSaveDataMountOpt *opt, int flag_seed);
int sceFsTransactionPprSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *volume_path, const char *mount_path);
int sceFsInitCreatePprPfsSaveDataOpt(SceFsCreatePprPfsSaveDataOpt *opt);
// unk gets passed in PFS_IOCTL_FORMAT_SD_FSV2 struct rounded up to a multiple of the blocksize
int sceFsCreatePprPfsSaveDataImage(SceFsCreatePprPfsSaveDataOpt *opt, const char *volume_path, int unk, uint64_t volume_size);
int sceFsSaveDataGetImageType(const char *path);
#else
static int sceFsSaveDataGetImageType(const char *path)
{
	int fd = open(path, O_RDONLY);
	if (fd == -1)
		return -1;

	uint64_t format_version = 0;
	uint32_t block_size = 0;
	if ( pread(fd, &format_version, sizeof(format_version), 0) != sizeof(format_version) ) {
		close(fd);
		return -3;
	}
	if ( pread(fd, &block_size, sizeof(block_size), 0x20) != sizeof(block_size) ) {
		close(fd);
		return -4;
	}
	close(fd);

	if (format_version != 1 || block_size != DEFAULT_BLOCKSIZE_PS4)
		return -5;
	return 0;
}
#endif

typedef enum {
	PS4 = 0,
	PS5_1 = 1,
	PS5_2 = 2
} SaveDataType;

typedef struct {
	char volume_path[MAX_PATH_LEN];
	SaveDataType type;
	uint32_t key_ver;
	SealedKey sk;
} SaveData;

typedef struct {
	uint16_t sk_ps4;
	uint32_t sd_ps4;
	uint32_t sd_ps5;
	uint16_t sk_ps5;
} MaxVersion;

static MaxVersion maxver = {
	.sk_ps4 = UINT16_MAX, .sd_ps4 = UINT32_MAX,
	.sk_ps5 = UINT16_MAX, .sd_ps5 = UINT32_MAX
};
static char maxver_str[64] = "0 0 0 0";

static inline const MaxVersion *maxver_get(void)
{
	return &maxver;
}

const char *savedata_maxver_get_str(void)
{
	return maxver_str;
}

static int savedata_init(const char *path, SaveData *sd)
{
	struct stat s;
	int fd;

	// ps4 or ps5?
	int type = sceFsSaveDataGetImageType(path);
	uint32_t block_size;
	uint32_t max_sd_key_ver;
	switch (type) {
		case PS4:
			sd->type = PS4;
			block_size = DEFAULT_BLOCKSIZE_PS4;
			max_sd_key_ver = maxver_get()->sd_ps4;
			break;
		case PS5_1:
			sd->type = PS5_1;
			block_size = DEFAULT_BLOCKSIZE_PS5;
			max_sd_key_ver = maxver_get()->sd_ps5;
			break;
		case PS5_2:
			sd->type = PS5_2;
			block_size = DEFAULT_BLOCKSIZE_PS5;
			max_sd_key_ver = maxver_get()->sd_ps5;
			break;
		default:
			return -1;
	}

	// does volume exist and is the size valid?
	if ( stat(path, &s) != 0 || S_ISDIR(s.st_mode) )
		return -2;
	if (s.st_size % block_size != 0)
		return -3;

	// read volume key ver
	fd = open(path, O_RDONLY);
	if (fd == -1)
		return -4;
	uint32_t sd_key_ver;
	if ( pread(fd, &sd_key_ver, sizeof(sd_key_ver), 0x36C) != sizeof(sd_key_ver) ) {
		close(fd);
		return -5;
	}
	close(fd);

	// can we decrypt?
	if (sd_key_ver > max_sd_key_ver)
		return -6;
	strncpy(sd->volume_path, path, strlen(path));
	sd->key_ver = sd_key_ver;

	// how do we read sealed key?
	char *sk_path;
	off_t sk_off;
	uint16_t max_sk_ver;
	switch (sd->type) {
		case PS4: {
			char volume_key_path[MAX_PATH_LEN];
			snprintf(volume_key_path, sizeof(volume_key_path), "%s.bin", path);
			if ( stat(volume_key_path, &s) != 0 || S_ISDIR(s.st_mode) )
				return -7;
			if (s.st_size != sizeof(sd->sk.enc))
				return -8;

			sk_path = volume_key_path;
			sk_off = 0;
			max_sk_ver = maxver_get()->sk_ps4;

			break;
		}
		case PS5_1:
		case PS5_2:
			sk_path = sd->volume_path;
			sk_off = 0x800;
			max_sk_ver = maxver_get()->sk_ps5;

			break;
	}

	// read sealed key
	fd = open(sk_path, O_RDONLY);
	if (fd == -1)
		return -9;
	if ( pread(fd, sd->sk.enc, sizeof(sd->sk.enc), sk_off) != sizeof(sd->sk.enc) ) {
		close(fd);
		return -10;
	}
	close(fd);

	// can we decrypt?
	if (sealedkey_get_version(&sd->sk) > max_sk_ver)
		return -11;

	if (sd->type == PS4)
		if ( sealedkey_decrypt(&sd->sk) != 0 )
			return -12;

	return 0;
}

#define TEMPFILE_DIRNAME "/data/"
#define TEMPFILE_PS4_BASENAME "CECIE_TEMP_PS4SAVE"
#define TEMPFILE_PS5_BASENAME "CECIE_TEMP_PS5SAVE"
#define TEMPFILE_PS4 TEMPFILE_DIRNAME TEMPFILE_PS4_BASENAME
#define TEMPFILE_PS5 TEMPFILE_DIRNAME TEMPFILE_PS5_BASENAME
int savedata_maxver_init(void)
{
	int ret = 0;
	SaveData sd = {0};

	if ( savedata_create(TEMPFILE_DIRNAME, TEMPFILE_PS4_BASENAME, MIN_BLOCKS_PS4) != 0 ) {
		ret = -2;
		goto exit;
	}
	if ( savedata_init(TEMPFILE_PS4, &sd) != 0 ) {
		ret = -3;
		goto exit;
	}
	maxver.sk_ps4 = sealedkey_get_version(&sd.sk);
	maxver.sd_ps4 = sd.key_ver;
	printf("Generated PS4 save: type=%d, sk_ver=%" PRIu16 ", sd_ver=%" PRIu32 "\n", sd.type, maxver.sk_ps4, maxver.sd_ps4);

#ifdef PS5
	if ( savedata_ppr_create(TEMPFILE_DIRNAME, TEMPFILE_PS5_BASENAME, MIN_BLOCKS_PS5) != 0 ) {
		ret = -4;
		goto exit;
	}
	if ( savedata_init(TEMPFILE_PS5, &sd) != 0 ) {
		ret = -5;
		goto exit;
	}
	maxver.sk_ps5 = sealedkey_get_version(&sd.sk);
	maxver.sd_ps5 = sd.key_ver;
	printf("Generated PS5 save: type=%d, sk_ver=%" PRIu16 ", sd_ver=%" PRIu32 "\n", sd.type, maxver.sk_ps5, maxver.sd_ps5);
#endif

	snprintf(
		maxver_str, sizeof(maxver_str),
		"%" PRIu16 " " "%" PRIu32 " " "%" PRIu16 " " "%" PRIu32,
		maxver.sk_ps4, maxver.sd_ps4, maxver.sk_ps5, maxver.sd_ps5
	);

exit:
	unlink(TEMPFILE_PS4);
	unlink(TEMPFILE_PS4 ".bin");
#ifdef PS5
	unlink(TEMPFILE_PS5);
#endif
	return ret;
}

int savedata_mount(const char *folderpath, const char *savename, const char *mountpath)
{
	SaveData sd = {0};
	char volume_path[MAX_PATH_LEN];

	snprintf(volume_path, sizeof(volume_path), "%s/%s", folderpath, savename);
	int ret = savedata_init(volume_path, &sd);
	if (ret != 0)
		return ret;

	uint8_t *mount_key;

	switch (sd.type) {
		case PS4:
			mount_key = sd.sk.dec;
			break;
		case PS5_1:
		case PS5_2:
			mount_key = (uint8_t *)-2;
			break;
	}

	SceFsMountSaveDataOpt opt;
	sceFsInitMountSaveDataOpt(&opt);
	opt.budget_id = "system";
	if ( sceFsMountSaveData(&opt, volume_path, mountpath, mount_key) < 0 )
		return -13;

	return 0;
}

int savedata_umount(const char *mountpath)
{
	SceFsUmountSaveDataOpt opt;
	sceFsInitUmountSaveDataOpt(&opt);
	if ( sceFsUmountSaveData(&opt, mountpath, 0, false) < 0 )
		return -1;
	return 0;
}

int savedata_create(const char *folderpath, const char *savename, unsigned int blocks)
{
	char volume_path[MAX_PATH_LEN];
	char volume_key_path[MAX_PATH_LEN];
	SceFsCreatePfsSaveDataOpt opt;
	SealedKey sk = {0};
	int fd;

	if ( sealedkey_generate(&sk) != 0 )
		return -1;
	if ( sealedkey_decrypt(&sk) != 0 )
		return -2;

	snprintf(volume_path, sizeof(volume_path), "%s/%s", folderpath, savename);
	fd = open(volume_path, O_CREAT | O_TRUNC | O_WRONLY, 0777);
	if (fd == -1)
		return -3;
	uint64_t volume_size = blocks * DEFAULT_BLOCKSIZE_PS4;
	if ( sceFsUfsAllocateSaveData(fd, volume_size, 0, 0) < 0 ) {
		close(fd);
		return -4;
	}
	close(fd);

	snprintf(volume_key_path, sizeof(volume_key_path), "%s.bin", volume_path);
	fd = open(volume_key_path, O_CREAT | O_TRUNC | O_WRONLY, 0777);
	if (fd == -1)
		return -5;
	if ( write(fd, sk.enc, sizeof(sk.enc)) != sizeof(sk.enc) ) {
		close(fd);
		return -6;
	}
	close(fd);

	if ( sceFsInitCreatePfsSaveDataOpt(&opt) < 0 ) {
		return -7;
	}
	if ( sceFsCreatePfsSaveDataImage(&opt, volume_path, 0, volume_size, sk.dec) < 0 )
		return -8;

	return 0;
}

#ifdef PS5
int savedata_ppr_create(const char *folderpath, const char *savename, unsigned int blocks)
{
	char volume_path[MAX_PATH_LEN];
	SceFsCreatePprPfsSaveDataOpt opt;
	int fd;

	snprintf(volume_path, sizeof(volume_path), "%s/%s", folderpath, savename);

	fd = open(volume_path, O_CREAT | O_TRUNC | O_WRONLY, 0777);
	if (fd == -1)
		return -1;
	uint64_t volume_size = blocks * DEFAULT_BLOCKSIZE_PS5;
	if ( sceFsUfsAllocateSaveData(fd, volume_size, 0, 0) < 0 ) {
		close(fd);
		return -2;
	}
	close(fd);

	if ( sceFsInitCreatePprPfsSaveDataOpt(&opt) < 0 ) {
		return -3;
	}
	if ( sceFsCreatePprPfsSaveDataImage(&opt, volume_path, 0, volume_size) < 0 )
		return -4;

	return 0;
}
#endif

