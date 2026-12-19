#pragma once

#define MAX_PATH_LEN 1024
#define RANDSTR_LEN 11

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

void get_randstr(char str[RANDSTR_LEN]);
int path_concat(char path[restrict MAX_PATH_LEN], const char *restrict a, const char *restrict b);
int path_join(char path[restrict MAX_PATH_LEN], const char *restrict a, const char *restrict b);

int copyfile(uint8_t *buf, size_t buf_size, const char *src, const char *dst);
int copydir(const char *src, const char *dst);

int isdir(const char *path);
off_t file_getsize(const char *path);
ssize_t readfile(const char *path, uint8_t *buf, size_t n, off_t off);
int writefile(const char *path, uint8_t *buf, size_t n);

