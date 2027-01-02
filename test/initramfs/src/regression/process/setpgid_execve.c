// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../common/test.h"

FN_TEST(setpgid_after_child_execve)
{
	int p_ready[2], p_go[2];
	TEST_SUCC(pipe(p_ready));
	TEST_SUCC(pipe(p_go));

	pid_t child = TEST_SUCC(fork());
	if (child == 0) {
		close(p_ready[0]);
		close(p_go[1]);

		char ch = 'R';
		if (write(p_ready[1], &ch, 1) != 1)
			_exit(1);
		if (read(p_go[0], &ch, 1) != 1)
			_exit(1);

		close(p_go[0]);
		dup2(p_ready[1], STDOUT_FILENO);
		close(p_ready[1]);

		char *const argv[] = { "sh", "-c", "printf X; sleep 5", NULL };
		char *const envp[] = { "PATH=/bin:/usr/bin", NULL };
		execve("/bin/sh", argv, envp);
		_exit(127);
	}

	TEST_SUCC(close(p_ready[1]));
	TEST_SUCC(close(p_go[0]));

	char ch = 0;
	TEST_RES(read(p_ready[0], &ch, 1), _ret == 1 && ch == 'R');
	TEST_SUCC(setpgid(child, child));
	TEST_RES(getpgid(child), _ret == child);

	ch = 'G';
	TEST_RES(write(p_go[1], &ch, 1), _ret == 1);
	TEST_SUCC(close(p_go[1]));

	TEST_RES(read(p_ready[0], &ch, 1), _ret == 1 && ch == 'X');
	TEST_SUCC(close(p_ready[0]));

	TEST_ERRNO(setpgid(child, 0), EACCES);
	TEST_ERRNO(setpgid(child, getpid()), EACCES);
	TEST_RES(getpgid(child), _ret == child);

	TEST_SUCC(kill(child, SIGKILL));
	TEST_RES(waitpid(child, NULL, 0), _ret == child);
}
END_TEST()

FN_TEST(setpgid_setsid_takes_precedence_over_execve)
{
	int p_ready[2];
	TEST_SUCC(pipe(p_ready));

	pid_t child = TEST_SUCC(fork());
	if (child == 0) {
		close(p_ready[0]);
		if (setsid() < 0)
			_exit(1);
		dup2(p_ready[1], STDOUT_FILENO);
		close(p_ready[1]);

		char *const argv[] = { "sh", "-c", "printf S; sleep 5", NULL };
		char *const envp[] = { "PATH=/bin:/usr/bin", NULL };
		execve("/bin/sh", argv, envp);
		_exit(127);
	}

	TEST_SUCC(close(p_ready[1]));
	char ch = 0;
	TEST_RES(read(p_ready[0], &ch, 1), _ret == 1 && ch == 'S');
	TEST_SUCC(close(p_ready[0]));

	TEST_ERRNO(setpgid(child, 0), EPERM);

	TEST_SUCC(kill(child, SIGKILL));
	TEST_RES(waitpid(child, NULL, 0), _ret == child);
}
END_TEST()
