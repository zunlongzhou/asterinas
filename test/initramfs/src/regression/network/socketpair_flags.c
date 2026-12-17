// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE

#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../common/test.h"

FN_TEST(socketpair_flags)
{
	int sv[2];
	int flags;

	TEST_ERRNO(socketpair(AF_UNIX, SOCK_STREAM | 0x100, 0, sv), EINVAL);
	TEST_ERRNO(socketpair(AF_UNIX,
			      SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC | 0x100,
			      0, sv),
		   EINVAL);
	TEST_ERRNO(socketpair(AF_UNIX, SOCK_STREAM | (int)0x80000000U, 0, sv),
		   EINVAL);

	TEST_SUCC(socketpair(AF_UNIX, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC,
			     0, sv));
	flags = TEST_SUCC(fcntl(sv[0], F_GETFD));
	TEST_RES(flags, (flags & FD_CLOEXEC) != 0);
	flags = TEST_SUCC(fcntl(sv[0], F_GETFL));
	TEST_RES(flags, (flags & O_NONBLOCK) != 0);
	TEST_SUCC(close(sv[0]));
	TEST_SUCC(close(sv[1]));
}
END_TEST()
