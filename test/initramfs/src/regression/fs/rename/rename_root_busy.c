// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef SYS_renameat2
#define SYS_renameat2 316
#endif
#ifndef RENAME_NOREPLACE
#define RENAME_NOREPLACE 1
#endif

FN_TEST(rename_to_or_from_root_returns_ebusy)
{
	int fd = TEST_SUCC(
		open("/tmp/rename_root_file", O_CREAT | O_RDWR, 0644));
	TEST_SUCC(close(fd));

	TEST_ERRNO(rename("/tmp/rename_root_file", "/"), EBUSY);
	TEST_ERRNO(rename("/", "/tmp/rename_root_dst"), EBUSY);
	TEST_ERRNO(rename("/tmp/rename_root_file", "/tmp/"), EISDIR);
	TEST_ERRNO(syscall(SYS_renameat2, AT_FDCWD, "/tmp/rename_root_file",
			   AT_FDCWD, "/", RENAME_NOREPLACE),
		   EBUSY);
	TEST_SUCC(unlink("/tmp/rename_root_file"));
}
END_TEST()
