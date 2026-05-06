/* Linux compatibility layer for NetBSD makefs */
#ifndef _NBTOOL_CONFIG_H_
#define _NBTOOL_CONFIG_H_

#define HAVE_NBTOOL_CONFIG_H 1

/* struct stat capability flags - Linux lacks several BSD extensions */
#define HAVE_STRUCT_STAT_ST_FLAGS    0
#define HAVE_STRUCT_STAT_ST_GEN      0
#define HAVE_STRUCT_STAT_ST_MTIMENSEC 0
#define HAVE_STRUCT_STAT_BIRTHTIME   0
#define HAVE_STRUCT_STATVFS_F_IOSIZE 0
#define HAVE_FSTATVFS                1
#define HAVE_NETDB_H                 1

/* BSD cdefs macros */
#ifndef __RCSID
#define __RCSID(x)          /* nothing */
#endif
#ifndef __KERNEL_RCSID
#define __KERNEL_RCSID(n,x) /* nothing */
#endif
#ifndef __dead
#define __dead              __attribute__((__noreturn__))
#endif
#ifndef __arraycount
#define __arraycount(a)     (sizeof(a) / sizeof((a)[0]))
#endif
#ifndef __printflike
#define __printflike(m,n)   __attribute__((format(printf, m, n)))
#endif
#ifndef __unused
#define __unused            __attribute__((__unused__))
#endif
#ifndef __inline
#define __inline            inline
#endif

/* BSD file flags - not supported on Linux, define as 0 */
#ifndef UF_SETTABLE
#define UF_SETTABLE   0x0000ffff
#define UF_NODUMP     0x00000001
#define UF_IMMUTABLE  0x00000002
#define UF_APPEND     0x00000004
#define UF_OPAQUE     0x00000008
#define SF_SETTABLE   0xffff0000
#define SF_ARCHIVED   0x00010000
#define SF_IMMUTABLE  0x00020000
#define SF_APPEND     0x00040000
#endif

/* sticky bit (BSD name vs Linux name) */
#ifndef S_ISTXT
#define S_ISTXT S_ISVTX
#endif

/* Pull in commonly needed headers that BSD libc drags in transitively */
#include <sys/types.h>        /* u_int, u_char, u_long, u_short */
#include <sys/time.h>
#include <sys/sysmacros.h>    /* makedev, major, minor */
#include <time.h>
#include <inttypes.h>

#include <pwd.h>
#include <grp.h>

/* TAILQ_FOREACH_SAFE is a BSD extension absent from glibc's <sys/queue.h> */
#include <sys/queue.h>
#ifndef TAILQ_FOREACH_SAFE
#define TAILQ_FOREACH_SAFE(var, head, field, tvar)  \
    for ((var) = TAILQ_FIRST((head));               \
        (var) && ((tvar) = TAILQ_NEXT((var), field), 1); \
        (var) = (tvar))
#endif

#endif /* _NBTOOL_CONFIG_H_ */
