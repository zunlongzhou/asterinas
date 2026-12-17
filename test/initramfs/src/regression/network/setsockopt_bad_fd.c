// SPDX-License-Identifier: MPL-2.0

#include <sys/socket.h>
#include "../../common/test.h"

FN_TEST(setsockopt_bad_fd)
{
	int v = 1;
	TEST_ERRNO(setsockopt(-1, SOL_SOCKET, SO_REUSEADDR, &v, -1), EBADF);
}
END_TEST()
