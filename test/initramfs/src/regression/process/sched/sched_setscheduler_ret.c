// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <sched.h>
#include <sys/syscall.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef SYS_sched_setscheduler
#define SYS_sched_setscheduler 144
#endif

FN_TEST(sched_setscheduler_returns_previous_policy)
{
	struct sched_param rt_param = { .sched_priority = 1 };
	struct sched_param norm_param = { .sched_priority = 0 };

	TEST_RES(syscall(SYS_sched_setscheduler, 0, SCHED_FIFO, &rt_param),
		 _ret == SCHED_OTHER);
	TEST_RES(sched_getscheduler(0), _ret == SCHED_FIFO);
	TEST_RES(syscall(SYS_sched_setscheduler, 0, SCHED_RR, &rt_param),
		 _ret == SCHED_FIFO);
	TEST_RES(sched_getscheduler(0), _ret == SCHED_RR);
	TEST_RES(syscall(SYS_sched_setscheduler, 0, SCHED_OTHER, &norm_param),
		 _ret == SCHED_RR);
	TEST_RES(sched_getscheduler(0), _ret == SCHED_OTHER);

	TEST_ERRNO(syscall(SYS_sched_setscheduler, 0, -1, &norm_param), EINVAL);
	TEST_RES(sched_getscheduler(0), _ret == SCHED_OTHER);
	TEST_ERRNO(syscall(SYS_sched_setscheduler, 999999, SCHED_OTHER,
			   &norm_param),
		   ESRCH);
	TEST_ERRNO(syscall(SYS_sched_setscheduler, 0, SCHED_OTHER, NULL),
		   EINVAL);
}
END_TEST()
