/*
 * Copyright 2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * examples/lldp_example/lldp_shell.c
 *
 * lldpcli-like command line (lldpd 1.0.19) on the SDK shell component.
 *
 * Why it exists: on Linux you inspect and configure lldpd with `lldpcli`,
 * which talks to the daemon over a Unix socket.  There is no socket or second
 * process here, so this file reads and changes the lldpd data structures
 * directly, in the same task context as the shell, under lldp_pal_lock().
 *
 * What it shows: struct lldpd (configuration), struct lldpd_hardware (ports,
 * counters), struct lldpd_port (neighbors), struct lldpd_chassis.  It keeps no
 * state of its own; statistics are the lldpd counters h_tx_cnt, h_rx_cnt, ...
 *
 * How configuration works: a command sets the same fields as lldpd's
 * client.c would, then calls levent_update_now() / levent_send_now() so the
 * PAL poll loop rebuilds the local data or transmits at its next tick.
 *
 * Structure of this file: helpers (port lists, TLV id printing), show_*
 * functions, configure / unconfigure, command table (SHELL_COMMAND_DEFINE),
 * lldp_shell_init().
 *
 * Commands (same syntax and output labels as lldpcli):
 *   show neighbors [ports <list>] [summary|details]
 *   show interfaces [ports <list>] [summary|details]
 *   show chassis
 *   show statistics [ports <list>] [summary]
 *   show configuration
 *   configure lldp tx-interval <seconds>
 *   configure lldp tx-hold <n>
 *   configure lldp status <rx-and-tx|rx-only|tx-only|disabled>
 *   configure ports <list> lldp status <...>
 *   configure system hostname <name>
 *   configure system description <text>
 *   configure system chassisid <id>
 *   unconfigure system hostname|description|chassisid
 *   update | pause | resume
 *
 * The shell runs in the task created by the SDK shell component.  All lldpd
 * accesses are done with lldp_pal_lock() held.
 */

#include "lldp_shell.h"

#include "FreeRTOS.h"
#include "task.h"

#include "fsl_shell.h"

#include "lldp_board_config.h"
#include "lldp_pal.h"
#include "daemon/lldpd.h"
#include "lldpd-structs.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

extern serial_handle_t g_serialHandle;

#define LLDP_SHELL_PROMPT      "lldpcli> "
#define LLDP_SHELL_MAX_ARGS    (12)
#define LLDP_SHELL_RULE        "-------------------------------------------------------------------------------"

SDK_ALIGN(static uint8_t s_shell_buf[SHELL_HANDLE_SIZE], 4);
static shell_handle_t s_shell;

#define OUT(...) (void)SHELL_Printf(s_shell, __VA_ARGS__)

/* ---------------------------------------------------------------------------
 * Helpers
 * ------------------------------------------------------------------------ */
typedef enum { LEVEL_DEFAULT, LEVEL_SUMMARY, LEVEL_DETAILS } level_t;

static struct lldpd *s_cfg(void)
{
    if (g_lldp_cfg == NULL)
    {
        OUT("LLDP is not running yet.\r\n");
    }
    return g_lldp_cfg;
}

static bool s_streq(const char *a, const char *b)
{
    return strcmp(a, b) == 0;
}

/* Port list "swp0,swp2" or "0,2"; an empty list selects every port. */
static bool s_port_selected(const char *list, const struct lldpd_hardware *hw)
{
    char        tmp[64];
    char       *tok;
    char       *save = NULL;
    char        idx[8];

    if (list == NULL)
    {
        return true;
    }
    (void)snprintf(idx, sizeof(idx), "%d", hw->h_ifindex);
    (void)strlcpy(tmp, list, sizeof(tmp));
    for (tok = strtok_r(tmp, ",", &save); tok != NULL; tok = strtok_r(NULL, ",", &save))
    {
        if (s_streq(tok, hw->h_ifname) || s_streq(tok, idx))
        {
            return true;
        }
    }
    return false;
}

