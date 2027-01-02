// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

#include "../../common/test.h"

FN_TEST(sigaltstack_error_does_not_clobber_oss)
{
	stack_t saved, ss, oss;
	TEST_SUCC(sigaltstack(NULL, &saved));

	void *sp = malloc(SIGSTKSZ);
	CHECK_WITH(sp, _ret != NULL);

	oss.ss_sp = (void *)0x1234;
	oss.ss_size = 0x5678;
	oss.ss_flags = 0x77;

	ss.ss_sp = sp;
	ss.ss_size = 64;
	ss.ss_flags = 0;
	TEST_ERRNO(sigaltstack(&ss, &oss), ENOMEM);
	TEST_RES(oss.ss_sp == (void *)0x1234 && oss.ss_size == 0x5678 &&
				 oss.ss_flags == 0x77 ?
			 0 :
			 -1,
		 _ret == 0);

	ss.ss_size = SIGSTKSZ;
	ss.ss_flags = 0x1234;
	TEST_ERRNO(sigaltstack(&ss, &oss), EINVAL);
	TEST_RES(oss.ss_sp == (void *)0x1234 && oss.ss_size == 0x5678 &&
				 oss.ss_flags == 0x77 ?
			 0 :
			 -1,
		 _ret == 0);

	TEST_ERRNO(sigaltstack((const stack_t *)0x1, &oss), EFAULT);
	TEST_RES(oss.ss_sp == (void *)0x1234 && oss.ss_size == 0x5678 &&
				 oss.ss_flags == 0x77 ?
			 0 :
			 -1,
		 _ret == 0);

	ss.ss_flags = 0;
	TEST_SUCC(sigaltstack(&ss, &oss));
	TEST_SUCC(sigaltstack(&saved, NULL));
	free(sp);
}
END_TEST()
