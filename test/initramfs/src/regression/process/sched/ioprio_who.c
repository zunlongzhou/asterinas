// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef SYS_ioprio_set
#define SYS_ioprio_set 251
#endif
#ifndef SYS_ioprio_get
#define SYS_ioprio_get 252
#endif

#define IOPRIO_WHO_PROCESS 1
#define IOPRIO_WHO_PGRP 2
#define IOPRIO_WHO_USER 3
#define IOPRIO_CLASS_BE 2
#define IOPRIO_PRIO_VALUE(cls, data) (((cls) << 13) | (data))

FN_TEST(ioprio_pgrp_and_user)
{
	int prio = IOPRIO_PRIO_VALUE(IOPRIO_CLASS_BE, 3);
	uid_t uid = getuid();

	TEST_SUCC(syscall(SYS_ioprio_get, IOPRIO_WHO_PGRP, 0));
	TEST_SUCC(syscall(SYS_ioprio_get, IOPRIO_WHO_USER, 0));
	TEST_SUCC(syscall(SYS_ioprio_get, IOPRIO_WHO_USER, uid));

	TEST_SUCC(syscall(SYS_ioprio_set, IOPRIO_WHO_PGRP, 0, prio));
	TEST_RES(syscall(SYS_ioprio_get, IOPRIO_WHO_PROCESS, 0), _ret == prio);

	int child_prio = IOPRIO_PRIO_VALUE(IOPRIO_CLASS_BE, 1);
	int pfd[2];
	TEST_SUCC(pipe(pfd));
	pid_t pid = TEST_SUCC(fork());
	if (pid == 0) {
		close(pfd[0]);
		if (syscall(SYS_ioprio_set, IOPRIO_WHO_PROCESS, 0,
			    child_prio) != 0)
			_exit(1);
		char ch = 'x';
		write(pfd[1], &ch, 1);
		close(pfd[1]);
		pause();
		_exit(0);
	}
	close(pfd[1]);
	char ack = 0;
	TEST_RES(read(pfd[0], &ack, 1), _ret == 1);
	close(pfd[0]);

	/* Process group / user queries pick the highest-priority (lowest numeric) non-zero entry. */
	TEST_RES(syscall(SYS_ioprio_get, IOPRIO_WHO_PGRP, 0),
		 _ret == child_prio);
	TEST_SUCC(kill(pid, SIGKILL));
	TEST_SUCC(waitpid(pid, NULL, 0));

	int prio2 = IOPRIO_PRIO_VALUE(IOPRIO_CLASS_BE, 2);
	TEST_SUCC(syscall(SYS_ioprio_set, IOPRIO_WHO_USER, uid, prio2));
	TEST_RES(syscall(SYS_ioprio_get, IOPRIO_WHO_PROCESS, 0), _ret == prio2);
	TEST_RES(syscall(SYS_ioprio_get, IOPRIO_WHO_PGRP, 0), _ret == prio2);
	TEST_RES(syscall(SYS_ioprio_get, IOPRIO_WHO_USER, 0), _ret == prio2);

	TEST_ERRNO(syscall(SYS_ioprio_get, IOPRIO_WHO_PGRP, 999999), ESRCH);
	TEST_ERRNO(syscall(SYS_ioprio_get, IOPRIO_WHO_USER, 999999), ESRCH);
	TEST_ERRNO(syscall(SYS_ioprio_get, 99, 0), EINVAL);
}
END_TEST()