/* Parse "[ports <list>] [summary|details]" starting at argv[first]. */
static void s_parse_view(int argc, char **argv, int first, const char **ports,
                         level_t *level)
{
    int i;

    *ports = NULL;
    *level = LEVEL_DEFAULT;
    for (i = first; i < argc; i++)
    {
        if (s_streq(argv[i], "ports") && (i + 1 < argc))
        {
            *ports = argv[++i];
        }
        else if (s_streq(argv[i], "summary"))
        {
            *level = LEVEL_SUMMARY;
        }
        else if (s_streq(argv[i], "details"))
        {
            *level = LEVEL_DETAILS;
        }
    }
}

static void s_print_id(uint8_t subtype, const char *id, int len, bool chassis)
{
    static const char *const k_chassis[] = {"", "chassis", "ifalias", "port", "mac", "ip", "ifname", "local"};
    static const char *const k_port[]    = {"", "ifalias", "port", "mac", "ip", "ifname", "agent-circuit-id", "local"};
    const char *name = ((subtype >= 1U) && (subtype <= 7U)) ?
                       (chassis ? k_chassis[subtype] : k_port[subtype]) : "unknown";
    bool is_mac = (chassis && (subtype == LLDP_CHASSISID_SUBTYPE_LLADDR)) ||
                  (!chassis && (subtype == LLDP_PORTID_SUBTYPE_LLADDR));
    int i;

    OUT("%s: ", name);
    if ((id == NULL) || (len <= 0))
    {
        OUT("(none)");
    }
    else if (is_mac && (len == 6))
    {
        OUT("%02x:%02x:%02x:%02x:%02x:%02x", (uint8_t)id[0], (uint8_t)id[1],
            (uint8_t)id[2], (uint8_t)id[3], (uint8_t)id[4], (uint8_t)id[5]);
    }
    else
    {
        for (i = 0; i < len; i++)
        {
            OUT("%c", isprint((unsigned char)id[i]) ? id[i] : '.');
        }
    }
}

static void s_print_caps(const struct lldpd_chassis *ch)
{
    static const struct { uint16_t bit; const char *name; } k_caps[] = {
        {LLDP_CAP_OTHER, "Other"},   {LLDP_CAP_REPEATER, "Repeater"},
        {LLDP_CAP_BRIDGE, "Bridge"}, {LLDP_CAP_ROUTER, "Router"},
        {LLDP_CAP_WLAN, "Wlan"},     {LLDP_CAP_TELEPHONE, "Tel"},
        {LLDP_CAP_DOCSIS, "Docsis"}, {LLDP_CAP_STATION, "Station"},
        {LLDP_CAP_CVLAN, "CVLAN"},   {LLDP_CAP_SVLAN, "SVLAN"},
        {LLDP_CAP_TPMRCOMP, "TPMR"}};
    size_t i;

    for (i = 0U; i < sizeof(k_caps) / sizeof(k_caps[0]); i++)
    {
        if ((ch->c_cap_available & k_caps[i].bit) != 0U)
        {
            OUT("  Capability:   %s, %s\r\n", k_caps[i].name,
                ((ch->c_cap_enabled & k_caps[i].bit) != 0U) ? "on" : "off");
        }
    }
}

static void s_print_chassis(const struct lldpd_chassis *ch, level_t level)
{
    OUT("  ChassisID:    ");
    s_print_id(ch->c_id_subtype, ch->c_id, ch->c_id_len, true);
    OUT("\r\n");
    if (ch->c_name != NULL)
    {
        OUT("  SysName:      %s\r\n", ch->c_name);
    }
    if (level == LEVEL_SUMMARY)
    {
        return;
    }
    if (ch->c_descr != NULL)
    {
        OUT("  SysDescr:     %s\r\n", ch->c_descr);
    }
    s_print_caps(ch);
}

/* ---------------------------------------------------------------------------
 * show neighbors | interfaces | chassis | statistics | configuration
 * ------------------------------------------------------------------------ */
