// SPDX-License-Identifier: MPL-2.0

use ostd::mm::VmIo;

use super::SyscallReturn;
use crate::{
    ipc::{
        IpcControlCmd, IpcId,
        semaphore::system_v::{
            PermissionMode,
            sem::Semaphore,
            sem_set::{SEMAEM, SEMMNI, SEMMNS, SEMMSL, SEMOPM, SEMVMX},
        },
    },
    prelude::*,
    process::Pid,
};

#[repr(C)]
#[derive(Clone, Copy, Debug, Pod)]
struct CSemInfo {
    semmap: i32,
    semmni: i32,
    semmns: i32,
    semmnu: i32,
    semmsl: i32,
    semopm: i32,
    semume: i32,
    semusz: i32,
    semvmx: i32,
    semaem: i32,
}

pub(super) fn sys_semctl(
    semid: i32,
    semnum: i32,
    op: i32,
    arg: Vaddr,
    ctx: &Context,
) -> Result<SyscallReturn> {
    let cmd = IpcControlCmd::try_from(op)?;

    if matches!(cmd, IpcControlCmd::IPC_INFO | IpcControlCmd::SEM_INFO) {
        let ns_proxy = ctx.thread_local.borrow_ns_proxy();
        let ipc_ns = ns_proxy.ipc_ns();
        let (active_sets, total_sems, max_id) = ipc_ns.sem_info_stats();
        let info = CSemInfo {
            semmap: SEMMNS as i32,
            semmni: SEMMNI as i32,
            semmns: SEMMNS as i32,
            semmnu: SEMMNS as i32,
            semmsl: SEMMSL as i32,
            semopm: SEMOPM as i32,
            semume: SEMOPM as i32,
            semusz: if matches!(cmd, IpcControlCmd::SEM_INFO) {
                active_sets as i32
            } else {
                20
            },
            semvmx: SEMVMX,
            semaem: if matches!(cmd, IpcControlCmd::SEM_INFO) {
                total_sems as i32
            } else {
                SEMAEM
            },
        };
        ctx.user_space().write_val(arg, &info)?;
        return Ok(SyscallReturn::Return(max_id as isize));
    }

    let Ok(semid) = IpcId::try_from(semid.cast_unsigned()) else {
        return Err(errno!(EINVAL, "non-positive semaphore IDs are invalid"));
    };

    debug!(
        "semctl: semid = {:?}, semnum = {}, cmd = {:?}, arg = {:x}",
        semid, semnum, cmd, arg
    );

    let ns_proxy = ctx.thread_local.borrow_ns_proxy();
    let ipc_ns = ns_proxy.ipc_ns();

    match cmd {
        IpcControlCmd::IPC_RMID => {
            ipc_ns.remove_sem_set(semid, ctx.posix_thread)?;
        }
        IpcControlCmd::IPC_STAT => {
            ipc_ns.with_sem_set(semid, PermissionMode::READ, |sem_set| {
                let semid_ds = sem_set.semid_ds();
                Ok(ctx.user_space().write_val(arg as Vaddr, &semid_ds)?)
            })?;
        }
        IpcControlCmd::IPC_INFO | IpcControlCmd::SEM_INFO => unreachable!(),
        IpcControlCmd::SEM_GETPID => {
            fn sem_pid(sem: &Semaphore) -> Pid {
                sem.latest_modified_pid()
            }
            let pid: Pid = ipc_ns.with_sem_set(semid, PermissionMode::READ, |sem_set| {
                sem_set.get(semnum as usize, sem_pid)
            })?;

            return Ok(SyscallReturn::Return(pid as isize));
        }
        IpcControlCmd::SEM_GETVAL => {
            fn sem_val(sem: &Semaphore) -> i32 {
                sem.val()
            }
            let val: i32 = ipc_ns.with_sem_set(semid, PermissionMode::READ, |sem_set| {
                sem_set.get(semnum as usize, sem_val)
            })?;

            return Ok(SyscallReturn::Return(val as isize));
        }
        IpcControlCmd::SEM_GETNCNT => {
            let cnt: usize = ipc_ns.with_sem_set(semid, PermissionMode::READ, |sem_set| {
                sem_set.pending_decrease_count(semnum as usize)
            })?;

            return Ok(SyscallReturn::Return(cnt as isize));
        }
        IpcControlCmd::SEM_GETZCNT => {
            let cnt: usize = ipc_ns.with_sem_set(semid, PermissionMode::READ, |sem_set| {
                sem_set.pending_zero_count(semnum as usize)
            })?;

            return Ok(SyscallReturn::Return(cnt as isize));
        }
        IpcControlCmd::SEM_SETVAL => {
            // In `SEM_SETVAL`, the argument is parsed as an `i32`.
            let val = arg as i32;

            ipc_ns.with_sem_set(semid, PermissionMode::ALTER, |sem_set| {
                sem_set.setval(semnum as usize, val, ctx.process.pid())
            })?;
        }
    }

    Ok(SyscallReturn::Return(0))
}
