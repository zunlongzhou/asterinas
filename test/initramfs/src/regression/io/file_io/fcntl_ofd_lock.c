// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef F_OFD_GETLK
#define F_OFD_GETLK 36
#define F_OFD_SETLK 37
#define F_OFD_SETLKW 38
#endif

FN_TEST(fcntl_ofd_locks_conflict_across_opens)
{
	const char *path = "/tmp/fcntl_ofd_lock_test";
	int fd1 = TEST_SUCC(open(path, O_CREAT | O_RDWR | O_TRUNC, 0644));
	int fd2 = TEST_SUCC(open(path, O_RDWR));
	int dup1 = TEST_SUCC(dup(fd1));

	struct flock fl = {
		.l_type = F_WRLCK,
		.l_whence = SEEK_SET,
		.l_start = 0,
		.l_len = 16,
		.l_pid = 0,
	};
	TEST_SUCC(fcntl(fd1, F_OFD_SETLK, &fl));

	struct flock probe = {
		.l_type = F_WRLCK,
		.l_whence = SEEK_SET,
		.l_start = 4,
		.l_len = 8,
		.l_pid = 0,
	};
	TEST_SUCC(fcntl(fd2, F_OFD_GETLK, &probe));
	TEST_RES(probe.l_type == F_WRLCK && probe.l_whence == SEEK_SET &&
			 probe.l_start == 0 && probe.l_len == 16 &&
			 probe.l_pid == -1,
		 _ret);

	/* Non-overlapping region reports F_UNLCK. */
	struct flock free_probe = {
		.l_type = F_WRLCK,
		.l_whence = SEEK_SET,
		.l_start = 32,
		.l_len = 16,
		.l_pid = 0,
	};
	TEST_SUCC(fcntl(fd2, F_OFD_GETLK, &free_probe));
	TEST_RES(free_probe.l_type == F_UNLCK, _ret);

	TEST_ERRNO(fcntl(fd2, F_OFD_SETLK, &fl), EAGAIN);

	/* OFD locks conflict with traditional POSIX F_SETLK locks even in the same process. */
	struct flock posix_fl = {
		.l_type = F_WRLCK,
		.l_whence = SEEK_SET,
		.l_start = 0,
		.l_len = 16,
	};
	TEST_ERRNO(fcntl(fd2, F_SETLK, &posix_fl), EAGAIN);

	struct flock bad_pid = {
		.l_type = F_RDLCK,
		.l_whence = SEEK_SET,
		.l_start = 0,
		.l_len = 8,
		.l_pid = 1,
	};
	TEST_ERRNO(fcntl(fd2, F_OFD_GETLK, &bad_pid), EINVAL);
	TEST_ERRNO(fcntl(fd2, F_OFD_SETLK, &bad_pid), EINVAL);

	/* Closing dup1 must not release fd1's OFD lock. */
	TEST_SUCC(close(dup1));
	TEST_ERRNO(fcntl(fd2, F_OFD_SETLK, &fl), EAGAIN);

	/* F_OFD_SETLKW blocks until holder closes fd1. */
	pid_t child = TEST_SUCC(fork());
	if (child == 0) {
		close(fd1);
		if (fcntl(fd2, F_OFD_SETLKW, &fl) != 0)
			_exit(11);
		fl.l_type = F_UNLCK;
		if (fcntl(fd2, F_OFD_SETLK, &fl) != 0)
			_exit(12);
		_exit(0);
	}

	usleep(30000);
	TEST_SUCC(close(fd1));
	int status = 0;
	TEST_RES(waitpid(child, &status, 0), _ret == child &&
						     WIFEXITED(status) &&
						     WEXITSTATUS(status) == 0);

	TEST_SUCC(fcntl(fd2, F_OFD_SETLK, &fl));
	fl.l_type = F_UNLCK;
	TEST_SUCC(fcntl(fd2, F_OFD_SETLK, &fl));
	TEST_SUCC(close(fd2));
	TEST_SUCC(unlink(path));
}
END_TEST()
