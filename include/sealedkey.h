#pragma once

#include <stdint.h>

typedef struct {
	uint8_t enc[96];
	uint8_t dec[32];
	uint32_t status;
} SealedKey;

int sealedkey_generate(SealedKey *sk);
int sealedkey_decrypt(SealedKey *sk);
#ifdef PS5
int sealedkey_verify(SealedKey *sk);
#endif
uint16_t sealedkey_get_version(const SealedKey *sk);

