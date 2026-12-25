#include <errno.h>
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
	uint8_t reserved;
} SceFsUmountSaveDataOpt;

typedef struct {
	// ( (flag & 0x7F) != 0 ) | ( (flag >> 7) << 19 ) gets passed as flags to nmount
	// for example if flags = 0x80, then 1 << 19 gets passed
	uint8_t flag;
	char *budget_id;
} SceFsTransactionSaveDataMountOpt;

typedef struct {
	uint8_t reserved;
} SceFsTransactionSaveDataUmountOpt;

typedef struct {
	uint32_t block_size;
	uint8_t reserved;
	uint8_t flag; // gets passed to pfs_format struct
} SceFsCreatePprPfsSaveDataOpt;

// appends data to the file if the actual size is a multiple of the blocksize
int sceFsUfsAllocateSaveData(int fd, uint64_t image_size, uint64_t image_flags, int ext);
int sceFsInitCreatePfsSaveDataOpt(SceFsCreatePfsSaveDataOpt *opt);
// unk gets passed in PFS_IOCTL_FORMAT struct rounded up to a multiple of the blocksize
int sceFsCreatePfsSaveDataImage(SceFsCreatePfsSaveDataOpt *opt, const char *image_path, int unk, uint64_t image_size, uint8_t mount_key[32]);
int sceFsInitMountSaveDataOpt(SceFsMountSaveDataOpt *opt);
int sceFsMountSaveData(SceFsMountSaveDataOpt *opt, const char *image_path, const char *mount_path, uint8_t mount_key[32]);
int sceFsInitUmountSaveDataOpt(SceFsUmountSaveDataOpt *opt);
// if flag, then 1 << 19 gets passed to second arg of unmount
int sceFsUmountSaveData(SceFsUmountSaveDataOpt *opt, const char *mount_path, int lvd_handle, bool flag);

#ifdef PS5
#if 0
// flag_seed is 0 or -1, sets opt->flags to 0, 0x80 respectively
int sceFsTransactionSaveDataInitMountOpt(SceFsTransactionSaveDataMountOpt *opt, int flag_seed);
// calls non transaction one
int sceFsTransactionSaveDataInitUmountOpt(SceFsTransactionSaveDataUmountOpt *opt);
int sceFsTransactionSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *image_path, const char *mount_path, uint8_t mount_key[32]);
int sceFsTransactionPprSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *image_path, const char *mount_path);
int sceFsTransactionPprNoCowSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *image_path, const char *mount_path);
int sceFsTransactionSaveDataUmount(SceFsTransactionSaveDataUmountOpt *opt, const char *mount_path, int lvd_handle, bool flag);

int sceFsTransactionCommit(int res, int flags);
int sceFsTransactionCancel(int res, int flags);
int sceFsTransactionResourceCreate(pid_t pid, int *res);
int sceFsTransactionResourceAttach(int res, const char *mount_path);
int sceFsTransactionResourceDetach(int res);
int sceFsTransactionResourceDestroy(int res);

// max map_size is 0x2000
int sceFsPprSaveDataGetBlkBitmap(const char *image_path, uint8_t *map, uint32_t map_size);
#endif

