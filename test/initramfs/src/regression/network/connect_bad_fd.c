// SPDX-License-Identifier: MPL-2.0

#include <sys/socket.h>
#include "../../common/test.h"

FN_TEST(connect_bad_fd)
{
	TEST_ERRNO(connect(-1, (const struct sockaddr *)0x1, 16), EBADF);
}
END_TEST()
