//===================================================================================================================
//
//  error.h -- Posix error codes, provided by Grok
//
//        Copyright (c)  2025      -- Adam Clark; See LICENSE.md
//
//  This header defines standard POSIX error codes as specified in
//  IEEE Std 1003.1-2017 (POSIX.1-2017). These are negative integer
//  values used to indicate error conditions in system calls and
//  internal kernel functions.
//
// -----------------------------------------------------------------------------------------------------------------
//
//     Date      Tracker  Version  Pgmr  Description
//  -----------  -------  -------  ----  ---------------------------------------------------------------------------
//  2025-Sep-28   #632     0.0.0   ADCL  Initial version
//
//===================================================================================================================




#define E2BIG           (7)    /* Argument list too long */
#define EACCES          (13)   /* Permission denied */
#define EADDRINUSE      (98)   /* Address already in use */
#define EADDRNOTAVAIL   (99)   /* Cannot assign requested address */
#define EAFNOSUPPORT    (97)   /* Address family not supported */
#define EAGAIN          (11)   /* Resource temporarily unavailable */
#define EALREADY        (114)  /* Operation already in progress */
#define EBADF           (9)    /* Bad file descriptor */
#define EBADMSG         (74)   /* Bad message */
#define EBUSY           (16)   /* Device or resource busy */
#define ECANCELED       (125)  /* Operation canceled */
#define ECHILD          (10)   /* No child processes */
#define ECONNABORTED    (103)  /* Connection aborted */
#define ECONNREFUSED    (111)  /* Connection refused */
#define ECONNRESET      (104)  /* Connection reset */
#define EDEADLK         (35)   /* Resource deadlock avoided */
#define EDESTADDRREQ    (89)   /* Destination address required */
#define EDOM            (33)   /* Numerical argument out of domain */
#define EDQUOT          (122)  /* Disk quota exceeded */
#define EEXIST          (17)   /* File exists */
#define EFAULT          (14)   /* Bad address */
#define EFBIG           (27)   /* File too large */
#define EHOSTUNREACH    (113)  /* Host is unreachable */
#define EIDRM           (43)   /* Identifier removed */
#define EILSEQ          (84)   /* Invalid or incomplete multibyte or wide character */
#define EINPROGRESS     (115)  /* Operation in progress */
#define EINTR           (4)    /* Interrupted system call */
#define EINVAL          (22)   /* Invalid argument */
#define EIO             (5)    /* Input/output error */
#define EISCONN         (106)  /* Socket is connected */
#define EISDIR          (21)   /* Is a directory */
#define ELOOP           (40)   /* Too many levels of symbolic links */
#define EMFILE          (24)   /* Too many open files */
#define EMLINK          (31)   /* Too many links */
#define EMSGSIZE        (90)   /* Message too long */
#define EMULTIHOP       (72)   /* Multihop attempted */
#define ENAMETOOLONG    (36)   /* Filename too long */
#define ENETDOWN        (100)  /* Network is down */
#define ENETRESET       (102)  /* Network dropped connection on reset */
#define ENETUNREACH     (101)  /* Network is unreachable */
#define ENFILE          (23)   /* Too many open files in system */
#define ENOBUFS         (105)  /* No buffer space available */
#define ENODATA         (61)   /* No message is available */
#define ENODEV          (19)   /* No such device */
#define ENOENT          (2)    /* No such file or directory */
#define ENOEXEC         (8)    /* Exec format error */
#define ENOLCK          (77)   /* No locks available */
#define ENOLINK         (67)   /* Link has been severed */
#define ENOMEM          (12)   /* Cannot allocate memory */
#define ENOMSG          (42)   /* No message of desired type */
#define ENOPROTOOPT     (92)   /* Protocol not available */
#define ENOSPC          (28)   /* No space left on device */
#define ENOSR           (63)   /* No stream resources */
#define ENOSTR          (60)   /* Not a stream */
#define ENOSYS          (38)   /* Function not implemented */
#define ENOTCONN        (107)  /* Socket is not connected */
#define ENOTDIR         (20)   /* Not a directory */
#define ENOTEMPTY       (39)   /* Directory not empty */
#define ENOTRECOVERABLE (131)  /* State not recoverable */
#define ENOTSOCK        (88)   /* Not a socket */
#define ENOTSUP         (95)   /* Operation not supported */
#define ENOTTY          (25)   /* Inappropriate ioctl for device */
#define ENXIO           (6)    /* No such device or address */
#define EOPNOTSUPP      (95)   /* Operation not supported on socket (alias for ENOTSUP) */
#define EOVERFLOW       (75)   /* Value too large for defined data type */
#define EOWNERDEAD      (130)  /* Owner died */
#define EPERM           (1)    /* Operation not permitted */
#define EPIPE           (32)   /* Broken pipe */
#define EPROTO          (71)   /* Protocol error */
#define EPROTONOSUPPORT (93)   /* Protocol not supported */
#define EPROTOTYPE      (91)   /* Protocol wrong type for socket */
#define ERANGE          (34)   /* Numerical result out of range */
#define EROFS           (30)   /* Read-only file system */
#define ESPIPE          (29)   /* Illegal seek */
#define ESRCH           (3)    /* No such process */
#define ESTALE          (116)  /* Stale file handle */
#define ETIME           (62)   /* Timer expired */
#define ETIMEDOUT       (110)  /* Connection timed out */
#define ETXTBSY         (26)   /* Text file busy */
#define EWOULDBLOCK     (11)   /* Operation would block (alias for EAGAIN) */
#define EXDEV           (18)   /* Invalid cross-device link */


