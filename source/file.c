#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "../include/file.h"

static const char charset[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
void get_randstr(char str[RANDSTR_LEN])
{
    for (int i = 0; i < RANDSTR_LEN; i++) {
        str[i] = charset[rand() % (sizeof(charset) - 1)];
    }
    str[RANDSTR_LEN - 1] = '\0';
}

int path_concat(char path[restrict MAX_PATH_LEN], const char *restrict a, const char *restrict b)
{
	if ( strlen(a) + strlen(b) > MAX_PATH_LEN - 1)
		return -1;
	if ( snprintf(path, MAX_PATH_LEN, "%s%s", a, b) < 0 )
		return -2;
	return 0;
}

int path_join(char path[restrict MAX_PATH_LEN], const char *restrict a, const char *restrict b)
{
	if ( strlen(a) + strlen("/") + strlen(b) > MAX_PATH_LEN - 1)
		return -1;
	if ( snprintf(path, MAX_PATH_LEN, "%s/%s", a, b) < 0 )
		return -2;
	return 0;
}

int copyfile(const char *src, const char *dst)
{
	int fd_src = -1;
	int fd_dst = -1;
	int ret = 0;
	uint8_t buf[8 << 10];
	ssize_t n;

	fd_src = open(src, O_RDONLY);
	if (fd_src == -1)
		return -1;

	fd_dst = open(dst, O_CREAT | O_WRONLY | O_TRUNC, 0777);
	if (fd_dst == -1) {
		ret = -2;
		goto exit;
	}

	while ( ( n = read(fd_src, buf, sizeof(buf)) ) > 0 ) {
		if ( write(fd_dst, buf, n) != n ) {
			ret = -3;
			goto exit;
		}
	}
	if (n != 0)
		ret = -4;

exit:
	if (fd_src != -1)
		close(fd_src);
	if (fd_dst != -1)
		close(fd_dst);
	return ret;
}

int copydir(const char *src, const char *dst)
{
	DIR *dir;
	struct dirent *entry;
	char p1[MAX_PATH_LEN];
	char p2[MAX_PATH_LEN];
	int r;

	if ( mkdir(dst, 0777) != 0 && errno != EEXIST )
		return -5;

	dir = opendir(src);
	if (dir == NULL)
		return -6;

	while ( (errno = 0, entry = readdir(dir)) != NULL ) {
		if ( strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0 )
			continue;

		if ( path_join(p1, src, entry->d_name) != 0 ) {
			closedir(dir);
			return -7;
		}
		if ( path_join(p2, dst, entry->d_name) != 0 ) {
			closedir(dir);
			return -8;
		}

		if (entry->d_type == DT_DIR) {
			if ( ( r = copydir(p1, p2) ) != 0 ) {
				closedir(dir);
				return r;
			}
		}
		else if (entry->d_type == DT_REG) {
			if ( copyfile(p1, p2) != 0 ) {
				closedir(dir);
				return -9;
			}
		}
	}
	r = errno;
	closedir(dir);
	if (r != 0)
		return -10;

	return 0;
}

int isdir(const char *path)
{
	struct stat s;
	if ( stat(path, &s) != 0 )
		return -1;
	if ( !S_ISDIR(s.st_mode) )
		return -2;
	return 0;
}

off_t file_getsize(const char *path)
{
	struct stat s;
	if ( stat(path, &s) != 0 )
		return -1;
	if ( !S_ISREG(s.st_mode) )
		return -2;
	return s.st_size;
}

ssize_t readfile(const char *path, uint8_t *buf, size_t n, off_t off)
{
	int fd = open(path, O_RDONLY);
	if (fd == -1)
		return -1;

	ssize_t ret = pread(fd, buf, n, off);
	close(fd);
	return ret;
}

int writefile(const char *path, uint8_t *buf, size_t n)
{
	int fd = open(path, O_CREAT | O_TRUNC | O_WRONLY, 0777);
	if (fd == -1)
		return -1;
	if ( write(fd, buf, n) != n ) {
		close(fd);
		return -2;
	}
	close(fd);
	
	return 0;
}

