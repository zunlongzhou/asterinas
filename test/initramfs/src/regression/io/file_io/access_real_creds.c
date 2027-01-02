// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../common/test.h"

#if !defined(SYS_faccessat2) && defined(__x86_64__)
#define SYS_faccessat2 439
#endif

#define ROOT_FILE "/tmp/b3_access_root_only"
#define GRP_FILE "/tmp/b3_access_grp_only"

FN_SETUP(create_files)
{
	int fd;

	CHECK_WITH(unlink(ROOT_FILE), _ret == 0 || errno == ENOENT);
	CHECK_WITH(unlink(GRP_FILE), _ret == 0 || errno == ENOENT);

	fd = CHECK(open(ROOT_FILE, O_CREAT | O_RDWR | O_TRUNC, 0600));
	CHECK(fchmod(fd, 0600));
	CHECK(fchown(fd, 0, 0));
	CHECK(close(fd));

	fd = CHECK(open(GRP_FILE, O_CREAT | O_RDWR | O_TRUNC, 0640));
	CHECK(fchmod(fd, 0640));
	CHECK(fchown(fd, 0, 0));
	CHECK(close(fd));
}
END_SETUP()

static int wait_child_status(pid_t pid)
{
	int status = 0;
	CHECK_WITH(waitpid(pid, &status, 0), _ret == pid);
	return (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 0 : -1;
}

FN_TEST(real_vs_effective_uids)
{
	pid_t pid = TEST_SUCC(fork());
	if (pid == 0) {
		CHECK(setgroups(0, NULL));
		CHECK(setresgid(1000, 0, 0));
		CHECK(setresuid(1000, 0, 0));

		int fails = 0;
		if (access(ROOT_FILE, R_OK) == 0 || errno != EACCES)
			fails++;
		if (faccessat(AT_FDCWD, ROOT_FILE, R_OK, 0) == 0 ||
		    errno != EACCES)
			fails++;
#ifdef SYS_faccessat2
		if (syscall(SYS_faccessat2, AT_FDCWD, ROOT_FILE, R_OK, 0) ==
			    0 ||
		    errno != EACCES)
			fails++;
		if (syscall(SYS_faccessat2, AT_FDCWD, ROOT_FILE, R_OK,
			    AT_EACCESS) != 0)
			fails++;
#endif
		if (faccessat(AT_FDCWD, ROOT_FILE, R_OK, AT_EACCESS) != 0)
			fails++;
		if (access(ROOT_FILE, F_OK) != 0)
			fails++;

		if (access(GRP_FILE, R_OK) == 0 || errno != EACCES)
			fails++;
		if (faccessat(AT_FDCWD, GRP_FILE, R_OK, AT_EACCESS) != 0)
			fails++;

		_exit(fails ? 1 : 0);
	}
	TEST_RES(wait_child_status(pid), _ret == 0);
}
END_TEST()

FN_TEST(ruid_zero_with_euid_nonzero)
{
	pid_t pid = TEST_SUCC(fork());
	if (pid == 0) {
		CHECK(setresgid(0, 1000, 0));
		CHECK(setresuid(0, 1000, 0));

		int fails = 0;
		if (access(ROOT_FILE, W_OK) != 0)
			fails++;
		if (faccessat(AT_FDCWD, ROOT_FILE, W_OK, AT_EACCESS) == 0 ||
		    errno != EACCES)
			fails++;

		_exit(fails ? 1 : 0);
	}
	TEST_RES(wait_child_status(pid), _ret == 0);

	CHECK_WITH(unlink(ROOT_FILE), _ret == 0 || errno == ENOENT);
	CHECK_WITH(unlink(GRP_FILE), _ret == 0 || errno == ENOENT);
}
END_TEST()
