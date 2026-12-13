#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct {
	uint8_t enc[96];
	uint8_t dec[32];
	uint32_t status;
} SealedKey;

int sealedkey_generate(SealedKey *sk);
int sealedkey_decrypt(SealedKey *sk);
int sealedkey_verify(SealedKey *sk);
bool sealedkey_is_valid_magic(const SealedKey *sk);
uint16_t sealedkey_get_version(const SealedKey *sk);