int sceFsTransactionSaveDataReadParam(const char *image_path, PS5Param *pp, uint32_t n);
int sceFsTransactionSaveDataWriteParam(const char *image_path, PS5Param *pp, uint32_t n);
int sceFsInitCreatePprPfsSaveDataOpt(SceFsCreatePprPfsSaveDataOpt *opt);
// unk gets passed in PFS_IOCTL_FORMAT_SD_FSV2 struct rounded up to a multiple of the blocksize
int sceFsCreatePprPfsSaveDataImage(SceFsCreatePprPfsSaveDataOpt *opt, const char *image_path, int unk, uint64_t image_size);
// if cow is true, then blocks is system_blocks, must be greater than or equal current total_blocks, then new total blocks is system_blocks doubled
// if cow is false, and current system_blocks is zero, system_blocks becomes total_blocks, and total_blocks doubles (errors on blocks=0, and errors on current system_blocks != 0)
// does not update backup header
int sceFsPprSaveDataConvertSize(const char *image_path, uint32_t blocks, bool cow);
// ver 1 and blocksize 0x8000 maps to 0, ver 2 and zero system blocks maps to 1, ver 2 and nonzero system blocks maps to 2
int sceFsSaveDataGetImageType(const char *image_path);
#else
int sceFsTransactionSaveDataInitMountOpt(SceFsTransactionSaveDataMountOpt *opt, int flag_seed) {
	return 0;
}
int sceFsTransactionSaveDataInitUmountOpt(SceFsTransactionSaveDataUmountOpt *opt)
{
	return 0;
}
int sceFsTransactionSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *image_path, const char *mount_path, uint8_t mount_key[32])
{
	return 0;
}
int sceFsTransactionPprSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *image_path, const char *mount_path)
{
	return 0;
}
int sceFsTransactionPprNoCowSaveDataMount(SceFsTransactionSaveDataMountOpt *opt, const char *image_path, const char *mount_path)
{
	return 0;
}
int sceFsTransactionSaveDataUmount(SceFsTransactionSaveDataUmountOpt *opt, const char *mount_path, int lvd_handle, bool flag)
{
	return 0;
}

int sceFsTransactionCommit(int res, int flags)
{
	return 0;
}
int sceFsTransactionCancel(int res, int flags)
{
	return 0;
}
int sceFsTransactionResourceCreate(pid_t pid, int *res)
{
	return 0;
}
int sceFsTransactionResourceAttach(int res, const char *mount_path)
{
	return 0;
}
int sceFsTransactionResourceDetach(int res)
{
	return 0;
}
int sceFsTransactionResourceDestroy(int res)
{
	return 0;
}

int sceFsPprSaveDataGetBlkBitmap(const char *image_path, uint8_t *map, uint32_t map_size)
{
	return 0;
}

