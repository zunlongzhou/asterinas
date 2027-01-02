// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <sys/syscall.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../common/test.h"

#if !defined(SYS_clone3) && defined(__x86_64__)
#define SYS_clone3 435
#endif

struct clone3_args_ext {
	uint64_t flags;
	uint64_t pidfd;
	uint64_t child_tid;
	uint64_t parent_tid;
	uint64_t exit_signal;
	uint64_t stack;
	uint64_t stack_size;
	uint64_t tls;
	uint64_t set_tid;
	uint64_t set_tid_size;
	uint64_t cgroup;
	uint64_t extra_future_field;
};

FN_TEST(clone3_flags_and_size_validation)
{
	struct clone3_args_ext args;
	static uint8_t page_args[4096];
	int status = 0;
	long pid;

	memset(&args, 0, sizeof(args));
	args.exit_signal = SIGCHLD;

	TEST_ERRNO(syscall(SYS_clone3, &args, 63), EINVAL);
	TEST_ERRNO(syscall(SYS_clone3, &args, 4096 + 8), E2BIG);

	pid = TEST_SUCC(syscall(SYS_clone3, &args, 64));
	if (pid == 0)
		_exit(17);
	TEST_RES(waitpid((pid_t)pid, &status, 0),
		 _ret == (pid_t)pid && WIFEXITED(status) &&
			 WEXITSTATUS(status) == 17);

	pid = TEST_SUCC(syscall(SYS_clone3, &args, 72));
	if (pid == 0)
		_exit(19);
	TEST_RES(waitpid((pid_t)pid, &status, 0),
		 _ret == (pid_t)pid && WIFEXITED(status) &&
			 WEXITSTATUS(status) == 19);

	memset(page_args, 0, sizeof(page_args));
	memcpy(page_args, &args, 88);
	pid = TEST_SUCC(syscall(SYS_clone3, page_args, sizeof(page_args)));
	if (pid == 0)
		_exit(20);
	TEST_RES(waitpid((pid_t)pid, &status, 0),
		 _ret == (pid_t)pid && WIFEXITED(status) &&
			 WEXITSTATUS(status) == 20);

	pid = TEST_SUCC(syscall(SYS_clone3, &args, sizeof(args)));
	if (pid == 0)
		_exit(18);
	TEST_RES(waitpid((pid_t)pid, &status, 0),
		 _ret == (pid_t)pid && WIFEXITED(status) &&
			 WEXITSTATUS(status) == 18);

	args.extra_future_field = 1;
	TEST_ERRNO(syscall(SYS_clone3, &args, sizeof(args)), E2BIG);
	args.extra_future_field = 0;

	args.flags = 1ULL << 40;
	TEST_ERRNO(syscall(SYS_clone3, &args, 88), EINVAL);
}
END_TEST()
