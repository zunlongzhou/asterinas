// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

#include "../../common/test.h"

FN_TEST(open_directory_with_o_direct_fails)
{
	TEST_ERRNO(open("/tmp", O_RDONLY | O_DIRECTORY | O_DIRECT), EINVAL);
	TEST_ERRNO(open("/tmp", O_RDONLY | O_DIRECT), EINVAL);

	int path_fd = TEST_SUCC(open("/tmp", O_PATH | O_DIRECT));
	TEST_SUCC(close(path_fd));

	const char *reg = "/tmp/open_reg_direct_test";
	int reg_fd = TEST_SUCC(open(reg, O_CREAT | O_RDWR | O_DIRECT, 0644));
	TEST_SUCC(close(reg_fd));
	TEST_SUCC(unlink(reg));
}
END_TEST()
