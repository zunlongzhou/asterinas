// SPDX-License-Identifier: MPL-2.0

use super::SyscallReturn;
use crate::{
    fs::{
        file::{
            StatusFlags,
            file_table::{RawFileDesc, get_file_fast},
            flock::{FlockItem, FlockType},
        },
        vfs::inode_ext::InodeExt,
    },
    prelude::*,
};

pub(super) fn sys_flock(raw_fd: RawFileDesc, ops: i32, ctx: &Context) -> Result<SyscallReturn> {
    debug!("flock: raw_fd: {}, ops: {:?}", raw_fd, ops);

    let mut file_table = ctx.thread_local.borrow_file_table_mut();
    let file = get_file_fast!(&mut file_table, raw_fd.try_into()?);
    if file.status_flags().contains(StatusFlags::O_PATH) {
        return Err(errno!(EBADF, "the file is opened as a path"));
    }

    let ops: FlockOps = FlockOps::from_i32(ops)?;
    if ops.contains(FlockOps::LOCK_UN) {
        if let Some(flock_list) = file
            .path()
            .inode()
            .fs_lock_context()
            .map(|c| c.flock_list())
        {
            flock_list.unlock(&**file);
        }
    } else {
        let is_nonblocking = ops.contains(FlockOps::LOCK_NB);
        let flock = FlockItem::new(&file, FlockType::from(ops));
        let flock_list = file.path().inode().fs_lock_context_or_init().flock_list();
        flock_list.set_lock(flock, is_nonblocking)?;
    }
    Ok(SyscallReturn::Return(0))
}

impl From<FlockOps> for FlockType {
    fn from(ops: FlockOps) -> Self {
        if ops.contains(FlockOps::LOCK_EX) {
            Self::ExclusiveLock
        } else if ops.contains(FlockOps::LOCK_SH) {
            Self::SharedLock
        } else {
            panic!("invalid flockops");
        }
    }
}

bitflags! {
    #[derive(Clone, Copy, Debug)]
    struct FlockOps: i32 {
        /// Shared lock
        const LOCK_SH = 1;
        /// Exclusive lock
        const LOCK_EX = 2;
        // Or'd with one of the above to prevent blocking
        const LOCK_NB = 4;
        // Remove lock
        const LOCK_UN = 8;
    }
}

impl FlockOps {
    fn from_i32(bits: i32) -> Result<Self> {
        if let Some(ops) = Self::from_bits(bits) {
            if ops.contains(Self::LOCK_SH) {
                if ops.contains(Self::LOCK_EX) || ops.contains(Self::LOCK_UN) {
                    return Err(errno!(EINVAL, "invalid operation"));
                }
            } else if ops.contains(Self::LOCK_EX) {
                if ops.contains(Self::LOCK_UN) {
                    return Err(errno!(EINVAL, "invalid operation"));
                }
            } else if !ops.contains(Self::LOCK_UN) {
                return Err(errno!(EINVAL, "invalid operation"));
            }
            Ok(ops)
        } else {
            Err(errno!(EINVAL, "invalid operation"))
        }
    }
}
