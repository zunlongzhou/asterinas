// SPDX-License-Identifier: MPL-2.0

#include <errno.h>
#include <linux/netlink.h>
#include <sys/socket.h>
#include <unistd.h>

#include "../common/test.h"

#ifndef SO_DOMAIN
#define SO_DOMAIN 39
#endif

static int check_domain_val(int family, int type, int proto)
{
	int fd = socket(family, type, proto);
	if (fd < 0)
		return -1;
	int val = -1;
	socklen_t len = sizeof(val);
	int rc = getsockopt(fd, SOL_SOCKET, SO_DOMAIN, &val, &len);
	int saved = errno;
	close(fd);
	errno = saved;
	if (rc < 0 || len != sizeof(val))
		return -1;
	return val;
}

FN_TEST(getsockopt_so_domain)
{
	TEST_RES(check_domain_val(AF_UNIX, SOCK_STREAM, 0), _ret == AF_UNIX);
	TEST_RES(check_domain_val(AF_UNIX, SOCK_DGRAM, 0), _ret == AF_UNIX);
	TEST_RES(check_domain_val(AF_UNIX, SOCK_SEQPACKET, 0), _ret == AF_UNIX);
	TEST_RES(check_domain_val(AF_INET, SOCK_STREAM, 0), _ret == AF_INET);
	TEST_RES(check_domain_val(AF_INET, SOCK_DGRAM, 0), _ret == AF_INET);
	TEST_RES(check_domain_val(AF_INET6, SOCK_STREAM, 0), _ret == AF_INET6);
	TEST_RES(check_domain_val(AF_NETLINK, SOCK_RAW, NETLINK_ROUTE),
		 _ret == AF_NETLINK);
	int s = TEST_SUCC(socket(AF_UNIX, SOCK_STREAM, 0));
	int ro_val = AF_UNIX;
	TEST_ERRNO(setsockopt(s, SOL_SOCKET, SO_DOMAIN, &ro_val,
			      sizeof(ro_val)),
		   ENOPROTOOPT);
	TEST_SUCC(close(s));
}
END_TEST()
