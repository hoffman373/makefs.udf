# makefs.udf (UDF) — Linux port

`makefs.udf` is a NetBSD tool that creates filesystem images from a directory tree
without requiring root privileges. This is a Linux port of the NetBSD source,
with support trimmed to **UDF only**.

The original source lives in the NetBSD source tree under
`src/usr.sbin/makefs`. The UDF creation engine comes from
`src/sbin/newfs_udf` and `src/sys/fs/udf`; the specfile parser comes from
`src/usr.sbin/mtree`.

## Usage

```
makefs.udf [options] image-file directory [extra-directory ...]
```

### General options

| Flag | Meaning |
|------|---------|
| `-s size` | Set exact image size (e.g. `700m`, `4g`) |
| `-M size` | Minimum image size |
| `-m size` | Maximum image size |
| `-S bytes` | Sector size (default: 2048) |
| `-F specfile` | Apply an mtree(8) specfile to override file metadata |
| `-x` | Only include files listed in the specfile |
| `-T timestamp` | Set file timestamps (path to a file, or Unix epoch value) |
| `-r` | Replace existing files when merging extra directories |
| `-L` | Follow symbolic links |

### UDF options

| Flag | Meaning |
|------|---------|
| `-D type` | Disc type: `cdrom`, `dvdrom`, `bdrom`, `dvdram`, `bdre`, `disk`, `cdr`, `dvdr`, `bdr`, `bddl`, `bdxl`, `cdrw`, `dvdrw` |
| `-l label` | Logical volume label (volume name) |
| `-P id` | Disc ID: `[volset-name:]volume-name` |
| `-v ver` | Minimum UDF version (e.g. `2.01` or `0x201`) |
| `-V ver` | Maximum UDF version (e.g. `2.50` or `0x250`) |
| `-t hours` | Timezone offset in hours (e.g. `-5`) |
| `-p percent` | Minimum free metadata partition percentage (1–99) |
| `-c` | Perform surface check on rewritable media |
| `-k` | Force format on non-empty recordable media |

Blu-ray disc type sizes:

| Type | Layers | Capacity |
|------|--------|----------|
| `bdr` | SL | ~25 GB |
| `bddl` | DL | ~50 GB |
| `bdxl` | TL | ~100 GB |

Example — create a Blu-ray dual-layer UDF image:

```sh
./makefs.udf -D bddl -l "My Disc" output.udf /path/to/files
```

Verify the result:

```sh
file output.udf          # should report "UDF filesystem data"
```

Mount it (requires root or udisks2):

```sh
sudo mount -o loop output.udf /mnt
```

## Building on Linux

### Dependencies

- GCC (C11 or later)
- CMake 3.13 or later
- pkg-config (used to locate libbsd at link time)
- libbsd-dev (provides `fparseln`, `vis`/`unvis`)

On Debian/Ubuntu:

```sh
sudo apt-get install build-essential cmake pkg-config libbsd-dev
```

### Build

```sh
cmake -B build
cmake --build build
```

The binary is produced at `build/makefs.udf`.

### Install

```sh
sudo cmake --install build
```

This installs `makefs.udf` to `/usr/local/bin`.

### Clean

```sh
rm -rf build
```

## What was ported

The NetBSD BSD-make build system (`bsd.prog.mk`, `.include`) was replaced with
a `CMakeLists.txt`. All non-UDF filesystem backends (ffs, cd9660, chfs, v7fs,
msdos) were removed entirely. The following changes were made to get the
remaining code compiling on Linux glibc:

### Source files fetched from the NetBSD tree

These files are not part of the `usr.sbin/makefs` directory in NetBSD but are
pulled in via `.PATH` directives in the original BSD makefiles:

| File | NetBSD origin |
|------|---------------|
| `src/udf/udf_core.c` | `sbin/newfs_udf/` |
| `include/udf/udf_core.h` | `sbin/newfs_udf/` |
| `include/udf/newfs_udf.h` | `sbin/newfs_udf/` |
| `src/udf/udf_osta.c` | `sys/fs/udf/` |
| `include/udf/udf_osta.h` | `sys/fs/udf/` |
| `include/udf/ecma167-udf.h` | `sys/fs/udf/` |
| `include/udf/udf_bswap.h` | `sys/fs/udf/` |
| `include/udf/unicode.h` | `sbin/newfs_udf/` |
| `src/misc.c` | `usr.sbin/mtree/` |
| `src/spec.c` | `usr.sbin/mtree/` |
| `include/mtree.h` | `usr.sbin/mtree/` |
| `include/extern.h` | `usr.sbin/mtree/` |
| `src/pack_dev.c` | `sbin/mknod/` |
| `include/pack_dev.h` | `sbin/mknod/` |
| `src/setmode.c` | `lib/libc/gen/` |

