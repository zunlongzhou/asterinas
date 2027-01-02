// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <sys/mman.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef MFD_HUGETLB
#define MFD_HUGETLB 0x0004U
#endif
#ifndef MFD_HUGE_SHIFT
#define MFD_HUGE_SHIFT 26
#endif
#ifndef MFD_HUGE_2MB
#define MFD_HUGE_2MB (21U << MFD_HUGE_SHIFT)
#endif
#ifndef MFD_HUGE_1GB
#define MFD_HUGE_1GB (30U << MFD_HUGE_SHIFT)
#endif

FN_TEST(memfd_hugetlb_size_encoding)
{
	int fd = TEST_SUCC(memfd_create("b3_2m", MFD_CLOEXEC | MFD_HUGETLB |
							 MFD_HUGE_2MB));
	TEST_SUCC(close(fd));

	fd = TEST_SUCC(memfd_create("b3_1g", MFD_HUGETLB | MFD_HUGE_1GB));
	TEST_SUCC(close(fd));

	TEST_ERRNO(memfd_create("b3_no_hugetlb", MFD_HUGE_2MB), EINVAL);
	TEST_ERRNO(memfd_create("b3_bad_bit", MFD_HUGETLB | (1U << 25)),
		   EINVAL);
}
END_TEST()
