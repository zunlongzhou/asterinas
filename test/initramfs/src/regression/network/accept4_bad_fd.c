// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <sys/socket.h>
#include "../../common/test.h"

FN_TEST(accept4_bad_fd)
{
	TEST_ERRNO(accept4(-1, NULL, NULL, 0xdeadbeef), EBADF);
}
END_TEST()