### Compatibility layer

New files providing the Linux compat layer:

**`include/nbtool_config.h`** — Central cross-compilation header. Defines BSD
`<sys/cdefs.h>` macros absent from glibc: `__RCSID`, `__KERNEL_RCSID`,
`__dead`, `__arraycount`, `__printflike`, `__unused`. Defines BSD file-flag
constants (`UF_*`, `SF_*`) as zero (Linux has no equivalent), `S_ISTXT` as
`S_ISVTX`, `HAVE_STRUCT_STAT_ST_FLAGS 0` so code that accesses `st.st_flags`
is compiled out, and `TAILQ_FOREACH_SAFE` which is absent from glibc's
`<sys/queue.h>`. Pulls in `<sys/types.h>`, `<sys/time.h>`,
`<sys/sysmacros.h>`, `<inttypes.h>`, `<pwd.h>`, and `<grp.h>`.

**`include/util.h`** — Local replacement for BSD's `<util.h>` (not present in
glibc). Pulls in libbsd for `fparseln` and declares all functions implemented
in `compat.c`.

**`include/vis.h`** — Local shim so that `spec.c`'s `#include <vis.h>`
resolves to `<bsd/vis.h>` via the explicit `bsd/` prefix rather than relying
on the architecture-specific libbsd overlay include path.

**`include/namespace.h`** — Stub for a NetBSD libc-internal header required by
`setmode.c`. Provides `__weak_alias` (no-op), `_DIAGASSERT` (mapped to
`assert`), and `reallocarr` (wrapper around `reallocarray`).

**`src/compat.c`** — Implements all functions missing from glibc:

- `strlcpy` / `strlcat` — bounded string copy/concatenate
- `uid_from_user` / `gid_from_group` — look up uid/gid by name via POSIX `getpwnam`/`getgrnam`
- `user_from_uid` / `group_from_gid` — look up name by uid/gid via POSIX `getpwuid`/`getgrgid`
- `setprogname` / `getprogname` — program name tracking
- `estrdup` / `ecalloc` — `strdup`/`calloc` that call `err()` on failure
- `strsuftoll` — string with size suffix (`k`, `m`, `g`, `t`, `p`) to `long long`
- `snprintb` — bitmask formatter; used to print UDF format properties at startup
- `strsvis` — vis-encode a string, using libbsd's `vis()` per character
- `flags_to_string` / `string_to_flags` — BSD file-flag helpers; stubbed as no-ops (Linux has no `UF_*`/`SF_*` flags)
- `setup_getid` — stub returning 0; the `-N userdb-dir` option requires NetBSD-specific `pwcache_*` APIs not available on Linux

### Patches to upstream files

| File | Change |
|------|--------|
| `include/udf/udf_bswap.h` | Replaced `<machine/bswap.h>` and `<sys/bswap.h>` with Linux `<byteswap.h>` and `<endian.h>` inside an `#ifndef __NetBSD__` guard |
| `include/udf/udf_core.h` | Fixed the `ecma167-udf.h` include path; the original is relative to the NetBSD source tree root |
| `src/udf/udf_core.c` | Moved `error` and `class` variable declarations inside their `#if !HAVE_NBTOOL_CONFIG_H` blocks to eliminate unused-variable warnings |
| `src/makefs.c` | All non-UDF filesystem backends removed; UDF options promoted from `-o key=val` to direct flags; `-o` and `-t fs-type` removed; default filesystem type set to UDF |
| `src/udf.c` | Added `bddl` (~50 GB) and `bdxl` (~100 GB) disc types; default sector size changed to 2048; UDF 2.50 set as default minimum version for BD-R disc types with a warning if overridden |

### Not supported

- **`-N userdb-dir`** custom user/group database (requires NetBSD `pwcache_*`)
- **BSD file flags** (`chflags(1)` attributes) in mtree specfiles — parsed but silently ignored
