/* Linux compatibility implementations for NetBSD-specific functions */
#include <ctype.h>
#include <err.h>
#include <errno.h>
#include <grp.h>
#include <inttypes.h>
#include <pwd.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <bsd/vis.h>           /* VIS_* flags, vis() */

/* ---------- strlcpy / strlcat ------------------------------------------- */

size_t
strlcpy(char *dst, const char *src, size_t size)
{
	size_t len = strlen(src);
	if (size > 0) {
		size_t n = len < size - 1 ? len : size - 1;
		memcpy(dst, src, n);
		dst[n] = '\0';
	}
	return len;
}

size_t
strlcat(char *dst, const char *src, size_t size)
{
	size_t dlen = strnlen(dst, size);
	size_t slen = strlen(src);
	if (dlen == size)
		return dlen + slen;
	size_t n = slen < size - dlen - 1 ? slen : size - dlen - 1;
	memcpy(dst + dlen, src, n);
	dst[dlen + n] = '\0';
	return dlen + slen;
}

/* ---------- uid/gid name lookups ---------------------------------------- */

int
uid_from_user(const char *name, uid_t *uid)
{
	struct passwd *pw = getpwnam(name);
	if (pw == NULL)
		return -1;
	*uid = pw->pw_uid;
	return 0;
}

int
gid_from_group(const char *name, gid_t *gid)
{
	struct group *gr = getgrnam(name);
	if (gr == NULL)
		return -1;
	*gid = gr->gr_gid;
	return 0;
}

const char *
user_from_uid(uid_t uid, int nouser)
{
	static char buf[32];
	struct passwd *pw = getpwuid(uid);
	if (pw != NULL)
		return pw->pw_name;
	if (nouser)
		return NULL;
	snprintf(buf, sizeof(buf), "%u", (unsigned)uid);
	return buf;
}

const char *
group_from_gid(gid_t gid, int nogroup)
{
	static char buf[32];
	struct group *gr = getgrgid(gid);
	if (gr != NULL)
		return gr->gr_name;
	if (nogroup)
		return NULL;
	snprintf(buf, sizeof(buf), "%u", (unsigned)gid);
	return buf;
}

/* ---------- estrdup / ecalloc ------------------------------------------- */

char *
estrdup(const char *str)
{
	char *p = strdup(str);
	if (p == NULL)
		err(EXIT_FAILURE, "strdup");
	return p;
}

void *
ecalloc(size_t number, size_t size)
{
	void *p = calloc(number, size);
	if (p == NULL)
		err(EXIT_FAILURE, "calloc");
	return p;
}

/*
 * strsuftoll: convert a string with optional suffix to long long.
 * Suffixes: b/B=512, k/K=1024, m/M=1024^2, g/G=1024^3, t/T=1024^4.
 */
long long
strsuftoll(const char *desc, const char *val, long long lo, long long hi)
{
	long long result;
	char *ep;

	errno = 0;
	result = strtoll(val, &ep, 0);
	if (ep == val || errno == EINVAL)
		errx(EXIT_FAILURE, "%s: invalid value '%s'", desc, val);
	if (errno == ERANGE)
		errx(EXIT_FAILURE, "%s: value '%s' out of range", desc, val);

	switch (*ep) {
	case '\0':
		break;
	case 'b': case 'B':
		result *= 512LL;
		ep++;
		break;
	case 'k': case 'K':
		result *= 1024LL;
		ep++;
		break;
	case 'm': case 'M':
		result *= 1024LL * 1024;
		ep++;
		break;
	case 'g': case 'G':
		result *= 1024LL * 1024 * 1024;
		ep++;
		break;
	case 't': case 'T':
		result *= 1024LL * 1024 * 1024 * 1024;
		ep++;
		break;
	case 'p': case 'P':
		result *= 1024LL * 1024 * 1024 * 1024 * 1024;
		ep++;
		break;
	default:
		errx(EXIT_FAILURE, "%s: unknown suffix '%c' in '%s'",
		    desc, *ep, val);
	}
	if (*ep != '\0')
		errx(EXIT_FAILURE, "%s: invalid value '%s'", desc, val);
	if (result < lo)
		errx(EXIT_FAILURE, "%s: value '%s' is below minimum %lld",
		    desc, val, lo);
	if (result > hi)
		errx(EXIT_FAILURE, "%s: value '%s' exceeds maximum %lld",
		    desc, val, hi);
	return result;
}

