#include <stdbool.h>
#include <stdio.h>
#include <stdint.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../include/commands.h"
#include "../include/config.h"
#include "../include/file.h"
#include "../include/savedata.h"

static const char *savedata_mount_err(int r)
{
	switch (r) {
		case -1:
			return SR_INVALID(CODE("Save image not found or is not a file."));
		case -2:
			return SR_INVALID(CODE("Save image size is invalid."));
		case -3:
		case -4:
		case -5:
			return SR_INVALID(CODE("Unable to process save image."));
		case -6:
			return SR_INVALID(CODE("Save image magic is invalid."));
		case -7:
			return SR_INVALID(CODE("Save image type is invalid."));
		case -8:
			return SR_INVALID(CODE("Save image key version is unsupported."));
		case -9:
			return SR_INVALID(CODE("Sealed key not found or is not a file."));
		case -10:
			return SR_INVALID(CODE("Sealed key size is invalid."));
		case -11:
			return SR_INVALID(CODE("Unable to read sealed key."));
		case -12:
			return SR_INVALID(CODE("Sealed key magic is invalid"));
		case -13:
			return SR_INVALID(CODE("Sealed key version is unsupported."));
		case -14:
			return SR_INVALID(CODE("Failed to decrypt sealed key."));
		case -15:
			return SR_INVALID(CODE("Failed to read PS5PARAM."));
		case -16:
			return SR_INVALID(CODE("PS5PARAM is invalid."));
		case -17:
			return SR_INVALID(CODE("Failed to mount save."));
		case -18:
			return SR_INVALID(CODE("Failed to write PS5PARAM sfo to mount point."));
		default:
			return "";
	}
}

static const char *savedata_commit_err(int r)
{
	switch (r) {
		case -1:
			return SR_INVALID(CODE("Failed to read param.sfo from mount point."));
		case -2:
			return SR_INVALID(CODE("Failed to write PS5PARAM to save."));
		default:
			return "";
	}
}

const char *cmd_dump(const char *savename, const char *targetfolder)
{
	struct stat s;
	if ( stat(targetfolder, &s) != 0 || !S_ISDIR(s.st_mode) )
		return SR_INVALID(CODE("Target folder does not exist or is not a dir."));

	char randstr[RANDSTR_LEN];
	get_randstr(randstr);

	char mountpath[MAX_PATH_LEN];
	snprintf(mountpath, sizeof(mountpath), "/data/%s", randstr);
	rmdir(mountpath);
	mkdir(mountpath, 0777);

	const char *savefolder = config_get_str("saveDirectory");
	SaveData sd = {0};
	int r = savedata_mount(&sd, savefolder, savename, mountpath);
	if (r != 0) {
		rmdir(mountpath);
		return savedata_mount_err(r);
	}
	if ( copydir(mountpath, targetfolder) != 0 ) {
		savedata_umount(mountpath);
		rmdir(mountpath);
		return SR_INVALID(CODE("Copy failed."));
	}
	savedata_umount(mountpath);
	rmdir(mountpath);
	
	return SR_OK("");
}

const char *cmd_update(const char *savename, const char *sourcefolder)
{
	struct stat s;
	if ( stat(sourcefolder, &s) != 0 || !S_ISDIR(s.st_mode) )
		return SR_INVALID(CODE("Source folder does not exist or is not a dir."));

	char randstr[RANDSTR_LEN];
	get_randstr(randstr);

	char mountpath[MAX_PATH_LEN];
	snprintf(mountpath, sizeof(mountpath), "/data/%s", randstr);
	rmdir(mountpath);
	mkdir(mountpath, 0777);

	const char *savefolder = config_get_str("saveDirectory");
	SaveData sd = {0};
	int r = savedata_mount(&sd, savefolder, savename, mountpath);
	if (r != 0) {
		rmdir(mountpath);
		return savedata_mount_err(r);
	}
	if ( copydir(sourcefolder, mountpath) != 0 ) {
		savedata_umount(mountpath);
		rmdir(mountpath);
		return SR_INVALID(CODE("Copy failed."));
	}
	r = savedata_commit(&sd, mountpath);
	savedata_umount(mountpath);
	rmdir(mountpath);
	if (r != 0)
		return savedata_commit_err(r);
	
	return SR_OK("");
}

const char *cmd_create(const char *savename, const char *sourcefolder, unsigned int blocks, bool ppr)
{
	struct stat s;
	if ( stat(sourcefolder, &s) != 0 || !S_ISDIR(s.st_mode))
		return SR_INVALID(CODE("Source folder does not exist or is not a dir."));

	if (!ppr) {
		if ( savedata_create(sourcefolder, savename, blocks) != 0 )
			return SR_INVALID(CODE("Failed to create PS4 save."));
	}
	else {
#ifdef PS5
		if ( savedata_ppr_create(sourcefolder, savename, blocks) != 0 )
			return SR_INVALID(CODE("Failed to create PS5 save."));
#else
		return SR_INVALID(CODE("Unsupported argument \"ppr\"."));
#endif
	}
	
	return SR_OK("");
}

