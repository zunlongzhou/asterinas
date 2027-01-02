// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef SYS_pidfd_open
#define SYS_pidfd_open 434
#endif
#ifndef SYS_pidfd_send_signal
#define SYS_pidfd_send_signal 424
#endif

FN_TEST(signal_number_width_validation)
{
	pid_t pid = getpid();
	pid_t tid = (pid_t)syscall(SYS_gettid);
	char oldact[64];
	memset(oldact, 0x5a, sizeof(oldact));

	TEST_SUCC(syscall(SYS_kill, pid, 0));
	TEST_ERRNO(syscall(SYS_kill, pid, 0x100), EINVAL);
	TEST_ERRNO(syscall(SYS_kill, pid, 0x101), EINVAL);
	TEST_ERRNO(syscall(SYS_kill, pid, INT_MIN), EINVAL);
	TEST_ERRNO(syscall(SYS_kill, pid, -1), EINVAL);

	TEST_SUCC(syscall(SYS_tkill, tid, 0));
	TEST_ERRNO(syscall(SYS_tkill, tid, 0x100), EINVAL);
	TEST_ERRNO(syscall(SYS_tkill, tid, 0x101), EINVAL);

	TEST_SUCC(syscall(SYS_tgkill, pid, tid, 0));
	TEST_ERRNO(syscall(SYS_tgkill, pid, tid, 0x100), EINVAL);
	TEST_ERRNO(syscall(SYS_tgkill, pid, tid, 0x101), EINVAL);

	int pidfd = TEST_SUCC(syscall(SYS_pidfd_open, pid, 0));
	TEST_SUCC(syscall(SYS_pidfd_send_signal, pidfd, 0, NULL, 0));
	TEST_ERRNO(syscall(SYS_pidfd_send_signal, pidfd, 0x101, NULL, 0),
		   EINVAL);
	TEST_SUCC(close(pidfd));

	char expected[64];
	memset(expected, 0x5a, sizeof(expected));
	TEST_ERRNO(syscall(SYS_rt_sigaction, 0x101, NULL, oldact, 8), EINVAL);
	TEST_RES(memcmp(oldact, expected, sizeof(oldact)), _ret == 0);

	TEST_ERRNO(prctl(PR_SET_PDEATHSIG, 0x101), EINVAL);
	TEST_SUCC(prctl(PR_SET_PDEATHSIG, SIGUSR1));
	int pdeath = 0;
	TEST_SUCC(prctl(PR_GET_PDEATHSIG, &pdeath));
	TEST_RES(pdeath == SIGUSR1, _ret);
	TEST_SUCC(prctl(PR_SET_PDEATHSIG, 0));
	TEST_SUCC(prctl(PR_GET_PDEATHSIG, &pdeath));
	TEST_RES(pdeath == 0, _ret);
}
END_TEST()
