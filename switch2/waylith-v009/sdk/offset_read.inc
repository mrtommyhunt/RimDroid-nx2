/* SPDX-License-Identifier: GPL-3.0-or-later
 * Appended INSIDE the pinned libounce FS driver, not a private ABI cast
 * from application code. Caller owns a live descriptor for the entire call;
 * no concurrent close/unmount. This is not general POSIX pread.
 */
ssize_t rdFsdevPreadOwned(int fd, void* buffer, size_t size, off_t offset)
{
  if (fd < 0) { errno=EBADF; return -1; }
  if (offset < 0 || size > 16*1024*1024 || (uint64_t)size > INT64_MAX-offset ||
      (!buffer && size)) { errno=EINVAL; return -1; }
  __handle* handle=__get_handle(fd);
  if (!handle || !handle->fileStruct) { errno=EBADF; return -1; }
  const devoptab_t* device=devoptab_list[handle->device];
  if (!device || device->read_r != fsdev_read) { errno=ENOTSUP; return -1; }
  const fsdev_file_t* file=handle->fileStruct;
  if ((file->flags & O_ACCMODE) != O_RDONLY) { errno=EACCES; return -1; }
  FsFile owned_view=file->fd; /* same service, lifetime remains with descriptor */
  size_t done=0;
  char chunk[4096];
  while(done<size) {
    size_t ask=size-done;
    if(ask>sizeof(chunk))ask=sizeof(chunk);
    u64 got=0;
    Result rc=fsFileRead(&owned_view,offset+(s64)done,chunk,ask,FsReadOption_None,&got);
    if(R_FAILED(rc) || got>ask) {
      errno=R_FAILED(rc)?fsdev_translate_error(rc):EIO;
      return done?(ssize_t)done:-1;
    }
    if(!got)break;
    memcpy((char*)buffer+done,chunk,(size_t)got);
    done+=(size_t)got;
  }
  return (ssize_t)done;
}
