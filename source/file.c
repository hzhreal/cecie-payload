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

int copyfile(uint8_t *buf, size_t buf_size, const char *src, const char *dst)
{
	int fd_src = -1;
	int fd_dst = -1;
	int ret = 0;
	ssize_t n;

	fd_src = open(src, O_RDONLY);
	if (fd_src == -1)
		return -1;

	fd_dst = open(dst, O_CREAT | O_WRONLY | O_TRUNC, 0777);
	if (fd_dst == -1) {
		ret = -2;
		goto exit;
	}

	while ( ( n = read(fd_src, buf, buf_size) ) > 0 ) {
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
	if (fd_dst != -1) {
		if ( close(fd_dst) == -1 && ret == 0)
			ret = -5;
	}
	return ret;
}

#define KB_TO_BYTES(n) ((n) << 10)
#define BUF_SIZE KB_TO_BYTES(64)
#define MAX_ENTRY_COUNT 100000
#define MAX_NESTING_DEPTH 256

static int copydir_(uint8_t *buf, size_t buf_size, const char *src, const char *dst, size_t nesting_depth, size_t *entry_cnt)
{
	if (nesting_depth >= MAX_NESTING_DEPTH)
		return -7;

	DIR *dir = NULL;
	struct dirent *entry;

	char *p1 = malloc(MAX_PATH_LEN);
	char *p2 = malloc(MAX_PATH_LEN);

	int r;
	int ret = 0;

	if (p1 == NULL || p2 == NULL) {
		ret = -8;
		goto exit;
	}

	if ( mkdir(dst, 0777) != 0 && errno != EEXIST ) {
		ret = -9;
		goto exit;
	}

	dir = opendir(src);
	if (dir == NULL) {
		ret = -10;
		goto exit;
	}

	while ( (errno = 0, entry = readdir(dir)) != NULL ) {
		if ( strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0 )
			continue;

		if ((*entry_cnt)++ >= MAX_ENTRY_COUNT) {
			ret = -11;
			goto exit;
		}

		if ( path_join(p1, src, entry->d_name) != 0 ) {
			ret = -12;
			goto exit;
		}
		if ( path_join(p2, dst, entry->d_name) != 0 ) {
			ret = -13;
			goto exit;
		}

		if (entry->d_type == DT_DIR) {
			if ( ( r = copydir_(buf, buf_size, p1, p2, nesting_depth + 1, entry_cnt) ) != 0 ) {
				ret = r;
				goto exit;
			}
		}
		else if (entry->d_type == DT_REG) {
			if ( ( r = copyfile(buf, buf_size, p1, p2) ) != 0 ) {
				ret = r;
				goto exit;
			}
		}
	}
	r = errno;
	if (r != 0)
		ret = -14;

exit:
	free(p1);
	free(p2);
	if (dir != NULL)
		closedir(dir);
	return ret;
}

int copydir(const char *src, const char *dst)
{
	uint8_t *buf = malloc(BUF_SIZE);
	if (buf == NULL)
		return -6;
	size_t entry_cnt = 0;
	int ret = copydir_(buf, BUF_SIZE, src, dst, 0, &entry_cnt);
	free(buf);
	return ret;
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
	if ( close(fd) == -1 )
		return -3;
	
	return 0;
}

