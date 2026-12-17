// SPDX-License-Identifier: MPL-2.0

#include <sys/socket.h>
#include "../../common/test.h"

FN_TEST(bind_bad_fd)
{
	TEST_ERRNO(bind(9999, (const struct sockaddr *)0x1, 16), EBADF);
}
END_TEST()
