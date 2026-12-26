#include <errno.h>
#include <stdbool.h>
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
			return SR_INVALID(CODE("Path size limit reached."));
		case -10:
			return SR_INVALID(CODE("Sealed key not found or is not a file."));
		case -11:
			return SR_INVALID(CODE("Sealed key size is invalid."));
		case -12:
			return SR_INVALID(CODE("Unable to read sealed key."));
		case -13:
			return SR_INVALID(CODE("Sealed key magic is invalid"));
		case -14:
			return SR_INVALID(CODE("Sealed key version is unsupported."));
		case -15:
			return SR_INVALID(CODE("Failed to decrypt sealed key."));
		case -16:
			return SR_INVALID(CODE("Failed to read PS5PARAM."));
		case -17:
			return SR_INVALID(CODE("PS5PARAM is invalid."));
		case -18:
			return SR_INVALID(CODE("Failed to mount save."));
		case -19:
		case -20:
			return SR_INVALID(CODE("Path size limit reached."));
		case -21:
			return SR_INVALID(CODE("Failed to create sce_sys dir at mount point."));
		case -22:
			return SR_INVALID(CODE("Failed to write PS5PARAM sfo to mount point."));
		default:
			return "";
	}
}

static const char *savedata_commit_err(int r)
{
	switch (r) {
		case -1:
			return SR_INVALID(CODE("Path size limit reached."));
		case -2:
		case -3:
			return SR_INVALID(CODE("Failed to read param.sfo from mount point."));
		case -4:
			return SR_INVALID(CODE("Failed to write PS5PARAM to save."));
		default:
			return "";
	}
}

static const char *savedata_create_err(int r)
{
	switch (r) {
		case -1:
			return SR_INVALID(CODE("Failed to generate sealed key."));
		case -2:
			return SR_INVALID(CODE("Failed to decrypt generated sealed key."));
		case -3:
			return SR_INVALID(CODE("Failed to create save image."));
		case -4:
			return SR_INVALID(CODE("Failed to allocate save data."));
		case -5:
			return SR_INVALID(CODE("Failed to create save image."));
		case -6:
			return SR_INVALID(CODE("Path size limit reached."));
		case -7:
			return SR_INVALID(CODE("Failed to write sealed key to a file."));
		case -8:
			return SR_INVALID(CODE("Failed to format PS4 save image."));
		default:
			return "";
	}
}

#ifdef PS5
static const char *savedata_ppr_create_err(int r)
{
	switch (r) {
		case -1:
			return SR_INVALID(CODE("Failed to create save image."));
		case -2:
			return SR_INVALID(CODE("Failed to allocate save data."));
		case -3:
			return SR_INVALID(CODE("Failed to create save image."));
		case -4:
			return SR_INVALID(CODE("Failed to format PS5 save image."));
		case -5:
			return SR_INVALID(CODE("Failed to add system blocks to save image."));
		case -6:
			return SR_INVALID(CODE("Failed to create save image."));
		case -7:
			return SR_INVALID(CODE("Failed to allocate save data."));
		case -8:
			return SR_INVALID(CODE("Failed to create save image."));
		case -9:
			return SR_INVALID(CODE("Failed to write basic PS5PARAM to created save image."));
		default:
			return "";
	}
}
#endif

const char *cmd_dump(const char *savename, const char *targetfolder)
{
	if ( isdir(targetfolder) != 0 )
		return SR_INVALID(CODE("Target folder does not exist or is not a dir."));

	char randstr[RANDSTR_LEN];
	get_randstr(randstr);

	char mount_path[MAX_PATH_LEN];
	if ( path_join(mount_path, "/data", randstr) != 0 )
		return SR_INVALID(CODE("Path size limit reached."));
	if ( mkdir(mount_path, 0777) != 0 && errno != EEXIST )
		return SR_INVALID(CODE("Failed to create mount dir."));

	const char *savefolder = config_get_str("saveDirectory");
	char image_path[MAX_PATH_LEN];
	if ( path_join(image_path, savefolder, savename) != 0 )
		return SR_INVALID(CODE("Path size limit reached."));

	SaveData sd = {0};
	int r = savedata_mount(&sd, image_path, mount_path);
	if (r != 0) {
		rmdir(mount_path);
		return savedata_mount_err(r);
	}
	if ( copydir(mount_path, targetfolder) != 0 ) {
		savedata_umount(mount_path);
		rmdir(mount_path);
		return SR_INVALID(CODE("Copy failed."));
	}
	savedata_umount(mount_path);
	rmdir(mount_path);
	
	return SR_OK("");
}

const char *cmd_update(const char *savename, const char *sourcefolder)
{
	if ( isdir(sourcefolder) != 0 )
		return SR_INVALID(CODE("Source folder does not exist or is not a dir."));

	char randstr[RANDSTR_LEN];
	get_randstr(randstr);

	char mount_path[MAX_PATH_LEN];
	if ( path_join(mount_path, "/data", randstr) != 0 )
		return SR_INVALID(CODE("Path size limit reached."));
	if ( mkdir(mount_path, 0777) != 0 && errno != EEXIST )
		return SR_INVALID(CODE("Failed to create mount dir."));

	const char *savefolder = config_get_str("saveDirectory");
	char image_path[MAX_PATH_LEN];
	if ( path_join(image_path, savefolder, savename) != 0 )
		return SR_INVALID(CODE("Path size limit reached."));

	SaveData sd = {0};
	int r = savedata_mount(&sd, image_path, mount_path);
	if (r != 0) {
		rmdir(mount_path);
		return savedata_mount_err(r);
	}
	if ( copydir(sourcefolder, mount_path) != 0 ) {
		savedata_umount(mount_path);
		rmdir(mount_path);
		return SR_INVALID(CODE("Copy failed."));
	}
	r = savedata_commit(&sd, mount_path);
	savedata_umount(mount_path);
	rmdir(mount_path);
	if (r != 0)
		return savedata_commit_err(r);
	
	return SR_OK("");
}

const char *cmd_create(const char *savename, const char *sourcefolder, uint32_t blocks, bool ppr, uint32_t system_blocks)
{
	if ( isdir(sourcefolder) != 0 )
		return SR_INVALID(CODE("Source folder does not exist or is not a dir."));

	const char *savefolder = config_get_str("saveDirectory");
	char image_path[MAX_PATH_LEN];
	if ( path_join(image_path, savefolder, savename) != 0 )
		return SR_INVALID(CODE("Path size limit reached."));

	if (!ppr) {
		int r = savedata_create(image_path, blocks);
		if (r != 0)
			return savedata_create_err(r);
	}
	else {
#ifdef PS5
		int r = savedata_ppr_create(image_path, blocks, system_blocks);
		if (r != 0)
			return savedata_ppr_create_err(r);
#else
		return SR_INVALID(CODE("The arguments \"ppr\" and \"systemBlocks\" are unsupported."));
#endif
	}
	
	return SR_OK("");
}

