// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>

#include "../../common/test.h"

FN_TEST(mremap_shared_zero_old_size_creates_alias)
{
	/* Multi-page anonymous shared mapping alias */
	char *orig = mmap(NULL, 8192, PROT_READ | PROT_WRITE,
			  MAP_SHARED | MAP_ANONYMOUS, -1, 0);
	TEST_RES(orig != MAP_FAILED, _ret);
	orig[0] = 'A';
	orig[4096] = 'B';

	char *dup = mremap(orig, 0, 8192, MREMAP_MAYMOVE);
	TEST_RES(dup != MAP_FAILED && dup != orig, _ret);
	TEST_RES(dup[0] == 'A' && dup[4096] == 'B', _ret);
	dup[0] = 'Z';
	dup[4096] = 'Y';
	TEST_RES(orig[0] == 'Z' && orig[4096] == 'Y', _ret);

	/* File-backed MAP_SHARED mapping via memfd */
	int mfd = TEST_SUCC(memfd_create("mremap_zero_file", 0));
	TEST_SUCC(ftruncate(mfd, 4096));
	char *fmap =
		mmap(NULL, 4096, PROT_READ | PROT_WRITE, MAP_SHARED, mfd, 0);
	TEST_RES(fmap != MAP_FAILED, _ret);
	fmap[0] = 'F';
	char *fdup = mremap(fmap, 0, 4096, MREMAP_MAYMOVE);
	TEST_RES(fdup != MAP_FAILED && fdup != fmap, _ret);
	TEST_RES(fdup[0] == 'F', _ret);
	fdup[1] = 'G';
	TEST_RES(fmap[1] == 'G', _ret);

	/* MREMAP_MAYMOVE | MREMAP_FIXED alias */
	char *target =
		mmap(NULL, 4096, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	TEST_RES(target != MAP_FAILED, _ret);
	char *fixed =
		mremap(fmap, 0, 4096, MREMAP_MAYMOVE | MREMAP_FIXED, target);
	TEST_RES(fixed == target && fixed[0] == 'F' && fixed[1] == 'G', _ret);

	/* Unmapped hole via mmap/munmap + mid-VMA old_addr + MREMAP_DONTUNMAP error cases */
	char *hole =
		mmap(NULL, 4096, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	TEST_RES(hole != MAP_FAILED, _ret);
	TEST_SUCC(munmap(hole, 4096));

	TEST_ERRNO(mremap(orig, 0, 4096, 0), EINVAL);
	TEST_ERRNO(mremap(orig, 0, 4096, MREMAP_MAYMOVE | MREMAP_DONTUNMAP),
		   EINVAL);
	TEST_ERRNO(mremap(hole, 0, 4096, MREMAP_MAYMOVE), EFAULT);

	/* Sub-page new_size rounds up to PAGE_SIZE; mid-VMA old_addr preserves page offset. */
	char *small_dup = mremap(orig + 4096, 0, 1, MREMAP_MAYMOVE);
	TEST_RES(small_dup != MAP_FAILED && small_dup[0] == 'Y', _ret);
	small_dup[0] = 'W';
	TEST_RES(orig[4096] == 'W', _ret);
	TEST_SUCC(munmap(small_dup, 4096));

	/* Self-overlapping MREMAP_FIXED with old_size == 0 must fail cleanly without unmapping orig. */
	TEST_ERRNO(mremap(orig, 0, 4096, MREMAP_MAYMOVE | MREMAP_FIXED, orig),
		   EINVAL);
	TEST_RES(orig[0] == 'Z' && orig[4096] == 'W', _ret);

	/* MREMAP_FIXED targeting a sibling page in the same VMA splits & remaps cleanly. */
	char *overlap_fixed = mremap(
		orig, 0, 4096, MREMAP_MAYMOVE | MREMAP_FIXED, orig + 4096);
	TEST_RES(overlap_fixed == orig + 4096 && orig[4096] == 'Z', _ret);

	char *priv = mmap(NULL, 4096, PROT_READ | PROT_WRITE,
			  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	TEST_RES(priv != MAP_FAILED, _ret);
	TEST_ERRNO(mremap(priv, 0, 4096, MREMAP_MAYMOVE), EINVAL);

	TEST_SUCC(munmap(priv, 4096));
	TEST_SUCC(munmap(fixed, 4096));
	TEST_SUCC(munmap(fdup, 4096));
	TEST_SUCC(munmap(fmap, 4096));
	TEST_SUCC(close(mfd));
	TEST_SUCC(munmap(dup, 8192));
	TEST_SUCC(munmap(orig, 8192));
}
END_TEST()