static void s_show_neighbors(const char *ports, level_t level)
{
    struct lldpd *cfg = s_cfg();
    struct lldpd_hardware *hw;
    struct lldpd_port *rp;

    if (cfg == NULL)
    {
        return;
    }
    OUT("%s\r\nLLDP neighbors:\r\n%s\r\n", LLDP_SHELL_RULE, LLDP_SHELL_RULE);
    lldp_pal_lock();
    TAILQ_FOREACH(hw, &cfg->g_hardware, h_entries)
    {
        if (!s_port_selected(ports, hw))
        {
            continue;
        }
        TAILQ_FOREACH(rp, &hw->h_rports, p_entries)
        {
            if (rp->p_hidden_in)
            {
                continue;
            }
            OUT("Interface:    %s, via: LLDP, RID: %d, Time: %lu s\r\n", hw->h_ifname,
                rp->p_chassis ? rp->p_chassis->c_index : 0,
                (unsigned long)(time(NULL) - rp->p_lastchange));
            if (rp->p_chassis != NULL)
            {
                OUT("  Chassis:\r\n");
                s_print_chassis(rp->p_chassis, level);
            }
            OUT("  Port:\r\n    PortID:     ");
            s_print_id(rp->p_id_subtype, rp->p_id, rp->p_id_len, false);
            OUT("\r\n");
            if (rp->p_descr != NULL)
            {
                OUT("    PortDescr:  %s\r\n", rp->p_descr);
            }
            if (level != LEVEL_SUMMARY)
            {
                OUT("    TTL:        %u\r\n", (unsigned)rp->p_ttl);
            }
            OUT("%s\r\n", LLDP_SHELL_RULE);
        }
    }
    lldp_pal_unlock();
}

static void s_show_interfaces(const char *ports, level_t level)
{
    struct lldpd *cfg = s_cfg();
    struct lldpd_hardware *hw;

    if (cfg == NULL)
    {
        return;
    }
    OUT("%s\r\nLLDP interfaces:\r\n%s\r\n", LLDP_SHELL_RULE, LLDP_SHELL_RULE);
    lldp_pal_lock();
    TAILQ_FOREACH(hw, &cfg->g_hardware, h_entries)
    {
        if (!s_port_selected(ports, hw))
        {
            continue;
        }
        OUT("Interface:    %s\r\n", hw->h_ifname);
        OUT("  Link:         %s\r\n", (hw->h_flags & IFF_RUNNING) ? "up" : "down");
        OUT("  Administrative status: %s\r\n",
            hw->h_lport.p_disable_rx ? (hw->h_lport.p_disable_tx ? "disabled" : "tx-only") :
            (hw->h_lport.p_disable_tx ? "rx-only" : "rx-and-tx"));
        if (level != LEVEL_SUMMARY)
        {
            OUT("  Chassis:\r\n");
            if (hw->h_lport.p_chassis != NULL)
            {
                s_print_chassis(hw->h_lport.p_chassis, level);
            }
            OUT("  Port:\r\n    PortID:     ");
            s_print_id(hw->h_lport.p_id_subtype, hw->h_lport.p_id, hw->h_lport.p_id_len, false);
            OUT("\r\n    PortDescr:  %s\r\n", hw->h_lport.p_descr ? hw->h_lport.p_descr : "");
            OUT("    MAC:        %02x:%02x:%02x:%02x:%02x:%02x\r\n", hw->h_lladdr[0],
                hw->h_lladdr[1], hw->h_lladdr[2], hw->h_lladdr[3], hw->h_lladdr[4],
                hw->h_lladdr[5]);
        }
        OUT("%s\r\n", LLDP_SHELL_RULE);
    }
    lldp_pal_unlock();
}

static void s_show_chassis(level_t level)
{
    struct lldpd *cfg = s_cfg();

    if (cfg == NULL)
    {
        return;
    }
    OUT("%s\r\nLocal chassis:\r\n%s\r\n", LLDP_SHELL_RULE, LLDP_SHELL_RULE);
    lldp_pal_lock();
    if (LOCAL_CHASSIS(cfg) != NULL)
    {
        OUT("Chassis:\r\n");
        s_print_chassis(LOCAL_CHASSIS(cfg), level);
    }
    lldp_pal_unlock();
    OUT("%s\r\n", LLDP_SHELL_RULE);
}

