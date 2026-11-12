/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * examples/lldp_example/lldp_priv_stubs.c
 *
 * Link-time stubs for the OS services upstream lldpd expects.
 *
 * Upstream code that IS compiled (src/daemon/lldpd.c, interfaces.c, ...) still
 * references functions of the parts that are NOT built: privilege separation
 * (priv_*), processes (pipe, vfork, execvp, ...), and the control socket
 * (ctl_create, ...).  This file satisfies the linker.  Calls either do nothing,
 * return a constant, or fail with ENOSYS.  None of them is on a working path.
 *
 * Two entries do real work:
 *   priv_gethostname()   returns LLDP_BOARD_SYSTEM_NAME (System Name TLV)
 *   _gettimeofday()      newlib hook behind time(): seconds since boot, taken
 *                        from lldp_pal_tick_ms().  lldpd uses it to age out
 *                        neighbors, so without it nothing would expire.
 *
 * Nothing here depends on FreeRTOS.
 */

#include <string.h>
#include <errno.h>
#include <stdarg.h>

/* lldpd daemon internal API */
#include "daemon/lldpd.h"

/* lldpd-structs for struct lldpd, struct lldpd_hardware, struct lldpd_port */
#include "lldpd-structs.h"

#include "lldp_board_config.h"
#include "lldp_pal.h"

/* -------------------------------------------------------------------------
 * priv_* stubs
 * ------------------------------------------------------------------------- */

void priv_init(void)
{
}

int priv_iface_description(const char *ifname, const char *description)
{
    (void)ifname;
    (void)description;
    return 0;
}

void priv_ctl_cleanup(const char *ctl_socket)
{
    (void)ctl_socket;
}

/*
 * priv_gethostname - return a static hostname for the FRDM-RT1186 board.
 * There is no hostname service on a microcontroller; return the board name
 * so that the chassis-name TLV is populated with a meaningful identifier.
 */
char *priv_gethostname(void)
{
    return (char *)LLDP_BOARD_SYSTEM_NAME;
}

void priv_wait(void)
{
}

int priv_iface_init(int index, char *iface)
{
    (void)index;
    (void)iface;
    errno = ENOSYS;
    return -1;
}

int asroot_iface_init_os(int ifindex, char *iface, int *ufd)
{
    (void)ifindex;
    (void)iface;
    (void)ufd;
    errno = ENOSYS;
    return -1;
}

int asroot_iface_description_os(const char *ifname, const char *description)
{
    (void)ifname;
    (void)description;
    return 0;
}

int asroot_iface_promisc_os(const char *ifname)
{
    (void)ifname;
    return 0;
}

int priv_snmp_socket(struct sockaddr_un *addr)
{
    (void)addr;
    errno = ENOSYS;
    return -1;
}

void interfaces_cleanup(struct lldpd *cfg)
{
    (void)cfg;
}

/* -------------------------------------------------------------------------
 * POSIX process management stubs
 * ------------------------------------------------------------------------- */

int pipe(int pipefd[2])
{
    (void)pipefd;
    errno = ENOSYS;
    return -1;
}

int vfork(void)
{
    errno = ENOSYS;
    return -1;
}

int dup2(int oldfd, int newfd)
{
    (void)oldfd;
    (void)newfd;
    errno = ENOSYS;
    return -1;
}

int execvp(const char *file, char *const argv[])
{
    (void)file;
    (void)argv;
    errno = ENOSYS;
    return -1;
}

int execl(const char *path, const char *arg, ...)
{
    (void)path;
    (void)arg;
    errno = ENOSYS;
    return -1;
}

int waitpid(int pid, int *status, int options)
{
    (void)pid;
    (void)status;
    (void)options;
    errno = ENOSYS;
    return -1;
}

int daemon(int nochdir, int noclose)
{
    (void)nochdir;
    (void)noclose;
    errno = ENOSYS;
    return -1;
}

#include <sys/time.h>

/* -------------------------------------------------------------------------
 * ctl_create / ctl_connect / ctl_cleanup stubs (control socket).
 *
 * ctl_create() returns a dummy positive fd so lldpd_main() does not abort.
 * The fd is never used: levent_loop() (PAL) does not register it.
 * ------------------------------------------------------------------------- */
#include "ctl.h"

#define FRTOS_CTL_DUMMY_FD  42

int ctl_create(const char *name)
{
    (void)name;
    return FRTOS_CTL_DUMMY_FD;
}

int ctl_connect(const char *name)
{
    (void)name;
    errno = ECONNREFUSED;
    return -1;
}

void ctl_cleanup(const char *name)
{
    (void)name;
}

/*
 * _gettimeofday - newlib syscall.  Overrides the libnosys stub so time(NULL)
 * returns the seconds since boot.  lldpd needs it to age out neighbors
 * (p_lastupdate + p_ttl) and to time-stamp changes.
 */
int _gettimeofday(struct timeval *tv, void *tz)
{
    (void)tz;
    if (tv != NULL)
    {
        uint32_t ms = lldp_pal_tick_ms();

        tv->tv_sec  = (time_t)(ms / 1000U);
        tv->tv_usec = (suseconds_t)((ms % 1000U) * 1000U);
    }
    return 0;
}
