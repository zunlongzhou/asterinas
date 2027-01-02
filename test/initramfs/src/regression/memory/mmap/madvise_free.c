// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef MADV_FREE
#define MADV_FREE 8
#endif

#define PAGE_SIZE 4096

FN_TEST(madvise_free_mapping_constraints)
{
	char *priv_anon =
		TEST_SUCC(mmap(NULL, PAGE_SIZE * 2, PROT_READ | PROT_WRITE,
			       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
	priv_anon[0] = 0x5a;
	TEST_SUCC(madvise(priv_anon, PAGE_SIZE * 2, MADV_FREE));
	volatile char v = priv_anon[0];
	(void)v;
	TEST_SUCC(munmap(priv_anon, PAGE_SIZE * 2));

	void *shared_anon =
		TEST_SUCC(mmap(NULL, PAGE_SIZE, PROT_READ | PROT_WRITE,
			       MAP_SHARED | MAP_ANONYMOUS, -1, 0));
	TEST_ERRNO(madvise(shared_anon, PAGE_SIZE, MADV_FREE), EINVAL);
	TEST_SUCC(munmap(shared_anon, PAGE_SIZE));

	int fd = TEST_SUCC(open("/tmp/b3_madv_free_file",
				O_CREAT | O_RDWR | O_TRUNC, 0600));
	TEST_SUCC(ftruncate(fd, PAGE_SIZE));

	void *priv_file = TEST_SUCC(mmap(
		NULL, PAGE_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE, fd, 0));
	TEST_ERRNO(madvise(priv_file, PAGE_SIZE, MADV_FREE), EINVAL);
	TEST_SUCC(munmap(priv_file, PAGE_SIZE));

	void *shared_file = TEST_SUCC(mmap(
		NULL, PAGE_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
	TEST_ERRNO(madvise(shared_file, PAGE_SIZE, MADV_FREE), EINVAL);
	TEST_SUCC(munmap(shared_file, PAGE_SIZE));

	TEST_SUCC(close(fd));
	TEST_SUCC(unlink("/tmp/b3_madv_free_file"));

	char *hole = TEST_SUCC(mmap(NULL, PAGE_SIZE * 3, PROT_READ | PROT_WRITE,
				    MAP_PRIVATE | MAP_ANONYMOUS, -1, 0));
	TEST_SUCC(munmap(hole + PAGE_SIZE, PAGE_SIZE));
	TEST_ERRNO(madvise(hole, PAGE_SIZE * 3, MADV_FREE), ENOMEM);
	TEST_SUCC(munmap(hole, PAGE_SIZE));
	TEST_SUCC(munmap(hole + PAGE_SIZE * 2, PAGE_SIZE));
}
END_TEST()
