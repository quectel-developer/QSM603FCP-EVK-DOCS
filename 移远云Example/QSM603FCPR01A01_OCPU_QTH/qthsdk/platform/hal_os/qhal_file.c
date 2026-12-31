#include "qhal_errorCode.h"
#include "qhal_file.h"
#include <sys/stat.h>
#include <unistd.h>
oprt_ret Qhal_file_init(void)
{
    return OPRT_OK;
}

Qhal_file_t Qhal_file_open(const char *path, qint32_t flags)
{
    char mode[4] = {0};
    if ((flags&0xff00) == QHAL_O_CREAT)
    {
        mode[0] = 'w';
        mode[1] = 'b';
        mode[2] = '+';
    }
    else if ((flags&0x00ff) == QHAL_O_RDONLY)
    {
        mode[0] = 'r';
        mode[1] = 'b';
    }
    else if ((flags&0x00ff) == QHAL_O_WRONLY)
    {
        mode[0] = 'w';
        mode[1] = 'b';
    }
    else if ((flags&0x00ff) == QHAL_O_RDWR)
    {
        mode[0] = 'r';
        mode[1] = 'b';
        mode[2] = '+';
    }
    else
    {
        return QHAL_FILE_INVALID;
    }
    return fopen(path, mode);
}

oprt_ret Qhal_file_close(Qhal_file_t file)
{
    if (0 != fclose(file))
    {
        return OPRT_FILE_CLOSE_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_file_read(Qhal_file_t file, void *buf, quint32_t len)
{
    return (oprt_ret)fread(buf, 1, len, file);
}

oprt_ret Qhal_file_write(Qhal_file_t file, void *buf, quint32_t len)
{
    return (oprt_ret)fwrite(buf, 1, len, file);
}

oprt_ret Qhal_file_remove(const char *path)
{
    if (0 != remove(path))
    {
        return OPRT_FILE_REMOVE_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_file_seek(Qhal_file_t file, qint64_t offs, qint32_t whence)
{
    int whence_io;
    switch (whence)
    {
    case QHAL_SEEK_SET:
        whence_io = SEEK_SET;
        break;
    case QHAL_SEEK_CUR:
        whence_io = SEEK_CUR;
        break;
    case QHAL_SEEK_END:
        whence_io = SEEK_END;
        break;
    default:
        return OPRT_INVALID_PARM;
    }
    if (0 != fseek(file, offs, whence_io))
    {
        return OPRT_FILE_SEEK_FAILED;
    }
    return OPRT_OK;
}

oprt_ret Qhal_file_tell(Qhal_file_t file)
{
    oprt_ret ret = (oprt_ret)ftell(file);
    if(ret < 0)
    {
        return OPRT_FILE_TELL_FAILED;
    }
    return ret;
}

oprt_ret Qhal_file_getSize(const char *filepath)
{
    struct stat statbuf;
    if (stat(filepath, &statbuf) != 0)
        return OPRT_FILE_GETSIZE_FAILED;
    return statbuf.st_size;
}
oprt_ret Qhal_file_access(const char *filepath, qint32_t mode)
{
    int mode_io = 0;
    if (mode & QHAL_ACCESS_F_OK)
    {
        mode_io |= F_OK;
    }
    if (mode & QHAL_ACCESS_R_OK)
    {
        mode_io |= R_OK;
    }
    if (mode & QHAL_ACCESS_W_OK)
    {
        mode_io |= W_OK;
    }
    if (mode & QHAL_ACCESS_X_OK)
    {
        mode_io |= X_OK;
    }
    if (0 != access(filepath, mode_io))
    {
        return OPRT_FILE_ACCESS_FAILED;
    }
    return OPRT_OK;
}