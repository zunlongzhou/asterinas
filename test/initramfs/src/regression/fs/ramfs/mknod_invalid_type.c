// SPDX-License-Identifier: MPL-2.0

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../../common/test.h"

FN_TEST(mknod_rejects_unsupported_types_with_einval)
{
	const char *sym_path = "/tmp/mknod_symlink_test";
	const char *dir_path = "/tmp/mknod_dir_test";
	struct stat st;

	TEST_ERRNO(mknodat(AT_FDCWD, sym_path, S_IFLNK | 0777, 0), EINVAL);
	TEST_ERRNO(stat(sym_path, &st), ENOENT);

	TEST_ERRNO(mknodat(AT_FDCWD, dir_path, S_IFDIR | 0755, 0), EINVAL);
	TEST_ERRNO(stat(dir_path, &st), ENOENT);

	TEST_ERRNO(mknodat(AT_FDCWD, "/tmp/mknod_bad_type", 0170000, 0),
		   EINVAL);
}
END_TEST()
