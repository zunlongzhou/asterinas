// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef O_NOATIME
#define O_NOATIME 01000000
#endif

FN_TEST(open_noatime_requires_owner_or_cap_fowner)
{
	const char *dir = "/tmp/open_noatime_dir";
	const char *root_file = "/tmp/open_noatime_root_test";
	const char *priv_file = "/tmp/open_noatime_priv_test";
	const char *user_file = "/tmp/open_noatime_dir/user_file";
	mkdir(dir, 0777);
	TEST_SUCC(chmod(dir, 0777));

	int rfd = TEST_SUCC(open(root_file, O_CREAT | O_RDWR | O_TRUNC, 0644));
	TEST_SUCC(close(rfd));
	int pfd = TEST_SUCC(open(priv_file, O_CREAT | O_RDWR | O_TRUNC, 0600));
	TEST_SUCC(close(pfd));

	pid_t pid = TEST_SUCC(fork());
	if (pid == 0) {
		if (setresgid(65534, 65534, 65534) != 0 ||
		    setresuid(65534, 65534, 65534) != 0)
			_exit(10);

		errno = 0;
		int fail_fd = open(root_file, O_RDONLY | O_NOATIME);
		if (fail_fd >= 0 || errno != EPERM) {
			if (fail_fd >= 0)
				close(fail_fd);
			_exit(11);
		}

		/* Mode permission check (EACCES) must precede O_NOATIME ownership check (EPERM). */
		errno = 0;
		int eacces_fd = open(priv_file, O_RDONLY | O_NOATIME);
		if (eacces_fd >= 0 || errno != EACCES) {
			if (eacces_fd >= 0)
				close(eacces_fd);
			_exit(14);
		}

		/* O_PATH | O_NOATIME requires neither permission nor ownership. */
		int opath_fd = open(priv_file, O_PATH | O_NOATIME);
		if (opath_fd < 0)
			_exit(15);
		close(opath_fd);

		int ok_fd = open(root_file, O_RDONLY);
		if (ok_fd < 0)
			_exit(12);
		close(ok_fd);

		int own_fd =
			open(user_file, O_CREAT | O_RDWR | O_NOATIME, 0644);
		if (own_fd < 0)
			_exit(13);
		close(own_fd);

		_exit(0);
	}

	int status = 0;
	TEST_RES(waitpid(pid, &status, 0),
		 _ret == pid && WIFEXITED(status) && WEXITSTATUS(status) == 0);

	int cap_fd = TEST_SUCC(open(user_file, O_RDONLY | O_NOATIME));
	TEST_SUCC(close(cap_fd));

	TEST_SUCC(unlink(user_file));
	TEST_SUCC(rmdir(dir));
	TEST_SUCC(unlink(priv_file));
	TEST_SUCC(unlink(root_file));
}
END_TEST()
