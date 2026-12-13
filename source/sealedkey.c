#include <fcntl.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <sys/ioctl.h>

#include "../include/sealedkey.h"

#define IOCTL_DECRYPT_SK 0xC0845302
#define IOCTL_GENERATE_SK 0x40845303
#ifdef PS5
#define IOCTL_VERIFY_SK 0xC0845305
#define IOCTL_DEVICE "/dev/pfsmgr"
#else
#define IOCTL_DEVICE "/dev/sbl_srv"
#endif

static int sealedkey_call(SealedKey *sk, unsigned long request)
{
	int fd = open(IOCTL_DEVICE, O_RDWR);
	if (fd == -1)
		return -1;

	if ( ioctl(fd, request, sk) == -1 ) {
		close(fd);
		return -2;
	}
	close(fd);
	if (sk->status != 0)
		return -3;

	return 0;
}

int sealedkey_generate(SealedKey *sk)
{
	return sealedkey_call(sk, IOCTL_GENERATE_SK);
}

int sealedkey_decrypt(SealedKey *sk)
{
	return sealedkey_call(sk, IOCTL_DECRYPT_SK);
}

#ifdef PS5
int sealedkey_verify(SealedKey *sk)
{
	return sealedkey_call(sk, IOCTL_VERIFY_SK);
}
#else
int sealedkey_verify(SealedKey *sk)
{
	return 0;
}
#endif

bool sealedkey_is_valid_magic(const SealedKey *sk)
{
	return
		sk->enc[0] == 'p' &&
		sk->enc[1] == 'f' &&
		sk->enc[2] == 's' &&
		sk->enc[3] == 'S' &&
		sk->enc[4] == 'K' &&
		sk->enc[5] == 'K' &&
		sk->enc[6] == 'e' &&
		sk->enc[7] == 'y';
}

uint16_t sealedkey_get_version(const SealedKey *sk)
{
	return (sk->enc[9] << 8) | sk->enc[8];
}

