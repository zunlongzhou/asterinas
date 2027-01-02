// SPDX-License-Identifier: MPL-2.0

#define _GNU_SOURCE
#include <errno.h>
#include <sys/ipc.h>
#include <sys/sem.h>

#include "../../common/test.h"

FN_TEST(semctl_ipc_info_and_sem_info)
{
	struct seminfo info;
	TEST_SUCC(semctl(0, 0, IPC_INFO, &info));
	TEST_RES(info.semmni > 0 && info.semmsl > 0 && info.semvmx > 0, _ret);
	TEST_ERRNO(semctl(-1, 0, GETVAL, 0), EINVAL);

	int id = TEST_SUCC(semget(IPC_PRIVATE, 2, IPC_CREAT | 0600));
	int max_idx = TEST_SUCC(semctl(0, 0, SEM_INFO, &info));
	TEST_RES(max_idx >= id, _ret);
	TEST_RES(info.semusz >= 1 && info.semaem >= 2, _ret);
	TEST_ERRNO(semctl(0, 0, IPC_INFO, NULL), EFAULT);
	TEST_ERRNO(semctl(0, 0, SEM_INFO, NULL), EFAULT);
	TEST_SUCC(semctl(id, 0, IPC_RMID));
}
END_TEST()
