// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sched.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../../common/test.h"

#define MNT_DIR "/tmp/b3_umount_mnt"
#define MNT_MARKER MNT_DIR "/marker"

FN_SETUP(setup_mnt)
{
	CHECK(unshare(CLONE_NEWNS));
	CHECK(mount(NULL, "/", NULL, MS_PRIVATE | MS_REC, NULL));
	CHECK_WITH(mkdir(MNT_DIR, 0755), _ret == 0 || errno == EEXIST);
}
END_SETUP()

FN_TEST(umount_rejects_unknown_and_conflicting_flags)
{
	TEST_ERRNO(umount2("/tmp/b3_umount_noent_xyz", 0x100), EINVAL);

	TEST_SUCC(mount("tmpfs", MNT_DIR, "tmpfs", 0, NULL));
	int fd = TEST_SUCC(open(MNT_MARKER, O_CREAT | O_RDWR, 0644));
	TEST_SUCC(close(fd));

	TEST_ERRNO(umount2(MNT_DIR, 0x100), EINVAL);
	TEST_SUCC(access(MNT_MARKER, F_OK));

	TEST_ERRNO(umount2(MNT_DIR, MNT_EXPIRE | MNT_DETACH), EINVAL);
	TEST_SUCC(access(MNT_MARKER, F_OK));

	TEST_ERRNO(umount2(MNT_DIR, MNT_EXPIRE | MNT_FORCE), EINVAL);
	TEST_SUCC(access(MNT_MARKER, F_OK));

	TEST_SUCC(umount2(MNT_DIR, 0));
	TEST_SUCC(rmdir(MNT_DIR));
}
END_TEST()
