// SPDX-License-Identifier: MPL-2.0

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <unistd.h>

#include "../common/test.h"

#ifndef FIOSETOWN
#define FIOSETOWN 0x8901
#endif
#ifndef SIOCSPGRP
#define SIOCSPGRP 0x8902
#endif
#ifndef FIOGETOWN
#define FIOGETOWN 0x8903
#endif
#ifndef SIOCGPGRP
#define SIOCGPGRP 0x8904
#endif
#ifndef TIOCINQ
#define TIOCINQ 0x541B
#endif
#ifndef TIOCOUTQ
#define TIOCOUTQ 0x5411
#endif

FN_TEST(socket_ioctl_owner_and_unix_queues)
{
	/* 1. Socket owner ioctls: SIOCGPGRP/SIOCSPGRP/FIOGETOWN/FIOSETOWN. */
	int fd = TEST_SUCC(socket(AF_INET, SOCK_DGRAM, 0));
	int owner = -1;

	TEST_SUCC(ioctl(fd, SIOCGPGRP, &owner));
	TEST_RES(owner == 0, _ret);

	int self_pid = getpid();
	TEST_SUCC(ioctl(fd, FIOSETOWN, &self_pid));

	owner = -1;
	TEST_SUCC(ioctl(fd, SIOCGPGRP, &owner));
	TEST_RES(owner == self_pid, _ret);
	owner = -1;
	TEST_SUCC(ioctl(fd, FIOGETOWN, &owner));
	TEST_RES(owner == self_pid, _ret);
	TEST_RES(syscall(SYS_fcntl, fd, F_GETOWN, 0), _ret == self_pid);

	int zero = 0;
	TEST_SUCC(ioctl(fd, SIOCSPGRP, &zero));
	TEST_SUCC(ioctl(fd, SIOCGPGRP, &owner));
	TEST_RES(owner == 0, _ret);

	TEST_SUCC(ioctl(fd, SIOCSPGRP, &self_pid));
	TEST_RES(syscall(SYS_fcntl, fd, F_GETOWN, 0), _ret == self_pid);

	int bad_pid = 999999;
	TEST_ERRNO(ioctl(fd, FIOSETOWN, &bad_pid), ESRCH);
	int min_pid = INT_MIN;
	TEST_ERRNO(ioctl(fd, FIOSETOWN, &min_pid), EINVAL);
	TEST_ERRNO(ioctl(fd, SIOCGPGRP, NULL), EFAULT);
	TEST_SUCC(close(fd));

	/* 2. UNIX SOCK_STREAM / listening / SOCK_SEQPACKET / SOCK_DGRAM TIOCINQ and TIOCOUTQ. */
	int inq = -1;
	int outq = -1;

	int init_sock = TEST_SUCC(socket(AF_UNIX, SOCK_STREAM, 0));
	TEST_SUCC(ioctl(init_sock, TIOCINQ, &inq));
	TEST_RES(inq == 0, _ret);
	TEST_SUCC(ioctl(init_sock, TIOCOUTQ, &outq));
	TEST_RES(outq == 0, _ret);

	struct sockaddr_un addr;
	memset(&addr, 0, sizeof(addr));
	addr.sun_family = AF_UNIX;
	memcpy(addr.sun_path + 1, "unix_ioctl_listen", 17);
	socklen_t alen =
		(socklen_t)(offsetof(struct sockaddr_un, sun_path) + 1 + 17);
	TEST_SUCC(bind(init_sock, (struct sockaddr *)&addr, alen));
	TEST_SUCC(listen(init_sock, 1));
	TEST_ERRNO(ioctl(init_sock, TIOCINQ, &inq), EINVAL);
	TEST_SUCC(ioctl(init_sock, TIOCOUTQ, &outq));
	TEST_RES(outq == 0, _ret);
	TEST_SUCC(close(init_sock));

	int sv[2];
	TEST_SUCC(socketpair(AF_UNIX, SOCK_STREAM, 0, sv));
	TEST_RES(send(sv[0], "hello", 5, 0), _ret == 5);
	TEST_SUCC(ioctl(sv[1], TIOCINQ, &inq));
	TEST_RES(inq == 5, _ret);
	TEST_SUCC(ioctl(sv[0], TIOCOUTQ, &outq));
	TEST_RES(outq == 5, _ret);

	char buf[8];
	TEST_RES(recv(sv[1], buf, sizeof(buf), 0), _ret == 5);
	TEST_SUCC(ioctl(sv[1], TIOCINQ, &inq));
	TEST_RES(inq == 0, _ret);
	TEST_SUCC(ioctl(sv[0], TIOCOUTQ, &outq));
	TEST_RES(outq == 0, _ret);
	TEST_ERRNO(ioctl(sv[1], TIOCINQ, NULL), EFAULT);
	TEST_SUCC(close(sv[0]));
	TEST_SUCC(close(sv[1]));

	int sq[2];
	TEST_SUCC(socketpair(AF_UNIX, SOCK_SEQPACKET, 0, sq));
	TEST_RES(send(sq[0], "pq", 2, 0), _ret == 2);
	TEST_SUCC(ioctl(sq[1], TIOCINQ, &inq));
	TEST_RES(inq == 2, _ret);
	TEST_SUCC(ioctl(sq[0], TIOCOUTQ, &outq));
	TEST_RES(outq == 2, _ret);
	TEST_RES(recv(sq[1], buf, sizeof(buf), 0), _ret == 2);
	TEST_SUCC(close(sq[0]));
	TEST_SUCC(close(sq[1]));

	int dv[2];
	TEST_SUCC(socketpair(AF_UNIX, SOCK_DGRAM, 0, dv));
	TEST_RES(send(dv[0], "ab", 2, 0), _ret == 2);
	TEST_RES(send(dv[0], "cde", 3, 0), _ret == 3);
	TEST_SUCC(ioctl(dv[1], TIOCINQ, &inq));
	TEST_RES(inq == 2, _ret);
	int fionread = -1;
	TEST_SUCC(ioctl(dv[1], FIONREAD, &fionread));
	TEST_RES(fionread == 2, _ret);
	TEST_RES(recv(dv[1], buf, sizeof(buf), 0), _ret == 2);
	TEST_SUCC(ioctl(dv[1], TIOCINQ, &inq));
	TEST_RES(inq == 3, _ret);
	TEST_SUCC(ioctl(dv[0], TIOCOUTQ, &outq));
	TEST_RES(outq == 0, _ret);
	TEST_ERRNO(ioctl(dv[0], 0x543B, &inq), ENOTTY);
	TEST_SUCC(close(dv[0]));
	TEST_SUCC(close(dv[1]));
}
END_TEST()
