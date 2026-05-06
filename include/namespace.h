/* Minimal stub for NetBSD libc internal namespace.h */
#pragma once

#include <assert.h>
#include <errno.h>
#include <stdlib.h>

/* __weak_alias is used for versioned symbol aliasing in NetBSD libc. */
#undef __weak_alias
#define __weak_alias(alias, sym)    /* nothing */

/* Internal diagnostic assert — maps to standard assert in non-debug builds. */
#define _DIAGASSERT(x)  assert(x)

/* BSD sticky-bit name */
#ifndef S_ISTXT
#define S_ISTXT S_ISVTX
#endif

/*
 * reallocarr: like reallocarray but stores result back through a pointer
 * and returns errno on failure (0 on success).
 */
static inline int
reallocarr(void *ptrp, size_t n, size_t size)
{
	void **pp = (void **)ptrp;
	void *p = reallocarray(*pp, n, size);
	if (p == NULL && n != 0 && size != 0)
		return errno;
	*pp = p;
	return 0;
}
