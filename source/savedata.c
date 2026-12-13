#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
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

int sceFsUfsAllocateSaveData(int fd, uint64_t image_size, uint64_t image_flags, int ext);
int sceFsInitCreatePfsSaveDataOpt(SceFsCreatePfsSaveDataOpt *opt);
// unk gets passed in PFS_IOCTL_FORMAT struct rounded up to a multiple of the blocksize
int sceFsCreatePfsSaveDataImage(SceFsCreatePfsSaveDataOpt *opt, const char *volume_path, int unk, uint64_t volume_size, uint8_t mount_key[32]);
int sceFsInitMountSaveDataOpt(SceFsMountSaveDataOpt *opt);
int sceFsMountSaveData(SceFsMountSaveDataOpt *opt, const char *volume_path, const char *mount_path, uint8_t mount_key[32]);
int sceFsInitUmountSaveDataOpt(SceFsUmountSaveDataOpt *opt);
// if flag, then 1 << 19 gets passed to second arg of unmount
int sceFsUmountSaveData(SceFsUmountSaveDataOpt *opt, const char *mount_path, int lvd_handle, bool flag);

#ifdef PS5
// flag_seed is 0 or -1, sets opt->flags to 0, 0x80 respectively
int sceFsTransactionSaveDataInitMountOpt(SceFsTransactionSaveDataMountOpt *opt, int flag_seed);
int sceFsTransactionSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *volume_path, const char *mount_path, uint8_t mount_key[32]);
int sceFsTransactionPprSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *volume_path, const char *mount_path);
int sceFsTransactionPprNoCowSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *volume_path, const char *mount_path);
int sceFsInitCreatePprPfsSaveDataOpt(SceFsCreatePprPfsSaveDataOpt *opt);
int sceFsTransactionSaveDataReadParam(const char *path, PS5Param *pp, uint32_t n);
int sceFsTransactionSaveDataWriteParam(const char *path, PS5Param *pp, uint32_t n);
// unk gets passed in PFS_IOCTL_FORMAT_SD_FSV2 struct rounded up to a multiple of the blocksize
int sceFsCreatePprPfsSaveDataImage(SceFsCreatePprPfsSaveDataOpt *opt, const char *volume_path, int unk, uint64_t volume_size);
int sceFsSaveDataGetImageType(const char *path);
#else
int sceFsTransactionSaveDataInitMountOpt(SceFsTransactionSaveDataMountOpt *opt, int flag_seed) {
	return 0;
}
int sceFsTransactionSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *volume_path, const char *mount_path, uint8_t mount_key[32])
{
	return 0;
}
int sceFsTransactionPprSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *volume_path, const char *mount_path)
{
	return 0;
}
int sceFsTransactionPprNoCowSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *volume_path, const char *mount_path)
{
	return 0;
}
int sceFsInitCreatePprPfsSaveDataOpt(SceFsCreatePprPfsSaveDataOpt *opt)
{
	return 0;
}
int sceFsTransactionSaveDataReadParam(const char *path, PS5Param *pp, uint32_t n)
{
	return 0;
}
int sceFsTransactionSaveDataWriteParam(const char *path, PS5Param *pp, uint32_t n) {
	return 0;
}
int sceFsCreatePprPfsSaveDataImage(SceFsCreatePprPfsSaveDataOpt *opt, const char *volume_path, int unk, uint64_t volume_size)
{
	return 0;
}
int sceFsSaveDataGetImageType(const char *path)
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
	off_t size = file_getsize(path);
	if (size < 0)
		return -1;
	if (size < 1024)
		return -2;
	int fd = open(path, O_RDONLY);
	if (fd == -1)
		return -3;
	uint64_t magic;
	if ( pread(fd, &magic, sizeof(magic), 0x8) != sizeof(magic) ) {
		close(fd);
		return -4;
	}
	uint32_t sd_key_ver;
	if ( pread(fd, &sd_key_ver, sizeof(sd_key_ver), 0x36C) != sizeof(sd_key_ver) ) {
		close(fd);
		return -5;
	}
	close(fd);

	if (magic != 0x01332A0B)
		return -6;

	int type = sceFsSaveDataGetImageType(path);
	uint32_t max_sd_key_ver;
	switch (type) {
		case PS4:
			sd->type = PS4;
			max_sd_key_ver = maxver_get()->sd_ps4;
			break;
		case PS5_1:
			sd->type = PS5_1;
			max_sd_key_ver = maxver_get()->sd_ps5;
			break;
		case PS5_2:
			sd->type = PS5_2;
			max_sd_key_ver = maxver_get()->sd_ps5;
			break;
		default:
			return -7;
	}

	if (sd_key_ver > max_sd_key_ver)
		return -8;

	strncpy(sd->volume_path, path, strlen(path));
	sd->key_ver = sd_key_ver;

	char *sk_path;
	off_t sk_off;
	uint16_t max_sk_ver;
	switch (sd->type) {
		case PS4: {
			char volume_key_path[MAX_PATH_LEN];
			snprintf(volume_key_path, sizeof(volume_key_path), "%s.bin", path);
			size = file_getsize(volume_key_path);
			if (size < 0)
				return -9;
			if (size != sizeof(sd->sk.enc))
				return -10;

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

	if ( readfile(sk_path, sd->sk.enc, sizeof(sd->sk.enc), sk_off) != sizeof(sd->sk.enc) )
		return -11;

	if (!sealedkey_is_valid_magic(&sd->sk))
		return -12;
	if (sealedkey_get_version(&sd->sk) > max_sk_ver)
		return -13;

	if (sd->type == PS4)
		if ( sealedkey_decrypt(&sd->sk) != 0 )
			return -14;

	if (sd->type == PS5_2) {
		if ( sceFsTransactionSaveDataReadParam(path, &sd->pp, sizeof(sd->pp)) < 0 )
			return -15;
		if (sd->pp.sfo_size > sizeof(sd->pp.sfo))
			return -16;
	}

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
#else
	maxver.sk_ps5 = 0;
	maxver.sd_ps5 = 0;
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

int savedata_mount(SaveData *sd, const char *folderpath, const char *savename, const char *mountpath)
{
	char volume_path[MAX_PATH_LEN];
	snprintf(volume_path, sizeof(volume_path), "%s/%s", folderpath, savename);

	int ret = savedata_init(volume_path, sd);
	if (ret != 0)
		return ret;

	uint8_t *mount_key;
	switch (sd->type) {
		case PS4:
			mount_key = sd->sk.dec;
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
		return -17;

	if (sd->type == PS5_2) {
		char sfo_path[MAX_PATH_LEN];
		snprintf(sfo_path, sizeof(sfo_path), "%s/sce_sys/param.sfo", mountpath);
		if ( writefile(sfo_path, sd->pp.sfo, sd->pp.sfo_size) != 0 ) {
			savedata_umount(mountpath);
			return -18;
		}
	}

	return 0;
}

int savedata_commit(SaveData *sd, const char *mountpath)
{
	if (sd->type == PS5_2) {
		char sfo_path[MAX_PATH_LEN];
		snprintf(sfo_path, sizeof(sfo_path), "%s/sce_sys/param.sfo", mountpath);

		ssize_t sfo_size = readfile(sfo_path, sd->pp.sfo, sizeof(sd->pp.sfo), 0);
		if (sfo_size < 0)
			return -1;

		sd->pp.magic = 0x4D41524150355350;
		sd->pp.version = 0;
		sd->pp.sfo_size = sfo_size;
		sd->pp.header_size = 14;
		if ( sceFsTransactionSaveDataWriteParam(sd->volume_path, &sd->pp, sizeof(sd->pp)) < 0 )
			return -2;
	}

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
	SealedKey sk = {0};
	if ( sealedkey_generate(&sk) != 0 )
		return -1;
	if ( sealedkey_decrypt(&sk) != 0 )
		return -2;

	char volume_path[MAX_PATH_LEN];
	snprintf(volume_path, sizeof(volume_path), "%s/%s", folderpath, savename);

	int fd = open(volume_path, O_CREAT | O_TRUNC | O_WRONLY, 0777);
	if (fd == -1)
		return -3;
	uint64_t volume_size = (uint64_t)blocks * DEFAULT_BLOCKSIZE_PS4;
	if ( sceFsUfsAllocateSaveData(fd, volume_size, 0, 0) < 0 ) {
		close(fd);
		return -4;
	}
	close(fd);

	char volume_key_path[MAX_PATH_LEN];
	snprintf(volume_key_path, sizeof(volume_key_path), "%s.bin", volume_path);

	fd = open(volume_key_path, O_CREAT | O_TRUNC | O_WRONLY, 0777);
	if (fd == -1)
		return -5;
	if ( write(fd, sk.enc, sizeof(sk.enc)) != sizeof(sk.enc) ) {
		close(fd);
		return -6;
	}
	close(fd);

	SceFsCreatePfsSaveDataOpt opt;
	if ( sceFsInitCreatePfsSaveDataOpt(&opt) < 0 ) {
		return -7;
	}
	if ( sceFsCreatePfsSaveDataImage(&opt, volume_path, 0, volume_size, sk.dec) < 0 )
		return -8;

	return 0;
}

int savedata_ppr_create(const char *folderpath, const char *savename, unsigned int blocks)
{
	char volume_path[MAX_PATH_LEN];
	snprintf(volume_path, sizeof(volume_path), "%s/%s", folderpath, savename);

	int fd = open(volume_path, O_CREAT | O_TRUNC | O_WRONLY, 0777);
	if (fd == -1)
		return -1;
	uint64_t volume_size = (uint64_t)blocks * DEFAULT_BLOCKSIZE_PS5;
	if ( sceFsUfsAllocateSaveData(fd, volume_size, 0, 0) < 0 ) {
		close(fd);
		return -2;
	}
	close(fd);

	SceFsCreatePprPfsSaveDataOpt opt;
	if ( sceFsInitCreatePprPfsSaveDataOpt(&opt) < 0 ) {
		return -3;
	}
	if ( sceFsCreatePprPfsSaveDataImage(&opt, volume_path, 0, volume_size) < 0 )
		return -4;

	return 0;
}