/* Counters shown by "show statistics".  A small struct on purpose: the shell
 * task stack is small, a local struct lldpd_hardware (hundreds of bytes) can
 * overflow it. */
typedef struct
{
    uint64_t tx;
    uint64_t rx;
    uint64_t discarded;
    uint64_t unrecognized;
    uint64_t ageout;
    uint64_t inserted;
    uint64_t deleted;
} stats_t;

static void s_stats_add(stats_t *sum, const struct lldpd_hardware *hw)
{
    sum->tx           += hw->h_tx_cnt;
    sum->rx           += hw->h_rx_cnt;
    sum->discarded    += hw->h_rx_discarded_cnt;
    sum->unrecognized += hw->h_rx_unrecognized_cnt;
    sum->ageout       += hw->h_ageout_cnt;
    sum->inserted     += hw->h_insert_cnt;
    sum->deleted      += hw->h_delete_cnt;
}

static void s_show_stats_line(const char *name, const stats_t *st)
{
    OUT("Interface:    %s\r\n", name);
    OUT("  Transmitted:  %lu\r\n", (unsigned long)st->tx);
    OUT("  Received:     %lu\r\n", (unsigned long)st->rx);
    OUT("  Discarded:    %lu\r\n", (unsigned long)st->discarded);
    OUT("  Unrecognized: %lu\r\n", (unsigned long)st->unrecognized);
    OUT("  Ageout:       %lu\r\n", (unsigned long)st->ageout);
    OUT("  Inserted:     %lu\r\n", (unsigned long)st->inserted);
    OUT("  Deleted:      %lu\r\n", (unsigned long)st->deleted);
}

static void s_show_statistics(const char *ports, level_t level)
{
    struct lldpd *cfg = s_cfg();
    struct lldpd_hardware *hw;
    stats_t sum = {0};

    if (cfg == NULL)
    {
        return;
    }
    OUT("%s\r\nLLDP statistics:\r\n%s\r\n", LLDP_SHELL_RULE, LLDP_SHELL_RULE);
    lldp_pal_lock();
    TAILQ_FOREACH(hw, &cfg->g_hardware, h_entries)
    {
        stats_t one = {0};

        if (!s_port_selected(ports, hw))
        {
            continue;
        }
        s_stats_add(&one, hw);
        s_stats_add(&sum, hw);
        if (level != LEVEL_SUMMARY)
        {
            s_show_stats_line(hw->h_ifname, &one);
            OUT("%s\r\n", LLDP_SHELL_RULE);
        }
    }
    lldp_pal_unlock();
    if (level == LEVEL_SUMMARY)
    {
        s_show_stats_line("(all)", &sum);
        OUT("%s\r\n", LLDP_SHELL_RULE);
    }
}

static void s_show_configuration(void)
{
    struct lldpd *cfg = s_cfg();

    if (cfg == NULL)
    {
        return;
    }
    lldp_pal_lock();
    OUT("%s\r\nConfiguration:\r\n%s\r\n", LLDP_SHELL_RULE, LLDP_SHELL_RULE);
    OUT("  Transmit delay:                 %d\r\n", cfg->g_config.c_tx_interval / 1000);
    OUT("  Transmit delay in milliseconds: %d\r\n", cfg->g_config.c_tx_interval);
    OUT("  Transmit hold:                  %d\r\n", cfg->g_config.c_tx_hold);
    OUT("  Maximum number of neighbors:    %d\r\n", cfg->g_config.c_max_neighbors);
    OUT("  Receive mode:                   %s\r\n", cfg->g_config.c_receiveonly ? "yes" : "no");
    OUT("  Override system name with:      %s\r\n", cfg->g_config.c_hostname ? cfg->g_config.c_hostname : "(NULL)");
    OUT("  Override description with:      %s\r\n", cfg->g_config.c_description ? cfg->g_config.c_description : "(NULL)");
    OUT("  Paused:                         %s\r\n", cfg->g_config.c_paused ? "yes" : "no");
    OUT("  LLDP agent type:                %d\r\n", cfg->g_config.c_lldp_agent_type);
    OUT("  LLDP portid subtype:            %d\r\n", cfg->g_config.c_lldp_portid_type);
    lldp_pal_unlock();
    OUT("%s\r\n", LLDP_SHELL_RULE);
}

