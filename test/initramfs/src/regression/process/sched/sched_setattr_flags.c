// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <stdint.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef SYS_sched_setattr
#define SYS_sched_setattr 314
#endif
#ifndef SYS_sched_getattr
#define SYS_sched_getattr 315
#endif
#ifndef SCHED_FLAG_RESET_ON_FORK
#define SCHED_FLAG_RESET_ON_FORK 0x01
#endif

struct k_sched_attr {
	uint32_t size;
	uint32_t sched_policy;
	uint64_t sched_flags;
	int32_t sched_nice;
	uint32_t sched_priority;
	uint64_t sched_runtime;
	uint64_t sched_deadline;
	uint64_t sched_period;
	uint32_t sched_util_min;
	uint32_t sched_util_max;
};

FN_TEST(sched_setattr_validates_flags)
{
	struct k_sched_attr attr;
	memset(&attr, 0, sizeof(attr));
	attr.size = sizeof(attr);

	attr.sched_flags = 0x80000000ULL;
	TEST_ERRNO(syscall(SYS_sched_setattr, 0, &attr, 0), EINVAL);

	attr.sched_flags = 0x80ULL;
	TEST_ERRNO(syscall(SYS_sched_setattr, 0, &attr, 0), EINVAL);

	attr.sched_flags = 0;
	TEST_ERRNO(syscall(SYS_sched_setattr, 0, &attr, 1), EINVAL);

	/* Verify SCHED_FIFO + SCHED_FLAG_RESET_ON_FORK resets child to SCHED_OTHER. */
	attr.sched_policy = 1; /* SCHED_FIFO */
	attr.sched_priority = 5;
	attr.sched_flags = SCHED_FLAG_RESET_ON_FORK;
	TEST_SUCC(syscall(SYS_sched_setattr, 0, &attr, 0));

	struct k_sched_attr got;
	memset(&got, 0, sizeof(got));
	TEST_SUCC(syscall(SYS_sched_getattr, 0, &got, sizeof(got), 0));
	TEST_RES(got.sched_flags == SCHED_FLAG_RESET_ON_FORK &&
			 got.sched_policy == 1 && got.sched_priority == 5,
		 _ret);

	pid_t pid = TEST_SUCC(fork());
	if (pid == 0) {
		struct k_sched_attr child_got;
		memset(&child_got, 0, sizeof(child_got));
		if (syscall(SYS_sched_getattr, 0, &child_got, sizeof(child_got),
			    0) != 0)
			_exit(1);
		_exit(child_got.sched_policy == 0 &&
				      child_got.sched_flags == 0 &&
				      child_got.sched_priority == 0 ?
			      0 :
			      2);
	}
	int status = 0;
	TEST_RES(waitpid(pid, &status, 0),
		 _ret == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0);

	/* Without RESET_ON_FORK, child inherits SCHED_FIFO. */
	attr.sched_flags = 0;
	TEST_SUCC(syscall(SYS_sched_setattr, 0, &attr, 0));
	pid = TEST_SUCC(fork());
	if (pid == 0) {
		struct k_sched_attr child_got;
		memset(&child_got, 0, sizeof(child_got));
		if (syscall(SYS_sched_getattr, 0, &child_got, sizeof(child_got),
			    0) != 0)
			_exit(1);
		_exit(child_got.sched_policy == 1 &&
				      child_got.sched_flags == 0 &&
				      child_got.sched_priority == 5 ?
			      0 :
			      2);
	}
	status = 0;
	TEST_RES(waitpid(pid, &status, 0),
		 _ret == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0);

	memset(&attr, 0, sizeof(attr));
	attr.size = sizeof(attr);
	TEST_SUCC(syscall(SYS_sched_setattr, 0, &attr, 0));
}
END_TEST()
