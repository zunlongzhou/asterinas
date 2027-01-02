// SPDX-License-Identifier: MPL-2.0

#include <errno.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../common/test.h"

FN_TEST(unix_dgram_and_seqpacket_reject_msg_oob)
{
	int dv[2];
	TEST_SUCC(socketpair(AF_UNIX, SOCK_DGRAM, 0, dv));

	char ch = 'x';
	TEST_ERRNO(send(dv[0], &ch, 1, MSG_OOB), EOPNOTSUPP);
	TEST_ERRNO(recv(dv[1], &ch, 1, MSG_OOB | MSG_DONTWAIT), EOPNOTSUPP);
	TEST_SUCC(close(dv[0]));
	TEST_SUCC(close(dv[1]));

	int sq[2];
	TEST_SUCC(socketpair(AF_UNIX, SOCK_SEQPACKET, 0, sq));
	TEST_ERRNO(send(sq[0], &ch, 1, MSG_OOB), EOPNOTSUPP);
	TEST_ERRNO(recv(sq[1], &ch, 1, MSG_OOB | MSG_DONTWAIT), EOPNOTSUPP);
	TEST_SUCC(close(sq[0]));
	TEST_SUCC(close(sq[1]));
}
END_TEST()
