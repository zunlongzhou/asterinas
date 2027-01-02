// SPDX-License-Identifier: MPL-2.0

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../common/test.h"

FN_TEST(datagram_connect_af_unspec_dissolves_association)
{
	struct sockaddr unspec = { .sa_family = AF_UNSPEC };

	/* Unconnected UDP connect(AF_UNSPEC) succeeds cleanly; bind/sendto reject AF_UNSPEC. */
	int ufd = TEST_SUCC(socket(AF_INET, SOCK_DGRAM, 0));
	TEST_ERRNO(bind(ufd, &unspec, sizeof(unspec)), EAFNOSUPPORT);
	TEST_ERRNO(sendto(ufd, "hi", 2, 0, &unspec, sizeof(unspec)),
		   EAFNOSUPPORT);
	TEST_ERRNO(connect(ufd, &unspec, 1), EINVAL);
	TEST_SUCC(connect(ufd, &unspec, sizeof(unspec)));

	struct sockaddr_in dst = {
		.sin_family = AF_INET,
		.sin_port = htons(12345),
		.sin_addr = { .s_addr = htonl(INADDR_LOOPBACK) },
	};
	TEST_SUCC(connect(ufd, (struct sockaddr *)&dst, sizeof(dst)));
	socklen_t dlen = sizeof(dst);
	TEST_SUCC(getpeername(ufd, (struct sockaddr *)&dst, &dlen));

	TEST_SUCC(connect(ufd, &unspec, sizeof(unspec)));
	dlen = sizeof(dst);
	TEST_ERRNO(getpeername(ufd, (struct sockaddr *)&dst, &dlen), ENOTCONN);
	TEST_ERRNO(send(ufd, "hi", 2, 0), EDESTADDRREQ);
	/* Can still query local address and reconnect after AF_UNSPEC. */
	dlen = sizeof(dst);
	TEST_SUCC(getsockname(ufd, (struct sockaddr *)&dst, &dlen));
	TEST_SUCC(close(ufd));

	/* UNIX datagram socketpair dissolves peer association on AF_UNSPEC. */
	int sv[2];
	TEST_SUCC(socketpair(AF_UNIX, SOCK_DGRAM, 0, sv));
	TEST_SUCC(connect(sv[0], &unspec, sizeof(unspec)));

	struct sockaddr peer;
	socklen_t plen = sizeof(peer);
	TEST_ERRNO(getpeername(sv[0], &peer, &plen), ENOTCONN);
	TEST_ERRNO(send(sv[0], "hi", 2, 0), ENOTCONN);

	TEST_SUCC(close(sv[0]));
	TEST_SUCC(close(sv[1]));
}
END_TEST()