/*
 * snprintb: format a bitmask value into a readable string.
 * fmt: first byte is display base (8=octal, 16=hex), then pairs of
 * (bit_position_byte, name_string) where names are delimited by
 * the next bit_position byte (values 1-32) or NUL.
 */
int
snprintb(char *buf, size_t buflen, const char *fmt, uint64_t val)
{
	int base = (unsigned char)*fmt++;
	char numbuf[32];
	size_t pos = 0, namelen;
	int first = 1;
	const char *name_start;

	if (base == 8)
		snprintf(numbuf, sizeof(numbuf), "%#" PRIo64, val);
	else if (base == 16)
		snprintf(numbuf, sizeof(numbuf), "%#" PRIx64, val);
	else
		snprintf(numbuf, sizeof(numbuf), "%" PRId64, val);

	pos = strlcpy(buf, numbuf, buflen);
	if (pos >= buflen)
		return (int)pos;

	while (*fmt) {
		int bit = (unsigned char)*fmt++;
		name_start = fmt;
		/* name ends at next bit-position byte (1-32) or NUL */
		while (*fmt && (unsigned char)*fmt > 32)
			fmt++;
		namelen = (size_t)(fmt - name_start);

		if (val & (1ULL << (bit - 1))) {
			char delim = first ? '<' : ',';
			if (pos < buflen)
				buf[pos++] = delim;
			first = 0;
			if (pos + namelen < buflen) {
				memcpy(buf + pos, name_start, namelen);
				pos += namelen;
			}
		}
	}

	if (!first && pos < buflen)
		buf[pos++] = '>';
	if (pos < buflen)
		buf[pos] = '\0';
	else
		buf[buflen - 1] = '\0';

	return (int)pos;
}

/* ---------- progname ---------------------------------------------------- */

static const char *progname_str;

void
setprogname(const char *name)
{
	const char *p = strrchr(name, '/');
	progname_str = p ? p + 1 : name;
}

const char *
getprogname(void)
{
	return progname_str ? progname_str : "";
}

/* ---------- strsvis ------------------------------------------------------- */

/*
 * strsvis: vis-encode src into dst, also encoding characters in extra.
 * Uses libbsd's per-character vis() for the encoding work.
 */
int
strsvis(char *dst, const char *src, int flag, const char *extra)
{
	char buf[16];
	char *d = dst;

	while (*src) {
		int need_encode = (extra && strchr(extra, (unsigned char)*src));
		int tmp_flag = flag;
		if (need_encode)
			tmp_flag |= VIS_SAFE; /* ensure it gets encoded */
		vis(buf, (unsigned char)*src, tmp_flag,
		    (unsigned char)*(src + 1));
		for (char *b = buf; *b; b++)
			*d++ = *b;
		src++;
	}
	*d = '\0';
	return (int)(d - dst);
}

/* ---------- setup_getid -------------------------------------------------- */

/*
 * setup_getid: BSD-specific custom user/group database; not supported on Linux.
 * The -N option will be rejected at runtime.
 */
int
setup_getid(const char *dir __attribute__((unused)))
{
	return 0;
}

/* Stub implementations of BSD file-flag functions (no-ops on Linux). */
char *
flags_to_string(unsigned long flags __attribute__((unused)),
    const char *def)
{
	return strdup(def ? def : "none");
}

int
string_to_flags(char **s __attribute__((unused)),
    unsigned long *flags, char **unrecog __attribute__((unused)))
{
	if (flags)
		*flags = 0;
	return 0;
}
