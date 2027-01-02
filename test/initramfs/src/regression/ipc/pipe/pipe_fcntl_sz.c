// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef F_SETPIPE_SZ
#define F_SETPIPE_SZ 1031
#endif
#ifndef F_GETPIPE_SZ
#define F_GETPIPE_SZ 1032
#endif

FN_TEST(pipe_fcntl_get_and_set_sz)
{
	int pfd[2];
	TEST_SUCC(pipe(pfd));

	int init_sz = TEST_SUCC(fcntl(pfd[0], F_GETPIPE_SZ));
	TEST_RES(init_sz >= 4096, _ret);

	TEST_ERRNO(fcntl(pfd[0], F_SETPIPE_SZ, -1), EINVAL);
	TEST_RES(fcntl(pfd[0], F_SETPIPE_SZ, 0), _ret == 4096);
	TEST_RES(fcntl(pfd[0], F_SETPIPE_SZ, (long)0x100000000L), _ret == 4096);

	TEST_RES(fcntl(pfd[1], F_SETPIPE_SZ, 8192), _ret == 8192);
	TEST_RES(fcntl(pfd[0], F_GETPIPE_SZ), _ret == 8192);

	/* Growing and shrinking preserve buffered payload bytes cleanly. */
	char pattern[5000];
	for (size_t i = 0; i < sizeof(pattern); i++)
		pattern[i] = (char)('A' + (i % 26));
	TEST_RES(write(pfd[1], pattern, sizeof(pattern)),
		 _ret == (ssize_t)sizeof(pattern));
	TEST_RES(fcntl(pfd[0], F_SETPIPE_SZ, 16384), _ret == 16384);
	TEST_RES(fcntl(pfd[0], F_SETPIPE_SZ, 8192), _ret == 8192);
	TEST_ERRNO(fcntl(pfd[0], F_SETPIPE_SZ, 4096), EBUSY);

	char out[5000];
	memset(out, 0, sizeof(out));
	TEST_RES(read(pfd[0], out, sizeof(out)), _ret == (ssize_t)sizeof(out));
	TEST_RES(memcmp(pattern, out, sizeof(out)), _ret == 0);
	TEST_RES(fcntl(pfd[0], F_SETPIPE_SZ, 4096), _ret == 4096);

	/* Expanding a full pipe wakes a blocked writer process. */
	char fill[4096];
	memset(fill, 'Q', sizeof(fill));
	TEST_RES(write(pfd[1], fill, sizeof(fill)),
		 _ret == (ssize_t)sizeof(fill));
	pid_t pid = TEST_SUCC(fork());
	if (pid == 0) {
		close(pfd[0]);
		char extra[16] = "0123456789abcdef";
		if (write(pfd[1], extra, sizeof(extra)) !=
		    (ssize_t)sizeof(extra))
			_exit(11);
		_exit(0);
	}
	usleep(30000);
	TEST_RES(fcntl(pfd[0], F_SETPIPE_SZ, 16384), _ret == 16384);
	int status = 0;
	TEST_RES(waitpid(pid, &status, 0),
		 _ret == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0);

	int reg = TEST_SUCC(
		open("/tmp/pipe_sz_nonpipe", O_CREAT | O_RDWR | O_TRUNC, 0644));
	TEST_ERRNO(fcntl(reg, F_GETPIPE_SZ), EBADF);
	TEST_SUCC(close(reg));
	TEST_SUCC(unlink("/tmp/pipe_sz_nonpipe"));

	TEST_SUCC(close(pfd[0]));
	TEST_SUCC(close(pfd[1]));
}
END_TEST()
