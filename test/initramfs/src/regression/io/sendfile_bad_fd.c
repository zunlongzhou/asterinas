// SPDX-License-Identifier: MPL-2.0

#include <sys/sendfile.h>
#include "../../common/test.h"

FN_TEST(sendfile_bad_fd)
{
	TEST_ERRNO(sendfile(-1, -1, NULL, (size_t)-1), EBADF);
}
END_TEST()
