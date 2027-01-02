// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <sys/mman.h>
#include <unistd.h>

#include "../../common/test.h"

FN_TEST(epoll_ctl_rejects_non_pollable_targets)
{
	int epfd = TEST_SUCC(epoll_create1(0));
	struct epoll_event ev = { .events = EPOLLIN, .data.fd = 0 };

	const char *reg_path = "/tmp/epoll_reg_test";
	const char *sym_path = "/tmp/epoll_sym_test";
	unlink(reg_path);
	unlink(sym_path);
	int reg_fd =
		TEST_SUCC(open(reg_path, O_CREAT | O_RDWR | O_TRUNC, 0644));
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_ADD, reg_fd, &ev), EPERM);
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_MOD, reg_fd, &ev), EPERM);
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_DEL, reg_fd, NULL), EPERM);

	int dir_fd = TEST_SUCC(open("/tmp", O_RDONLY | O_DIRECTORY));
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_ADD, dir_fd, &ev), EPERM);
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_MOD, dir_fd, &ev), EPERM);
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_DEL, dir_fd, NULL), EPERM);

	int mfd = TEST_SUCC(memfd_create("epoll_memfd", 0));
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_ADD, mfd, &ev), EPERM);
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_MOD, mfd, &ev), EPERM);
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_DEL, mfd, NULL), EPERM);
	TEST_SUCC(close(mfd));

	TEST_SUCC(symlink(reg_path, sym_path));
	int sym_fd = TEST_SUCC(open(sym_path, O_PATH | O_NOFOLLOW));
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_ADD, sym_fd, &ev), EBADF);
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_MOD, sym_fd, &ev), EBADF);
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_DEL, sym_fd, NULL), EBADF);
	TEST_SUCC(close(sym_fd));
	TEST_SUCC(unlink(sym_path));

	/* Adding an epoll fd to itself must fail with EINVAL. */
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_ADD, epfd, &ev), EINVAL);

	int pfd[2];
	TEST_SUCC(pipe(pfd));
	TEST_SUCC(epoll_ctl(epfd, EPOLL_CTL_ADD, pfd[0], &ev));
	TEST_SUCC(epoll_ctl(epfd, EPOLL_CTL_DEL, pfd[0], NULL));
	TEST_SUCC(close(pfd[0]));
	TEST_SUCC(close(pfd[1]));

	TEST_SUCC(close(dir_fd));
	TEST_SUCC(close(reg_fd));
	TEST_SUCC(unlink(reg_path));
	TEST_SUCC(close(epfd));
}
END_TEST()
