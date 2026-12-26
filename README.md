## Security Posture & Trade-offs (v0.1)

This project is a **best-effort, user-space sandboxing wrapper** for viewing PDFs with `zathura`. It reduces attack surface compared to running a PDF reader directly on the host, **not** a substitute for a VM or hardware-backed isolation.

### Strengths

- **TOCTOU-aware file opening (`O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC`):** Rejects symlinks at open time, avoids blocking on special files, and prevents unintended descriptor inheritance across `exec`.
- **Descriptor-backed validation (`fstat` + `pread`):** Verifies regular file status (`S_ISREG`), minimum size, header/object/EOF markers, and mounts the file read-only into the sandbox via `--ro-bind-data` instead of exposing the host path.
- **Namespace & capability isolation (`bwrap`):** Uses `--unshare-all`, `--cap-drop ALL`, `--new-session`, `--die-with-parent`, `--clearenv`, and read-only binds for system paths (`/usr`, `/lib`, `/lib64`, `/bin`, `/etc/fonts`, `/etc/ld.so.cache`).
- **X11 display separation (`Xephyr` + `MIT-MAGIC-COOKIE-1`):** On X11-only sessions, spawns a dedicated `Xephyr` instance with `-nolisten tcp`, a fresh `mkstemp` + `/dev/urandom` cookie, and best-effort `SIGINT`/`SIGTERM` cleanup.
- **Resource caps (`setrlimit`):** Applies baseline `RLIMIT_AS`, `RLIMIT_NPROC`, `RLIMIT_CPU`, `RLIMIT_CORE`, and `RLIMIT_NOFILE` limits before launching the viewer.

### Limitations & Known Risks (v0.1)

- **Wayland compositor trust boundary:** On Wayland, the host socket is `--ro-bind` mounted directly into the sandbox. Unlike X11 + `Xephyr`, there is no separate compositor isolation layer—security still depends on your compositor's protocol/security boundaries.
- **Seccomp placement & policy scope:** The current `libseccomp` filter is exported to a `memfd` and passed to `bwrap --seccomp`, using a denylist (`SCMP_ACT_ALLOW` with `EACCES` rules) rather than a strict allowlist tailored specifically to `zathura`. Policy/placement hardening is tracked for `v0.2`.
- **Heuristic PDF check:** Header, `0 obj`, and tail `%%EOF` checks can produce false negatives on valid/unusual PDFs and false positives on crafted files; they are sanity checks, not a malware scanner.
- **Signal cleanup & I/O edge cases:** `catchsignal` calls `kill()`/`unlink()` on global state (`std::string`), and `pread`/`write` calls do not explicitly loop on short reads/writes or `EINTR`.
- **Process-wide `RLIMIT_NPROC` & `RLIMIT_AS` tuning:** Depending on distro, GPU/Mesa drivers, and user-wide process counts, strict limits may cause unexpected failures on large PDFs.
