// SPDX-License-Identifier: MPL-2.0

#include <fcntl.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/xattr.h>
#include <unistd.h>

#include "../../common/test.h"

#define TEST_PATH "/ext2/xattr_list_oversized"

FN_TEST(flistxattr_caps_oversized_buffer_len)
{
	char buf[256];
	ssize_t expected_len;
	int fd;

	SKIP_TEST_IF(access("/ext2", F_OK) != 0);

	unlink(TEST_PATH);
	fd = CHECK(open(TEST_PATH, O_CREAT | O_RDWR, 0644));
	TEST_SUCC(fsetxattr(fd, "user.a", "1", 1, 0));

	expected_len = CHECK(syscall(SYS_flistxattr, fd, NULL, (size_t)0));
	memset(buf, 0, sizeof(buf));
	TEST_RES(syscall(SYS_flistxattr, fd, buf, (size_t)(1024 * 1024)),
		 _ret == expected_len);
	TEST_RES(strcmp(buf, "user.a"), _ret == 0);
	TEST_RES(syscall(SYS_listxattr, TEST_PATH, buf, (size_t)(1024 * 1024)),
		 _ret == expected_len);

	TEST_SUCC(close(fd));
	TEST_SUCC(unlink(TEST_PATH));
}
END_TEST()
