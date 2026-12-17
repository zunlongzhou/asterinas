// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE

#include <errno.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../common/test.h"

static int probe_setreuid_neg(long ruid, long euid)
{
	pid_t pid = fork();
	if (pid < 0)
		return 2;
	if (pid == 0) {
		uid_t br = 0, be = 0, bs = 0, ar = 0, ae = 0, as = 0;
		if (geteuid() == 0) {
			if (setgid(1000) != 0 || setuid(1000) != 0)
				_exit(2);
		}
		if (syscall(SYS_getresuid, &br, &be, &bs) < 0)
			_exit(2);
		errno = 0;
		long r = syscall(SYS_setreuid, ruid, euid);
		int e = errno;
		if (syscall(SYS_getresuid, &ar, &ae, &as) < 0)
			_exit(2);
		if (r == 0)
			_exit(1);
		if (ar != br || ae != be || as != bs)
			_exit(2);
		_exit(e == EPERM ? 0 : 2);
	}
	int st = 0;
	if (waitpid(pid, &st, 0) < 0 || !WIFEXITED(st))
		return 2;
	return WEXITSTATUS(st);
}

FN_TEST(setreuid_rejects_non_sentinel_negative_uid)
{
	uid_t r0, e0, s0, r1, e1, s1;

	TEST_SUCC(syscall(SYS_getresuid, &r0, &e0, &s0));
	TEST_SUCC(syscall(SYS_setreuid, (long)-1, (long)-1));
	TEST_SUCC(syscall(SYS_getresuid, &r1, &e1, &s1));
	TEST_RES((int)(r1 == r0 && e1 == e0 && s1 == s0), _ret == 1);

	TEST_RES(probe_setreuid_neg(0xfffffffeL, (long)-1), _ret == 0);
	TEST_RES(probe_setreuid_neg((long)-1, 0xfffffffeL), _ret == 0);
}
END_TEST()
