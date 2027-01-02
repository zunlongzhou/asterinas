// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef SYS_getdents
#define SYS_getdents 78
#endif
#ifndef SYS_getdents64
#define SYS_getdents64 217
#endif

FN_TEST(getdents_rejects_oversized_buffer_count)
{
	int dfd = TEST_SUCC(open("/tmp", O_RDONLY | O_DIRECTORY));
	char buf[256];

	TEST_ERRNO(syscall(SYS_getdents64, dfd, buf, (size_t)INT_MAX + 1UL),
		   EINVAL);
	TEST_ERRNO(syscall(SYS_getdents, dfd, buf, (size_t)INT_MAX + 1UL),
		   EINVAL);
	/* Size check runs before userspace address validation. */
	TEST_ERRNO(syscall(SYS_getdents64, dfd, NULL, (size_t)INT_MAX + 1UL),
		   EINVAL);
	TEST_ERRNO(syscall(SYS_getdents, dfd, NULL, (size_t)INT_MAX + 1UL),
		   EINVAL);

	TEST_SUCC(syscall(SYS_getdents64, dfd, buf, sizeof(buf)));
	TEST_SUCC(close(dfd));
}
END_TEST()
