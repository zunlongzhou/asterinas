// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <linux/memfd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef F_ADD_SEALS
#define F_ADD_SEALS 1033
#endif
#ifndef F_SEAL_SHRINK
#define F_SEAL_SHRINK 0x0002
#endif

/* Helper macro executed inside FN_TEST so TEST_* counters are in scope. */
#define CHECK_OPATH_RESTRICTIONS(fd)                                           \
	do {                                                                   \
		int flag = 1;                                                  \
		TEST_ERRNO(ioctl((fd), FIOCLEX), EBADF);                       \
		TEST_ERRNO(ioctl((fd), FIONCLEX), EBADF);                      \
		TEST_ERRNO(ioctl((fd), FIONBIO, &flag), EBADF);                \
		TEST_ERRNO(ioctl((fd), FIOASYNC, &flag), EBADF);               \
		TEST_ERRNO(ioctl((fd), FIONREAD, &flag), EBADF);               \
		int flags = TEST_SUCC(fcntl((fd), F_GETFL));                   \
		TEST_RES((flags & O_PATH) != 0 &&                              \
				 (flags & O_ACCMODE) == O_RDONLY,              \
			 _ret);                                                \
		TEST_SUCC(fcntl((fd), F_SETFD, FD_CLOEXEC));                   \
		TEST_RES(fcntl((fd), F_GETFD), _ret == FD_CLOEXEC);            \
		int dup_fd = TEST_SUCC(fcntl((fd), F_DUPFD, 10));              \
		TEST_SUCC(close(dup_fd));                                      \
		dup_fd = TEST_SUCC(fcntl((fd), F_DUPFD_CLOEXEC, 0));           \
		TEST_RES(fcntl(dup_fd, F_GETFD), _ret == FD_CLOEXEC);          \
		TEST_SUCC(close(dup_fd));                                      \
		TEST_ERRNO(fcntl((fd), F_SETFL, O_NONBLOCK), EBADF);           \
		TEST_ERRNO(syscall(SYS_fcntl, (fd), F_GETOWN, 0), EBADF);      \
		TEST_ERRNO(fcntl((fd), F_SETOWN, getpid()), EBADF);            \
		TEST_ERRNO(fcntl((fd), F_GET_SEALS), EBADF);                   \
		TEST_ERRNO(fcntl((fd), F_ADD_SEALS, F_SEAL_SHRINK), EBADF);    \
		struct flock fl = { .l_type = F_RDLCK, .l_whence = SEEK_SET }; \
		TEST_ERRNO(fcntl((fd), F_GETLK, &fl), EBADF);                  \
		TEST_ERRNO(fcntl((fd), F_SETLK, &fl), EBADF);                  \
		TEST_ERRNO(fcntl((fd), F_SETLKW, &fl), EBADF);                 \
	} while (0)

FN_TEST(ioctl_and_fcntl_opath_validation)
{
	const char *reg = "/tmp/opath_ops_reg";
	const char *sym = "/tmp/opath_ops_sym";
	int wfd = TEST_SUCC(open(reg, O_CREAT | O_RDWR | O_TRUNC, 0644));
	TEST_SUCC(close(wfd));
	TEST_SUCC(symlink(reg, sym));

	int dir_fd = TEST_SUCC(open("/tmp", O_PATH));
	CHECK_OPATH_RESTRICTIONS(dir_fd);

	int child_fd = TEST_SUCC(openat(dir_fd, "opath_ops_reg", O_RDONLY));
	TEST_SUCC(close(child_fd));

	int reg_path_fd = TEST_SUCC(open(reg, O_PATH));
	CHECK_OPATH_RESTRICTIONS(reg_path_fd);
	TEST_SUCC(close(reg_path_fd));

	int sym_path_fd = TEST_SUCC(open(sym, O_PATH | O_NOFOLLOW));
	CHECK_OPATH_RESTRICTIONS(sym_path_fd);
	TEST_SUCC(close(sym_path_fd));

	TEST_SUCC(close(dir_fd));
	TEST_SUCC(unlink(sym));
	TEST_SUCC(unlink(reg));
}
END_TEST()
