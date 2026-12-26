/*
 * The files of Linux for a connection over Ethernet: the host name and the gateway, the interface, the name servers.
 */

#include <stdio.h>
#include <string.h>

#include "ps2netcfg.h"

#define NETWORK_CONF "/etc/sysconfig/network"

/* Returns 1 for DHCP, 2 for an address of its own, -1 for settings with neither. */
int isdhcp(config_t *settings)
{
	line_t *line;

	if (find_line(settings, "dhcp", &line) == 0)
		return 1;
	if (find_line(settings, "address", &line) == 0)
		return 2;
	return -1;
}

/* Writes NETWORK_CONF; the host name stays, or is "bnux" if there was none. */
static int set_network(config_t *settings, int type)
{
	config_t old;
	config_t network;
	line_t line;
	char value[COLUMN_SIZE];
	line_t *route;
	int index;
	int ret = 0;

	init_config(&old);
	init_config(&network);
	read_config(NETWORK_CONF, &old);
	if (get_string(&old, "HOSTNAME", 1, value) != 0)
		strcpy(value, "bnux");
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "HOSTNAME");
	ret |= append_string(&line, value);
	ret |= append_line(&network, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "NETWORKING");
	if (type == NET_NONE)
		ret |= append_string(&line, "no");
	else
		ret |= append_string(&line, "yes");
	ret |= append_line(&network, &line);
	if (type != NET_NONE) {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "FORWARD_IPV4");
		ret |= append_string(&line, "false");
		ret |= append_line(&network, &line);
		if (type != NET_DHCP) {
			if (find_line(settings, "route", &route) == 0 && find_column(route, "gw", &index) == 0
			    && get_column(route, index + 1, value) == 0) {
				memset(&line, 0, sizeof(line));
				ret |= append_string(&line, "GATEWAY");
				ret |= append_string(&line, value);
				ret |= append_line(&network, &line);
			}
		}
	}
	if (ret != 0)
		goto error;
	if (write_config(NETWORK_CONF, &network, '=') != 0)
		goto error;
	return 0;

error:
	return -1;
}

int set_ifcfg_eth0(config_t *settings, int type)
{
	config_t ifcfg;
	line_t line;
	char value[COLUMN_SIZE];
	int ret = 0;

	init_config(&ifcfg);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "DEVICE");
	ret |= append_string(&line, "eth0");
	ret |= append_line(&ifcfg, &line);
	if (type == NET_PPPOE) {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "ONBOOT");
		ret |= append_string(&line, "no");
		ret |= append_line(&ifcfg, &line);
	} else {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "ONBOOT");
		ret |= append_string(&line, "yes");
		ret |= append_line(&ifcfg, &line);
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "BOOTPROTO");
		if (type == NET_DHCP)
			ret |= append_string(&line, "dhcp");
		else
			ret |= append_string(&line, "static");
		ret |= append_line(&ifcfg, &line);
		if (type == NET_DHCP) {
			if (get_string(settings, "dhcp_host_name", 1, value) == 0) {
				memset(&line, 0, sizeof(line));
				ret |= append_string(&line, "DHCP_HOSTNAME");
				ret |= append_string(&line, value);
				ret |= append_line(&ifcfg, &line);
			}
		} else {
			if (get_string(settings, "address", 1, value) != 0)
				goto error;
			memset(&line, 0, sizeof(line));
			ret |= append_string(&line, "IPADDR");
			ret |= append_string(&line, value);
			ret |= append_line(&ifcfg, &line);
			if (get_string(settings, "netmask", 1, value) != 0)
				goto error;
			memset(&line, 0, sizeof(line));
			ret |= append_string(&line, "NETMASK");
			ret |= append_string(&line, value);
			ret |= append_line(&ifcfg, &line);
		}
	}
	if (ret != 0)
		goto error;
	if (write_config("/etc/sysconfig/network-scripts/ifcfg-eth0", &ifcfg, '=') != 0)
		goto error;
	return 0;

error:
	return -1;
}

/* Writes the settings of pump, the DHCP client: with nodns it leaves RESOLV_CONF as it is, else they are empty. */
static int set_pump_conf(int nodns)
{
	char path[] = "/etc/pump.conf";
	FILE *file;

	file = fopen(path, "w");
	if (file == NULL)
		goto error;
	if (nodns == 1) {
		fprintf(file, "device eth0 {\n");
		fprintf(file, "\tnodns\n");
		fprintf(file, "}\n");
	}
	fclose(file);
	return 0;

error:
	return -1;
}

/* Writes the name servers of the settings ("nameserver add <address>"); if there are any, pump must keep them. */
int set_resolv_conf(config_t *settings, int type)
{
	config_t resolv;
	line_t line;
	char value[COLUMN_SIZE];
	line_t *found;
	int index;
	int nodns;
	int ret;

	init_config(&resolv);
	ret = 0;
	index = 0;
	nodns = 0;
	while (find_line_ex(settings, "nameserver", &found, &index) == 0) {
		if (get_column(found, 1, value) != 0)
			continue;
		if (strcmp(value, "add") != 0)
			continue;
		if (get_column(found, 2, value) != 0)
			continue;
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "nameserver");
		ret |= append_string(&line, value);
		ret |= append_line(&resolv, &line);
		nodns = 1;
	}
	if (ret != 0)
		goto error;
	if (write_config(RESOLV_CONF, &resolv, ' ') != 0)
		goto error;
	if (type == NET_DHCP) {
		if (set_pump_conf(nodns) != 0)
			goto error;
	}
	return 0;

error:
	return -1;
}

static int set_eth(config_t *settings, int type)
{
	if (set_network(settings, type) != 0)
		goto error;
	if (set_ifcfg_eth0(settings, type) != 0)
		goto error;
	/* NOTE: bug: the result is ignored: the settings count as written even if it fails */
	set_resolv_conf(settings, type);
	return 0;

error:
	return -1;
}

int reset_eth(config_t *settings)
{
	int ret;

	ret = isdhcp(settings);
	if (ret == -1)
		goto error;
	ret = set_eth(settings, ret == 1 ? NET_DHCP : NET_STATIC);
	if (ret != 0)
		goto error;
	return 0;

error:
	return -1;
}
