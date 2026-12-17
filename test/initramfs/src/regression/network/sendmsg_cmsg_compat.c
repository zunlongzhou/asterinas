// SPDX-License-Identifier: MPL-2.0

#include <errno.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../common/test.h"

#define MSG_CMSG_COMPAT_BIT ((int)0x80000000U)

FN_TEST(sendmsg_rejects_msg_cmsg_compat)
{
	int p[2];
	char c = 'x';
	struct iovec iov = { .iov_base = &c, .iov_len = 1 };
	struct msghdr msg;

	TEST_SUCC(socketpair(AF_UNIX, SOCK_STREAM, 0, p));
	memset(&msg, 0, sizeof(msg));
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;

	TEST_ERRNO(sendmsg(p[0], &msg, MSG_CMSG_COMPAT_BIT), EINVAL);
	TEST_ERRNO(sendmsg(-1, NULL, MSG_CMSG_COMPAT_BIT), EINVAL);
	TEST_RES(sendmsg(p[0], &msg, 0), _ret == 1);

	TEST_SUCC(close(p[0]));
	TEST_SUCC(close(p[1]));
}
END_TEST()
