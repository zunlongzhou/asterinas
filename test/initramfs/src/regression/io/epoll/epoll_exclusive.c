// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <sys/epoll.h>
#include <unistd.h>

#include "../../common/test.h"

#ifndef EPOLLEXCLUSIVE
#define EPOLLEXCLUSIVE (1U << 28)
#endif

FN_TEST(epoll_exclusive_validation)
{
	int p1[2], p2[2];
	struct epoll_event ev;

	TEST_SUCC(pipe(p1));
	TEST_SUCC(pipe(p2));

	int epfd = TEST_SUCC(epoll_create1(0));
	int epfd2 = TEST_SUCC(epoll_create1(0));

	ev.events = EPOLLIN | EPOLLEXCLUSIVE | EPOLLET;
	ev.data.fd = p1[0];
	TEST_SUCC(epoll_ctl(epfd, EPOLL_CTL_ADD, p1[0], &ev));

	ev.events = EPOLLIN | EPOLLEXCLUSIVE;
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_MOD, p1[0], &ev), EINVAL);

	ev.events = EPOLLIN | EPOLLEXCLUSIVE | EPOLLONESHOT;
	ev.data.fd = p2[0];
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_ADD, p2[0], &ev), EINVAL);

	ev.events = EPOLLIN | EPOLLEXCLUSIVE;
	ev.data.fd = epfd2;
	TEST_ERRNO(epoll_ctl(epfd, EPOLL_CTL_ADD, epfd2, &ev), EINVAL);

	TEST_SUCC(close(epfd2));
	TEST_SUCC(close(epfd));
	TEST_SUCC(close(p1[0]));
	TEST_SUCC(close(p1[1]));
	TEST_SUCC(close(p2[0]));
	TEST_SUCC(close(p2[1]));
}
END_TEST()