/* ---------------------------------------------------------------------------
 * configure ...
 * ------------------------------------------------------------------------ */

/* Apply rx/tx status to the ports of the list (same as lldpcli). */
static bool s_set_status(const char *ports, const char *status)
{
    struct lldpd *cfg = s_cfg();
    struct lldpd_hardware *hw;
    int rx_off;
    int tx_off;

    if (cfg == NULL)
    {
        return false;
    }
    if (s_streq(status, "rx-and-tx"))      { rx_off = 0; tx_off = 0; }
    else if (s_streq(status, "rx-only"))   { rx_off = 0; tx_off = 1; }
    else if (s_streq(status, "tx-only"))   { rx_off = 1; tx_off = 0; }
    else if (s_streq(status, "disabled"))  { rx_off = 1; tx_off = 1; }
    else
    {
        OUT("Unknown status '%s' (rx-and-tx, rx-only, tx-only, disabled)\r\n", status);
        return false;
    }

    lldp_pal_lock();
    TAILQ_FOREACH(hw, &cfg->g_hardware, h_entries)
    {
        if (s_port_selected(ports, hw))
        {
            hw->h_lport.p_disable_rx = (uint8_t)rx_off;
            hw->h_lport.p_disable_tx = (uint8_t)tx_off;
        }
    }
    levent_update_now(cfg);
    lldp_pal_unlock();
    return true;
}

/* Recompute the TTL after a tx-interval / tx-hold change. */
static void s_update_ttl(struct lldpd *cfg)
{
    long ttl = ((long)cfg->g_config.c_tx_interval * cfg->g_config.c_tx_hold + 999L) / 1000L;

    cfg->g_config.c_ttl = (ttl > 65535L) ? 65535 : (int)ttl;
}

static bool s_set_number(const char *text, long min, long max, long *out)
{
    char *end = NULL;
    long  v   = strtol(text, &end, 10);

    if ((end == text) || (*end != '\0') || (v < min) || (v > max))
    {
        OUT("Value must be a number from %ld to %ld\r\n", min, max);
        return false;
    }
    *out = v;
    return true;
}

static void s_configure_lldp(struct lldpd *cfg, const char *ports, int argc, char **argv, int i)
{
    long v;

    if ((i + 1 >= argc))
    {
        OUT("Missing value\r\n");
        return;
    }
    if (s_streq(argv[i], "tx-interval") && s_set_number(argv[i + 1], 1, 3600, &v))
    {
        lldp_pal_lock();
        cfg->g_config.c_tx_interval = (int)(v * 1000L);
        s_update_ttl(cfg);
        levent_send_now(cfg); /* as client.c: send with the new interval */
        lldp_pal_unlock();
    }
    else if (s_streq(argv[i], "tx-hold") && s_set_number(argv[i + 1], 1, 100, &v))
    {
        lldp_pal_lock();
        cfg->g_config.c_tx_hold = (int)v;
        s_update_ttl(cfg);
        lldp_pal_unlock();
    }
    else if (s_streq(argv[i], "status"))
    {
        (void)s_set_status(ports, argv[i + 1]);
    }
    else if (!s_streq(argv[i], "tx-interval") && !s_streq(argv[i], "tx-hold"))
    {
        OUT("Unknown 'lldp' option '%s'\r\n", argv[i]);
    }
}

