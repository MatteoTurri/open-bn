/*
 * Connection by modem ("narrow" band): writes the files of ppp from the settings of a connection.
 */

#include <string.h>

#include "ps2netcfg.h"

#define CHAT_FILE "/etc/sysconfig/network-scripts/ps2-chat-ppp"
#define IFCFG_FILE "/etc/sysconfig/network-scripts/ps2-ifcfg-ppp"

/*
 * Writes the script of chat that dials: pairs of an expected text and its answer, or of a keyword and its value. For
 * the "unix_login" authentication it also gives the name and the password at the login prompt.
 */
static int set_chat(config_t *settings)
{
	config_t config;
	line_t line;
	char value[COLUMN_SIZE];
	char number[COLUMN_SIZE];
	int ret = 0;

	init_config(&config);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "'TIMEOUT'");
	ret |= append_string(&line, "'3'");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "'ABORT'");
	ret |= append_string(&line, "'\\nBUSY\\r'");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "'ABORT'");
	ret |= append_string(&line, "'\\nNO ANSWER\\r'");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "'ABORT'");
	ret |= append_string(&line, "'\\nRINGING\\r\\n\\r\\nRINGING\\r'");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "''");
	ret |= append_string(&line, "'\\rATZ'");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "'OK-+++\\c-OK'");
	ret |= append_string(&line, "'ATH0'");
	ret |= append_line(&config, &line);
	if (get_string(settings, "chat_additional", 1, value) == 0) {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "'OK'");
		ret |= append_string(&line, value);
		ret |= append_line(&config, &line);
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "'TIMEOUT'");
	ret |= append_string(&line, "'60'");
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "'OK'");
	if (get_string(settings, "dialing_type", 1, value) != 0) {
		strcpy(value, "tone");
	}
	if (strcmp(value, "pulse") == 0) {
		strcpy(value, "ATDP");
	} else if (strcmp(value, "any") == 0) {
		strcpy(value, "ATD");
	} else {
		strcpy(value, "ATDT");
	}
	if (get_string(settings, "outside_number", 1, number) == 0) {
		strcat(value, number);
		if (get_string(settings, "outside_delay", 1, number) == 0) {
			strcat(value, number);
		}
	}
	/* NOTE: bug: the parts of the number together may be longer than value */
	if (get_string(settings, "phone_number0", 1, value + strlen(value)) != 0)
		goto error;
	add_quotation(value, '\'');
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "'CONNECT'");
	ret |= append_string(&line, "''");
	ret |= append_line(&config, &line);
	if (get_string(settings, "allow.auth", 1, value) == 0) {
		if (strcmp(value, "unix_login") == 0) {
			if (get_string(settings, "auth_name", 1, value) != 0)
				goto error;
			add_quotation(value, '\'');
			memset(&line, 0, sizeof(line));
			ret |= append_string(&line, "'ogin:--ogin:'");
			ret |= append_string(&line, value);
			ret |= append_line(&config, &line);
			if (get_string(settings, "auth_key", 1, value) != 0)
				goto error;
			add_quotation(value, '\'');
			memset(&line, 0, sizeof(line));
			ret |= append_string(&line, "'assword:'");
			ret |= append_string(&line, value);
			ret |= append_line(&config, &line);
		}
	}
	if (ret != 0)
		goto error;
	if (write_config(CHAT_FILE, &config, ' ') != 0)
		goto error;
	return 0;

error:
	return -1;
}

/* Writes the variables of the ppp connection; a KW_ variable holds the option of pppd for the value of that name. */
static int set_ifcfg_ppp(config_t *settings)
{
	config_t config;
	line_t line;
	char value[COLUMN_SIZE];
	int ret = 0;

	init_config(&config);
	if (get_string(settings, "device", 1, value) != 0) {
		strcpy(value, "/dev/modem");
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "DEVICE");
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	if (get_string(settings, "baudrate", 1, value) != 0) {
		strcpy(value, "115200");
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "BAUDRATE");
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	if (get_string(settings, "asyncmap", 1, value) != 0) {
		strcpy(value, "20A0000");
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "ASYNCMAP");
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	if (get_string(settings, "escape", 1, value) != 0) {
		strcpy(value, "FF");
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "ESCAPE");
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	if (get_string(settings, "local-ip", 1, value) != 0) {
		strcpy(value, "0.0.0.0");
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "LOCAL_IP");
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	if (get_string(settings, "remote-ip", 1, value) != 0) {
		strcpy(value, "0.0.0.0");
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "REMTE_IP"); /* sic */
	ret |= append_string(&line, value);
	ret |= append_line(&config, &line);
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "KW_NOIPDEFAULT");
	ret |= append_string(&line, "noipdefault");
	ret |= append_line(&config, &line);
	if (get_string(settings, "netmask", 1, value) == 0) {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "KW_NETMASK");
		ret |= append_string(&line, "netmask");
		ret |= append_line(&config, &line);
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "NETMASK");
		ret |= append_string(&line, value);
		ret |= append_line(&config, &line);
	}
	memset(&line, 0, sizeof(line));
	ret |= append_string(&line, "KW_DEFAULTROUTE");
	ret |= append_string(&line, "defaultroute");
	ret |= append_line(&config, &line);
	if (get_string(settings, "allow.auth", 1, value) != 0 || strcmp(value, "unix_login") != 0) {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "KW_NAME");
		ret |= append_string(&line, "name");
		ret |= append_line(&config, &line);
		if (get_string(settings, "auth_name", 1, value) != 0)
			goto error;
		add_quotation(value, '"');
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "NAME");
		ret |= append_string(&line, value);
		ret |= append_line(&config, &line);
	}
	if (get_string(settings, "idle_timeout", 1, value) != 0) {
		strcpy(value, "90");
	}
	if (strcmp(value, "0") != 0) {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "KW_IDLE");
		ret |= append_string(&line, "idle");
		ret |= append_line(&config, &line);
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "IDLE");
		ret |= append_string(&line, value);
		ret |= append_line(&config, &line);
	}
	if (get_string(settings, "want.dns1_nego", 0, value) == 0
	    || get_string(settings, "want.dns2_nego", 0, value) == 0) {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "KW_USEPEERDNS");
		ret |= append_string(&line, "usepeerdns");
		ret |= append_line(&config, &line);
	}
	if (get_string(settings, "demand", 1, value) == 0) {
		memset(&line, 0, sizeof(line));
		ret |= append_string(&line, "KW_DEMAND");
		ret |= append_string(&line, "demand");
		ret |= append_line(&config, &line);
	}
	if (ret != 0)
		goto error;
	if (write_config(IFCFG_FILE, &config, '=') != 0)
		goto error;
	return 0;

error:
	return -1;
}

int reset_narrow(config_t *settings)
{
	if (set_chat(settings) != 0)
		goto error;
	if (set_ifcfg_ppp(settings) != 0)
		goto error;
	if (set_xxx_secrets(settings, "/etc/ppp/pap-secrets") != 0)
		goto error;
	if (set_xxx_secrets(settings, "/etc/ppp/chap-secrets") != 0)
		goto error;
	return 0;

error:
	return -1;
}
