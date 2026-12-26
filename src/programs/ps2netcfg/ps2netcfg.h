/*
 * The functions of ps2netcfg that its files share: the operations of the command line, the files of Linux it writes
 * and the programs it runs.
 */

#ifndef PS2NETCFG_H
#define PS2NETCFG_H

#include "config.h"
#include "programs/ps2cpnc/protocol.h"

/* What ps2netcfg keeps about the settings in use: lines of the form KEY=value. */
#define PS2NET_CONF "/etc/ps2net.conf"
#define KEY_DEFAULT "DEFAULT=" /* the name of the settings file */
#define KEY_CONNECT "CONNECT=" /* the device: eth0, pppoe or ppp */
#define KEY_DEMAND "DEMAND"    /* the idle timeout of PPPoE, until it goes to PPPOE_CONF */

#define KEY_LINE_SIZE 256 /* the buffer that get_line fills */

/* Files of Linux */
#define PPPOE_CONF "/etc/ppp/pppoe.conf"
#define RESOLV_CONF "/etc/resolv.conf"

/* The program that keeps the settings on the disk. */
#define PS2CPNC "/opt0/bn/netconf/ps2cpnc"

/* init.c */
int can_use_netcfg(void);
int init(void);
int term(void);
int force_unlock(const char *name);

/* settings.c */
int check_success_flag(void);
int reset_linux_netcfg(const char *name);
int check_ip_address(const char *name);

/* connect.c */
int dolly(const char *path, const char *arg, ...);
int system_ex(const char *format, ...);
void clear_netup_flags(void);
int set_netup_flags(int success);
int ps2_connect(const char *name);
int disconnect(const char *name);

/* eth.c */

/* The type of set_ifcfg_eth0 and set_resolv_conf. */
enum {
	NET_DHCP,
	NET_STATIC,
	NET_PPP,
	NET_PPPOE,
	NET_NONE,
};

int isdhcp(config_t *settings);
int set_ifcfg_eth0(config_t *settings, int type);
int set_resolv_conf(config_t *settings, int type);
int reset_eth(config_t *settings);

/* pppoe.c */
extern int g_f_idle_nodns;
extern char g_idle_timeout[COLUMN_SIZE];

int set_xxx_secrets(config_t *settings, const char *path);
int reset_pppoe(config_t *settings);

/* narrow.c */
int reset_narrow(config_t *settings);

/* keyfile.c */
int get_line(const char *path, const char *key, char *line);
int add_line(const char *path, const char *line);
int del_line(const char *path, const char *key);

#endif