/* Join argv[from..] with spaces into dst. */
static void s_join(char *dst, size_t size, int argc, char **argv, int from)
{
    int i;

    dst[0] = '\0';
    for (i = from; i < argc; i++)
    {
        if (i > from)
        {
            (void)strlcat(dst, " ", size);
        }
        (void)strlcat(dst, argv[i], size);
    }
}

/*
 * Set or clear (unset) a string of the lldpd configuration and rebuild the
 * local chassis, exactly as client_handle_set_configuration() does for
 * "configure system hostname|description|chassisid" of lldpcli.
 */
static void s_configure_system(struct lldpd *cfg, int argc, char **argv, int i, bool unset)
{
    char   text[96];
    char **field;

    if ((i >= argc) || (!unset && (i + 1 >= argc)))
    {
        OUT("Missing value\r\n");
        return;
    }
    if (s_streq(argv[i], "hostname"))         { field = &cfg->g_config.c_hostname; }
    else if (s_streq(argv[i], "description")) { field = &cfg->g_config.c_description; }
    else if (s_streq(argv[i], "chassisid"))   { field = &cfg->g_config.c_cid_string; }
    else
    {
        OUT("Unknown 'system' option '%s' (hostname, description, chassisid)\r\n", argv[i]);
        return;
    }

    s_join(text, sizeof(text), argc, argv, i + 1);
    lldp_pal_lock();
    free(*field);
    if (unset)
    {
        /* Back to the default; for the description that is the board string. */
        *field = (field == &cfg->g_config.c_description) ? strdup(LLDP_BOARD_SYSTEM_DESC) : NULL;
    }
    else
    {
        *field = strdup(text);
    }
    if (field == &cfg->g_config.c_cid_string)
    {
        free(LOCAL_CHASSIS(cfg)->c_id); /* rebuilt by lldpd_update_localchassis() */
        LOCAL_CHASSIS(cfg)->c_id = NULL;
    }
    lldpd_update_localchassis(cfg);
    levent_update_now(cfg);
    lldp_pal_unlock();
}

static void s_configure(int argc, char **argv, bool unset)
{
    struct lldpd *cfg = s_cfg();
    const char *ports = NULL;
    int i = 1;

    if (cfg == NULL)
    {
        return;
    }
    if ((i + 1 < argc) && s_streq(argv[i], "ports"))
    {
        ports = argv[i + 1];
        i += 2;
    }
    if (i >= argc)
    {
        OUT("Usage: configure [ports <list>] lldp|system ...\r\n");
        return;
    }
    if (s_streq(argv[i], "lldp") && !unset)
    {
        s_configure_lldp(cfg, ports, argc, argv, i + 1);
    }
    else if (s_streq(argv[i], "system"))
    {
        s_configure_system(cfg, argc, argv, i + 1, unset);
    }
    else
    {
        OUT("Unknown option '%s'\r\n", argv[i]);
    }
}

/* ---------------------------------------------------------------------------
 * Command table
 * ------------------------------------------------------------------------ */
static shell_status_t cmd_show(shell_handle_t h, int32_t argc, char **argv)
{
    const char *ports;
    level_t level;

    (void)h;
    if (argc < 2)
    {
        OUT("Usage: show neighbors|interfaces|chassis|statistics|configuration\r\n");
        return kStatus_SHELL_Success;
    }
    s_parse_view(argc, argv, 2, &ports, &level);
    if (s_streq(argv[1], "neighbors"))          { s_show_neighbors(ports, level); }
    else if (s_streq(argv[1], "interfaces"))    { s_show_interfaces(ports, level); }
    else if (s_streq(argv[1], "chassis"))       { s_show_chassis(level); }
    else if (s_streq(argv[1], "statistics"))    { s_show_statistics(ports, level); }
    else if (s_streq(argv[1], "configuration") ||
             s_streq(argv[1], "running-configuration")) { s_show_configuration(); }
    else { OUT("Unknown 'show' option '%s'\r\n", argv[1]); }
    return kStatus_SHELL_Success;
}

