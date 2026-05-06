/* Local shim for BSD <util.h> — not present in Linux glibc */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <err.h>

/* fparseln and FPARSELN_* still come from libbsd */
#include <bsd/libutil.h>

/* Functions provided in compat.c */
size_t      strlcpy(char *dst, const char *src, size_t size);
size_t      strlcat(char *dst, const char *src, size_t size);
int         uid_from_user(const char *name, uid_t *uid);
int         gid_from_group(const char *name, gid_t *gid);
const char *user_from_uid(uid_t uid, int nouser);
const char *group_from_gid(gid_t gid, int nogroup);
void        setprogname(const char *);
const char *getprogname(void);
long long   strsuftoll(const char *desc, const char *val, long long lo, long long hi);
int         snprintb(char *buf, size_t buflen, const char *fmt, uint64_t val);
char       *estrdup(const char *str);
void       *ecalloc(size_t number, size_t size);
char       *flags_to_string(unsigned long flags, const char *def);
int         string_to_flags(char **s, unsigned long *flags, char **unrecog);

/* strsvis: provided in compat.c to avoid depending on libbsd >= 0.9 */
int strsvis(char *dst, const char *src, int flag, const char *extra);

/* setmode/getmode: provided by setmode.c (from NetBSD libc) */
void *setmode(const char *mode_str);
mode_t getmode(const void *set, mode_t mode);
