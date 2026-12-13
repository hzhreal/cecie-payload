#pragma once

#define MAX_PATH_LEN 1024
#define RANDSTR_LEN 11

#include <stddef.h>
#include <stdint.h>
#include <unistd.h>

void get_randstr(char str[RANDSTR_LEN]);
int copyfile(const char *src, const char *dst);
int copydir(const char *src, const char *dst);
off_t file_getsize(const char *path);
ssize_t readfile(const char *path, uint8_t *buf, size_t n, off_t off);
int writefile(const char *path, uint8_t *buf, size_t n);