int sceFsTransactionSaveDataReadParam(const char *image_path, PS5Param *pp, uint32_t n)
{
	return 0;
}
int sceFsTransactionSaveDataWriteParam(const char *image_path, PS5Param *pp, uint32_t n)
{
	return 0;
}
int sceFsInitCreatePprPfsSaveDataOpt(SceFsCreatePprPfsSaveDataOpt *opt)
{
	return 0;
}
int sceFsCreatePprPfsSaveDataImage(SceFsCreatePprPfsSaveDataOpt *opt, const char *image_path, int unk, uint64_t image_size)
{
	return 0;
}
int sceFsPprSaveDataConvertSize(const char *image_path, uint32_t blocks, bool cow)
{
	return 0;
}
int sceFsSaveDataGetImageType(const char *image_path)
{
	int fd = open(image_path, O_RDONLY);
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

static int savedata_init(const char image_path[MAX_PATH_LEN], SaveData *sd)
{
	off_t size = file_getsize(image_path);
	if (size < 0)
		return -1;
	if (size < 1024)
		return -2;
	int fd = open(image_path, O_RDONLY);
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

	int type = sceFsSaveDataGetImageType(image_path);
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

	strncpy(sd->image_path, image_path, strlen(image_path));
	sd->key_ver = sd_key_ver;

	char *sk_path;
	off_t sk_off;
	uint16_t max_sk_ver;
	switch (sd->type) {
		case PS4: {
			char image_key_path[MAX_PATH_LEN];
			if ( path_concat(image_key_path, image_path, ".bin") != 0 )
				return -9;
			size = file_getsize(image_key_path);
			if (size < 0)
				return -10;
			if (size != sizeof(sd->sk.enc))
				return -11;

			sk_path = image_key_path;
			sk_off = 0;
			max_sk_ver = maxver_get()->sk_ps4;

			break;
		}
		case PS5_1:
		case PS5_2:
			sk_path = sd->image_path;
			sk_off = 0x800;
			max_sk_ver = maxver_get()->sk_ps5;

			break;
	}

	if ( readfile(sk_path, sd->sk.enc, sizeof(sd->sk.enc), sk_off) != sizeof(sd->sk.enc) )
		return -12;

	if (!sealedkey_is_valid_magic(&sd->sk))
		return -13;
	if (sealedkey_get_version(&sd->sk) > max_sk_ver)
		return -14;

	if (sd->type == PS4)
		if ( sealedkey_decrypt(&sd->sk) != 0 )
			return -15;

	if (sd->type == PS5_2) {
		if ( sceFsTransactionSaveDataReadParam(image_path, &sd->pp, sizeof(sd->pp)) != 0 )
			return -16;
		if (sd->pp.sfo_size > sizeof(sd->pp.sfo))
			return -17;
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

	if ( savedata_create(TEMPFILE_PS4, MIN_BLOCKS_PS4) != 0 ) {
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
	if ( savedata_ppr_create(TEMPFILE_PS5, MIN_BLOCKS_PS5, 0) != 0 ) {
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

int savedata_mount(SaveData *sd, const char *image_path, const char *mount_path)
{
	int ret = savedata_init(image_path, sd);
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
	if ( sceFsMountSaveData(&opt, image_path, mount_path, mount_key) < 0 )
		return -18;

	if (sd->type == PS5_2) {
		char sys_dir[MAX_PATH_LEN];
		char sfo_path[MAX_PATH_LEN];
		if ( path_join(sys_dir, mount_path, "sce_sys") != 0 ) {
			savedata_umount(mount_path);
			return -19;
		}
		if ( path_join(sfo_path, sys_dir, "param.sfo") != 0 ) {
			savedata_umount(mount_path);
			return -20;
		}

		if ( mkdir(sys_dir, 0777) != 0 && errno != EEXIST ) {
			savedata_umount(mount_path);
			return -21;
		}
		if ( writefile(sfo_path, sd->pp.sfo, sd->pp.sfo_size) != 0 ) {
			savedata_umount(mount_path);
			return -22;
		}
	}

	return 0;
}

static void fill_pp(PS5Param *pp, uint32_t sfo_size)
{
	pp->magic = UINT64_C(0x4D41524150355350);
	pp->version = 0;
	pp->sfo_size = sfo_size;
	pp->header_size = 20;
}

int savedata_commit(SaveData *sd, const char *mount_path)
{
	if (sd->type == PS5_2) {
		char sfo_path[MAX_PATH_LEN];
		if ( path_join(sfo_path, mount_path, "sce_sys/param.sfo") != 0 )
			return -1;

		off_t sfo_size = file_getsize(sfo_path);
		if (sfo_size < 0)
			return -2;
		if ( readfile(sfo_path, sd->pp.sfo, sizeof(sd->pp.sfo), 0) != sfo_size )
			return -3;

		fill_pp(&sd->pp, sfo_size);
		if ( sceFsTransactionSaveDataWriteParam(sd->image_path, &sd->pp, sizeof(sd->pp)) != 0 )
			return -4;
	}

	return 0;
}

int savedata_umount(const char *mount_path)
{
	SceFsUmountSaveDataOpt opt;
	sceFsInitUmountSaveDataOpt(&opt);
	if ( sceFsUmountSaveData(&opt, mount_path, 0, false) != 0 )
		return -1;
	return 0;
}

int savedata_create(const char *image_path, uint32_t blocks)
{
	SealedKey sk = {0};
	if ( sealedkey_generate(&sk) != 0 )
		return -1;
	if ( sealedkey_decrypt(&sk) != 0 )
		return -2;

	int fd = open(image_path, O_CREAT | O_TRUNC | O_WRONLY, 0777);
	if (fd == -1)
		return -3;
	uint64_t image_size = (uint64_t)blocks * DEFAULT_BLOCKSIZE_PS4;
	if ( sceFsUfsAllocateSaveData(fd, image_size, 0, 0) != 0 ) {
		close(fd);
		return -4;
	}
	if ( close(fd) == -1 )
		return -5;

	char sealedkey_path[MAX_PATH_LEN];
	if ( path_concat(sealedkey_path, image_path, ".bin") != 0 )
		return -6;

	if ( writefile(sealedkey_path, sk.enc, sizeof(sk.enc)) != 0 )
		return -7;

	SceFsCreatePfsSaveDataOpt opt;
	if ( sceFsInitCreatePfsSaveDataOpt(&opt) != 0 ) {
		return -8;
	}
	if ( sceFsCreatePfsSaveDataImage(&opt, image_path, 0, image_size, sk.dec) != 0 )
		return -9;

	return 0;
}

#if 0
#include <stdlib.h>
static int savedata_blkmap_copy(const char *src_image, uint64_t src_size, const char *dst_image)
{
	int fd_src = -1;
	int fd_dst = -1;
	int ret = 0;

	uint64_t buf_size = DEFAULT_BLOCKSIZE_PS5 * 8;
	int map_size = 0x2000;
	if (map_size * buf_size < src_size)
		return -1;

	uint8_t *buf = malloc(buf_size);
	uint8_t *map = calloc(map_size, sizeof(*map));
	if (buf == NULL || map == NULL) {
		ret = -2;
		goto exit;
	}

	if ( sceFsPprSaveDataGetBlkBitmap(src_image, map, map_size) != 0 ) {
		ret = -3;
		goto exit;
	}

	fd_src = open(src_image, O_RDONLY);
	if (fd_src == -1) {
		ret = -4;
		goto exit;
	}
	fd_dst = open(dst_image, O_WRONLY);
	if (fd_dst == -1) {
		ret = -5;
		goto exit;
	}

	uint64_t n;
	for (uint64_t i = 0; i < src_size; i += buf_size) {
		// ignores individual bits
		if (map[i / buf_size] == 0)
			continue;

		if (i + buf_size <= src_size)
			n = buf_size;
		else
			n = src_size - i;

		if ( pread(fd_src, buf, n, i) != n) {
			ret = -6;
			goto exit;
		}
		if ( pwrite(fd_dst, buf, n, i) != n ) {
			ret = -7;
			goto exit;
		}
	}

exit:
	if (fd_src != -1)
		close(fd_src);
	if (fd_dst != -1) {
		if ( close(fd_dst) == -1 && ret == 0)
			ret = -8;
	}
	free(buf);
	free(map);
	return ret;
}
#endif

int savedata_ppr_create(const char *image_path, uint32_t savedata_blocks, uint32_t system_blocks)
{
	int fd = open(image_path, O_CREAT | O_TRUNC | O_WRONLY, 0777);
	if (fd == -1)
		return -1;
	uint64_t image_size = (uint64_t)savedata_blocks * DEFAULT_BLOCKSIZE_PS5;
	if ( sceFsUfsAllocateSaveData(fd, image_size, 0, 0) != 0 ) {
		close(fd);
		return -2;
	}
	if ( close(fd) == -1 )
		return -3;

	SceFsCreatePprPfsSaveDataOpt opt;
	if ( sceFsInitCreatePprPfsSaveDataOpt(&opt) != 0 )
		return -4;
	if ( sceFsCreatePprPfsSaveDataImage(&opt, image_path, 0, image_size) != 0 )
		return -5;
	if (system_blocks != 0) {
		if ( sceFsPprSaveDataConvertSize(image_path, savedata_blocks, true) != 0 )
			return -6;

		fd = open(image_path, O_WRONLY);
		if (fd == -1)
			return -7;
		image_size += (uint64_t)savedata_blocks * DEFAULT_BLOCKSIZE_PS5;
		if ( sceFsUfsAllocateSaveData(fd, image_size, 0, 0) != 0 ) {
			close(fd);
			return -8;
		}
		if ( close(fd) == -1 )
			return -9;

		PS5Param pp = {0};
		fill_pp(&pp, 3072);
		if ( sceFsTransactionSaveDataWriteParam(image_path, &pp, sizeof(pp)) != 0 )
			return -10;
	}

	return 0;
}

