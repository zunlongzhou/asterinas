// SPDX-License-Identifier: MPL-2.0

#include <sys/socket.h>
#include "../../common/test.h"

FN_TEST(getsockopt_bad_fd)
{
	int v = 0;
	TEST_ERRNO(getsockopt(-1, SOL_SOCKET, SO_TYPE, &v, (socklen_t *)0x1), EBADF);
}
END_TEST()
