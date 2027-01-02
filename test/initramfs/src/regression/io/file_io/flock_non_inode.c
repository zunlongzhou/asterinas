// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../common/test.h"

FN_TEST(flock_supports_sockets_and_pipes)
{
	int sfd = TEST_SUCC(socket(AF_UNIX, SOCK_STREAM, 0));
	TEST_SUCC(flock(sfd, LOCK_EX | LOCK_NB));
	TEST_SUCC(flock(sfd, LOCK_SH | LOCK_NB));
	TEST_SUCC(flock(sfd, LOCK_UN));
	TEST_SUCC(close(sfd));

	/* Pipe endpoints share an inode: test dup preservation, EBADF on O_PATH, and exit release. */
	int pfd[2];
	TEST_SUCC(pipe(pfd));
	TEST_SUCC(flock(pfd[0], LOCK_EX | LOCK_NB));
	TEST_ERRNO(flock(pfd[1], LOCK_EX | LOCK_NB), EAGAIN);

	int dup_r = TEST_SUCC(dup(pfd[0]));
	TEST_SUCC(close(pfd[0]));
	TEST_ERRNO(flock(pfd[1], LOCK_EX | LOCK_NB), EAGAIN);
	TEST_SUCC(close(dup_r));
	TEST_SUCC(flock(pfd[1], LOCK_EX | LOCK_NB));
	TEST_SUCC(flock(pfd[1], LOCK_UN));
	TEST_SUCC(close(pfd[1]));

	/* Child process exiting without LOCK_UN releases flock on non-inode fd and wakes parent. */
	const char *fifo = "/tmp/flock_fifo_test";
	TEST_SUCC(mkfifo(fifo, 0600));
	int fd_r = TEST_SUCC(open(fifo, O_RDONLY | O_NONBLOCK));
	int fd_w = TEST_SUCC(open(fifo, O_WRONLY | O_NONBLOCK));

	int sync_pfd[2];
	TEST_SUCC(pipe(sync_pfd));
	pid_t pid = TEST_SUCC(fork());
	if (pid == 0) {
		close(sync_pfd[0]);
		close(fd_w);
		if (flock(fd_r, LOCK_EX | LOCK_NB) != 0)
			_exit(11);
		char ch = '1';
		if (write(sync_pfd[1], &ch, 1) != 1)
			_exit(12);
		close(sync_pfd[1]);
		usleep(30000);
		_exit(0); /* Exit closes child's fd_r open description via FileCommon::drop. */
	}
	close(sync_pfd[1]);
	close(fd_r);
	char ch = 0;
	TEST_RES(read(sync_pfd[0], &ch, 1), _ret == 1);
	close(sync_pfd[0]);
	TEST_SUCC(flock(fd_w, LOCK_EX));
	int status = 0;
	TEST_RES(waitpid(pid, &status, 0),
		 _ret == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0);
	TEST_SUCC(flock(fd_w, LOCK_UN));
	TEST_SUCC(close(fd_w));
	TEST_SUCC(unlink(fifo));

	/* O_PATH fds must be rejected with EBADF. */
	int opath = TEST_SUCC(open("/tmp", O_PATH));
	TEST_ERRNO(flock(opath, LOCK_EX | LOCK_NB), EBADF);
	TEST_ERRNO(flock(opath, LOCK_UN), EBADF);
	TEST_SUCC(close(opath));

	/* Regular file regression check. */
	const char *reg = "/tmp/flock_reg_test";
	int r1 = TEST_SUCC(open(reg, O_CREAT | O_RDWR | O_TRUNC, 0644));
	int r2 = TEST_SUCC(open(reg, O_RDWR));
	TEST_SUCC(flock(r1, LOCK_EX | LOCK_NB));
	TEST_ERRNO(flock(r2, LOCK_EX | LOCK_NB), EAGAIN);
	TEST_SUCC(close(r1));
	TEST_SUCC(flock(r2, LOCK_EX | LOCK_NB));
	TEST_SUCC(close(r2));
	TEST_SUCC(unlink(reg));
}
END_TEST()
