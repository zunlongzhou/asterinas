// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <sys/resource.h>

#include "../common/test.h"

FN_TEST(getrusage_pointer_and_who_validation)
{
	struct rusage ru;

	TEST_SUCC(getrusage(RUSAGE_SELF, &ru));
	TEST_SUCC(getrusage(RUSAGE_CHILDREN, &ru));
	TEST_SUCC(getrusage(RUSAGE_THREAD, &ru));

	TEST_ERRNO(getrusage(RUSAGE_SELF, NULL), EFAULT);
	TEST_ERRNO(getrusage(RUSAGE_CHILDREN, NULL), EFAULT);
	TEST_ERRNO(getrusage(RUSAGE_THREAD, NULL), EFAULT);
	TEST_ERRNO(getrusage(999, &ru), EINVAL);
}
END_TEST()
