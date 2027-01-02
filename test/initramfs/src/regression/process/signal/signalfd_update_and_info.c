// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <sys/signalfd.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef SI_TKILL
#define SI_TKILL (-6)
#endif

FN_TEST(signalfd_update_preserves_flags)
{
	sigset_t m1, m2, saved;
	sigemptyset(&m1);
	sigaddset(&m1, SIGUSR1);
	sigemptyset(&m2);
	sigaddset(&m2, SIGUSR2);
	TEST_SUCC(sigprocmask(SIG_BLOCK, &m1, &saved));

	int sfd = TEST_SUCC(signalfd(-1, &m1, SFD_NONBLOCK | SFD_CLOEXEC));
	TEST_RES(fcntl(sfd, F_GETFL), (_ret & O_NONBLOCK) != 0);
	TEST_RES(fcntl(sfd, F_GETFD), (_ret & FD_CLOEXEC) != 0);

	TEST_RES(signalfd(sfd, &m2, 0), _ret == sfd);
	TEST_RES(fcntl(sfd, F_GETFL), (_ret & O_NONBLOCK) != 0);
	TEST_RES(fcntl(sfd, F_GETFD), (_ret & FD_CLOEXEC) != 0);
	TEST_ERRNO(signalfd(sfd, &m2, 0x10000), EINVAL);
	TEST_SUCC(close(sfd));

	int sfd_blk = TEST_SUCC(signalfd(-1, &m1, 0));
	TEST_RES(fcntl(sfd_blk, F_GETFL), (_ret & O_NONBLOCK) == 0);
	TEST_RES(signalfd(sfd_blk, &m2, SFD_NONBLOCK), _ret == sfd_blk);
	TEST_RES(fcntl(sfd_blk, F_GETFL), (_ret & O_NONBLOCK) == 0);
	TEST_SUCC(close(sfd_blk));

	TEST_SUCC(sigprocmask(SIG_SETMASK, &saved, NULL));
}
END_TEST()

FN_TEST(signalfd_siginfo_fields)
{
	sigset_t mask, saved;
	sigemptyset(&mask);
	sigaddset(&mask, SIGUSR1);
	sigaddset(&mask, SIGUSR2);
	TEST_SUCC(sigprocmask(SIG_BLOCK, &mask, &saved));

	int sfd = TEST_SUCC(signalfd(-1, &mask, SFD_NONBLOCK | SFD_CLOEXEC));
	struct signalfd_siginfo fdsi;

	TEST_SUCC(kill(getpid(), SIGUSR1));
	TEST_RES(read(sfd, &fdsi, sizeof(fdsi)),
		 _ret == (ssize_t)sizeof(fdsi) && fdsi.ssi_signo == SIGUSR1 &&
			 fdsi.ssi_code == SI_USER &&
			 fdsi.ssi_pid == (uint32_t)getpid() &&
			 fdsi.ssi_uid == (uint32_t)getuid());

	pid_t tid = (pid_t)syscall(SYS_gettid);
	TEST_SUCC(syscall(SYS_tgkill, getpid(), tid, SIGUSR2));
	TEST_RES(read(sfd, &fdsi, sizeof(fdsi)),
		 _ret == (ssize_t)sizeof(fdsi) && fdsi.ssi_signo == SIGUSR2 &&
			 fdsi.ssi_code == SI_TKILL &&
			 fdsi.ssi_pid == (uint32_t)getpid() &&
			 fdsi.ssi_uid == (uint32_t)getuid());

	TEST_SUCC(close(sfd));
	TEST_SUCC(sigprocmask(SIG_SETMASK, &saved, NULL));
}
END_TEST()