static shell_status_t cmd_configure(shell_handle_t h, int32_t argc, char **argv)
{
    (void)h;
    s_configure(argc, argv, false);
    return kStatus_SHELL_Success;
}

static shell_status_t cmd_unconfigure(shell_handle_t h, int32_t argc, char **argv)
{
    (void)h;
    s_configure(argc, argv, true);
    return kStatus_SHELL_Success;
}

static shell_status_t cmd_update(shell_handle_t h, int32_t argc, char **argv)
{
    (void)h;
    (void)argc;
    (void)argv;
    struct lldpd *cfg = s_cfg();

    if (cfg != NULL)
    {
        lldp_pal_lock();
        levent_update_now(cfg); /* lldpcli "update": refresh local data, send */
        levent_send_now(cfg);
        lldp_pal_unlock();
        OUT("Requested an update on all ports\r\n");
    }
    return kStatus_SHELL_Success;
}

static shell_status_t cmd_pause(shell_handle_t h, int32_t argc, char **argv)
{
    struct lldpd *cfg = s_cfg();

    (void)h;
    (void)argc;
    (void)argv;
    if (cfg != NULL)
    {
        lldp_pal_lock();
        cfg->g_config.c_paused = 1;
        levent_send_now(cfg);
        lldp_pal_unlock();
        OUT("lldpd paused\r\n");
    }
    return kStatus_SHELL_Success;
}

static shell_status_t cmd_resume(shell_handle_t h, int32_t argc, char **argv)
{
    struct lldpd *cfg = s_cfg();

    (void)h;
    (void)argc;
    (void)argv;
    if (cfg != NULL)
    {
        lldp_pal_lock();
        cfg->g_config.c_paused = 0;
        levent_send_now(cfg);
        lldp_pal_unlock();
        OUT("lldpd resumed\r\n");
    }
    return kStatus_SHELL_Success;
}

SHELL_COMMAND_DEFINE(show,
    "\r\n\"show\": neighbors|interfaces|chassis|statistics|configuration\r\n"
    "      [ports <list>] [summary|details]\r\n", cmd_show, SHELL_IGNORE_PARAMETER_COUNT);
SHELL_COMMAND_DEFINE(configure,
    "\r\n\"configure\": [ports <list>] lldp tx-interval <s> | tx-hold <n> | status <mode>\r\n"
    "           system hostname|description|chassisid <text>\r\n", cmd_configure, SHELL_IGNORE_PARAMETER_COUNT);
SHELL_COMMAND_DEFINE(unconfigure,
    "\r\n\"unconfigure\": system hostname|description|chassisid\r\n", cmd_unconfigure, SHELL_IGNORE_PARAMETER_COUNT);
SHELL_COMMAND_DEFINE(update, "\r\n\"update\": send an LLDPDU on all ports now\r\n", cmd_update, 0);
SHELL_COMMAND_DEFINE(pause,  "\r\n\"pause\": pause lldpd\r\n", cmd_pause, 0);
SHELL_COMMAND_DEFINE(resume, "\r\n\"resume\": resume lldpd\r\n", cmd_resume, 0);

int lldp_shell_init(void)
{
    /* SHELL_Init() writes the prompt with vTaskDelay(): the scheduler must run. */
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED)
    {
        return -1;
    }

    s_shell = &s_shell_buf[0];
    if (SHELL_Init(s_shell, g_serialHandle, LLDP_SHELL_PROMPT) != kStatus_SHELL_Success)
    {
        return -1;
    }
    (void)SHELL_RegisterCommand(s_shell, SHELL_COMMAND(show));
    (void)SHELL_RegisterCommand(s_shell, SHELL_COMMAND(configure));
    (void)SHELL_RegisterCommand(s_shell, SHELL_COMMAND(unconfigure));
    (void)SHELL_RegisterCommand(s_shell, SHELL_COMMAND(update));
    (void)SHELL_RegisterCommand(s_shell, SHELL_COMMAND(pause));
    (void)SHELL_RegisterCommand(s_shell, SHELL_COMMAND(resume));
    return 0;
}
