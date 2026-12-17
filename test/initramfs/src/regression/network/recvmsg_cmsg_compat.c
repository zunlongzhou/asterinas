// SPDX-License-Identifier: MPL-2.0

#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include "../../common/test.h"

FN_TEST(recvmsg_cmsg_compat)
{
	int sv[2];
	char b = 'a', rb = 0;
	struct iovec iov = { &rb, 1 };
	struct msghdr msg;
	memset(&msg, 0, sizeof(msg));
	msg.msg_iov = &iov;
	msg.msg_iovlen = 1;

	TEST_SUCC(socketpair(AF_UNIX, SOCK_DGRAM, 0, sv));
	TEST_RES(write(sv[0], &b, 1), _ret == 1);
	TEST_ERRNO(recvmsg(sv[1], &msg, (int)0x80000000U), EINVAL);
	TEST_SUCC(close(sv[0]));
	TEST_SUCC(close(sv[1]));
}
END_TEST()
