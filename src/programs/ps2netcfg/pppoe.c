/*
 * Connection by PPPoE: writes the settings of its Linux client. Also writes the secrets of ppp, for the modem
 * connection.
 */

#include <string.h>
#include <unistd.h>

#include "ps2netcfg.h"

int g_f_idle_nodns; /* the timeout goes in PS2NET_CONF and takes effect after the first connection */
char g_idle_timeout[COLUMN_SIZE];

/*
 * Sets g_f_idle_nodns if the connection has an idle timeout and asks the provider for the name servers: the first time
 * it is not made on demand, since there is no name server yet.
 */
static void check_idle_nodns(config_t *settings)
{
	char value[COLUMN_SIZE];
	int idle;
	int nodns;
	int ret;

	/* NOTE: bug: the timeout is not copied to g_idle_timeout: the DEMAND kept for later is empty, which means no */
	if (get_string(settings, "idle_timeout", 1, value) != 0) {
		strcpy(g_idle_timeout, "0");
	}
	if (strcmp(g_idle_timeout, "0") != 0)
		idle = 1;
	else
		idle = 0;
	ret = get_string(settings, "want.dns1_nego", 0, value);
	if (ret != 0)
		ret = get_string(settings, "want.dns2_nego", 0, value);
	if (ret == 0)
		nodns = 1;
	else
		nodns = 0;
	if (idle == 1 && nodns == 1)
		g_f_idle_nodns = 1;
	else
		g_f_idle_nodns = 0;
}

/* Writes PPPOE_CONF. */
static int set_pppoe_conf(config_t *settings)
{
	config_t config;
	line_t line;
	char value[COLUMN_SIZE];
	int ret = 0;

	check_idle_nodns(settings);
	init_config(&config);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "ETH");
	ret |= append_string(&line, "'eth0'");
	ret |= append_line(&config, &line);
	if (get_string(settings, "auth_name", 1, value) != 0)
		goto error;
	add_quotation(value, '\'');
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "USER");
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "SERVICENAME=");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "ACNAME=");
	ret |= append_line(&config, &line);
	if (get_string(settings, "idle_timeout", 1, value) != 0) {
		strcpy(value, "0");
	}
	if (strcmp(value, "0") == 0 || g_f_idle_nodns == 1) {
		strcpy(value, "no");
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, KEY_DEMAND);
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	if (get_string(settings, "want.dns1_nego", 0, value) == 0
	    || get_string(settings, "want.dns2_nego", 0, value) == 0) {
		unlink(RESOLV_CONF);
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "DNSTYPE");
		ret |= append_string(&line, "SERVER");
		ret |= append_line(&config, &line);
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "USEPEERDNS");
		ret |= append_string(&line, "yes");
		ret |= append_line(&config, &line);
	} else {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "DNSTYPE");
		ret |= append_string(&line, "NOCHANGE");
		ret |= append_line(&config, &line);
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "USEPEERDNS");
		ret |= append_string(&line, "no");
		ret |= append_line(&config, &line);
		if (set_resolv_conf(settings, NET_PPPOE) != 0)
			goto error;
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "CONNECT_POLL");
	ret |= append_string(&line, "2");
	ret |= append_line(&config, &line);
	if (get_string(settings, "connect_timeout", 1, value) != 0) {
		strcpy(value, "30");
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "CONNECT_TIMEOUT");
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "PING");
	ret |= append_string(&line, "\".\"");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "CF_BASE");
	ret |= append_string(&line, "`basename $CONFIG`");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "PIDFILE");
	ret |= append_string(&line, "\"/var/run/$CF_BASE-adsl.pid\"");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "SYNCHRONOUS");
	ret |= append_string(&line, "no");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "CLAMPMSS");
	ret |= append_string(&line, "1412");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "LCP_INTERVAL");
	ret |= append_string(&line, "20");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "LCP_FAILURE");
	ret |= append_string(&line, "3");
	ret |= append_line(&config, &line);
	if (get_string(settings, "connect_timeout", 1, value) != 0) {
		strcpy(value, "30");
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "PPPOE_TIMEOUT");
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "FIREWALL");
	ret |= append_string(&line, "STANDALONE");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "PPPOE_EXTRA=\"\"");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "LINUX_PLUGIN=");
	ret |= append_line(&config, &line);
	if (ret != 0)
		goto error;
	if (write_config(PPPOE_CONF, &config, '=') != 0)
		goto error;
	return 0;

error:
	return -1;
}

/* Writes the only line of a file of secrets of ppp: the name, any server, the password. */
int set_xxx_secrets(config_t *settings, const char *path)
{
	config_t config;
	line_t line;
	char value[COLUMN_SIZE];
	int ret = 0;

	init_config(&config);
	memset(&line, 0, sizeof(line));
	if (get_string(settings, "auth_name", 1, value) != 0)
		goto error;
	add_quotation(value, '"');
	ret |= append_string(&line, value);
	ret |= append_string(&line, "*");
	if (get_string(settings, "auth_key", 1, value) != 0)
		goto error;
	add_quotation(value, '"');
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	if (ret != 0)
		goto error;
	if (write_config(path, &config, '\t') != 0)
		goto error;
	return 0;

error:
	return -1;
}

int reset_pppoe(config_t *settings)
{
	if (set_pppoe_conf(settings) != 0)
		goto error;
	if (set_ifcfg_eth0(settings, NET_PPPOE) != 0)
		goto error;
	return 0;

error:
	return -1;
}
