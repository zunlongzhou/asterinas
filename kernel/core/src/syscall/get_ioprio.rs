// SPDX-License-Identifier: MPL-2.0

use core::sync::atomic::Ordering;

use super::SyscallReturn;
use crate::{
    prelude::*,
    process::{ProcessGroup, Uid, pid_table::pid_table_mut, posix_thread::AsPosixThread},
    thread::{AsThread, Thread},
};

pub(super) enum IoPrioWho {
    Thread(Arc<Thread>),
    ProcessGroup(Arc<ProcessGroup>),
    /// The threads belong to the same user
    User(Vec<Arc<Thread>>),
}

impl IoPrioWho {
    const IOPRIO_WHO_PROCESS: u32 = 1;
    const IOPRIO_WHO_PGRP: u32 = 2;
    const IOPRIO_WHO_USER: u32 = 3;

    pub(super) fn from_which_and_who(which: u32, who: u32, ctx: &Context) -> Result<Self> {
        match which {
            Self::IOPRIO_WHO_PROCESS => {
                // In Linux, IOPRIO_WHO_PROCESS identifies a single thread by its TID
                let target_tid = if who == 0 {
                    ctx.posix_thread.tid()
                } else {
                    who
                };

                let thread = pid_table_mut()
                    .get_thread(target_tid)
                    .ok_or_else(|| errno!(ESRCH))?;
                Ok(Self::Thread(thread))
            }
            Self::IOPRIO_WHO_PGRP => {
                let pgid = if who == 0 { ctx.process.pgid() } else { who };
                let pgrp = pid_table_mut()
                    .get_process_group(&pgid)
                    .ok_or_else(|| errno!(ESRCH))?;
                Ok(Self::ProcessGroup(pgrp))
            }
            Self::IOPRIO_WHO_USER => {
                let target_uid = if who == 0 {
                    ctx.posix_thread.credentials().ruid()
                } else {
                    Uid::new(who)
                };
                let processes: Vec<_> = {
                    let pid_table = pid_table_mut();
                    pid_table.iter_processes().collect()
                };
                let mut threads = Vec::new();
                for process in processes {
                    let tasks = process.tasks().lock();
                    for task in tasks.as_slice() {
                        let Some(posix_thread) = task.as_posix_thread() else {
                            continue;
                        };
                        if posix_thread.credentials().ruid() == target_uid
                            && let Some(thread) = task.as_thread()
                        {
                            threads.push(thread.clone());
                        }
                    }
                }
                if threads.is_empty() {
                    return Err(errno!(ESRCH));
                }
                Ok(Self::User(threads))
            }
            _ => Err(errno!(EINVAL)),
        }
    }
}

fn best_ioprio(threads: impl Iterator<Item = Arc<Thread>>) -> Option<u32> {
    let mut found: Option<u32> = None;
    for thread in threads {
        let Some(posix_thread) = thread.as_posix_thread() else {
            continue;
        };
        let prio = posix_thread.io_priority().load(Ordering::Relaxed);
        found = Some(match found {
            None => prio,
            Some(0) => prio,
            Some(cur) if prio == 0 => cur,
            Some(cur) => cur.min(prio),
        });
    }
    found
}

pub(super) fn sys_ioprio_get(which: u32, who: u32, ctx: &Context) -> Result<SyscallReturn> {
    debug!("which = {}, who = {}", which, who);

    let ioprio_who = IoPrioWho::from_which_and_who(which, who, ctx)?;

    match ioprio_who {
        IoPrioWho::Thread(thread) => {
            let prio = thread
                .as_posix_thread()
                .ok_or_else(|| errno!(ESRCH))?
                .io_priority()
                .load(Ordering::Relaxed);
            Ok(SyscallReturn::Return(prio as _))
        }
        IoPrioWho::ProcessGroup(pgrp) => {
            let procs: Vec<_> = pgrp.lock().iter().collect();
            let mut threads = Vec::new();
            for proc_ in procs {
                for task in proc_.tasks().lock().as_slice() {
                    if let Some(thread) = task.as_thread() {
                        threads.push(thread.clone());
                    }
                }
            }
            let prio = best_ioprio(threads.into_iter()).ok_or_else(|| errno!(ESRCH))?;
            Ok(SyscallReturn::Return(prio as _))
        }
        IoPrioWho::User(threads) => {
            let prio = best_ioprio(threads.into_iter()).ok_or_else(|| errno!(ESRCH))?;
            Ok(SyscallReturn::Return(prio as _))
        }
    }
}
