/*
 * The program pop3check looks for new mail on a POP3 server, for the mail indicator of bn: it counts the messages or,
 * given the file where the mailer keeps the unique ids of the messages it received, those not in the file.
 */

#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#include "lib/scepfsd.h"
#include "md5.h"
#include "memcard/scemc.h"

/* The partition of the mailer's files. */
#define CONTENTS_MOUNT "pfs0:"
#define CONTENTS_PARTITION "hdd0:__contents"

#define LINE_SIZE 1024
#define ARG_MAX_LENGTH (LINE_SIZE - 32) /* the longest user name, password or path */
#define READ_SIZE 2048
#define TIMEOUT 15 /* seconds the server has to send each character */

/* The third argument of the program. */
#define PROTOCOL_POP3 0
#define PROTOCOL_APOP 1

/* Exit statuses. */
#define STATUS_NEW_MAIL 0
#define STATUS_NO_MAIL 1
#define STATUS_FAILED 2
#define STATUS_LOCKED 3

/* What check_mail and compare_uidls return. */
#define CHECK_FAILED 0
#define CHECK_OK 1
#define CHECK_LOCKED 2 /* the mailer is using the file of the unique ids */

/* The replies of a POP3 server. */
#define IS_OK(line) (strncmp(line, "+OK", 3) == 0)
#define IS_ERROR(line) (strncmp(line, "-ERR", 4) == 0)

/* The unique id of a message on the server. */
typedef struct uidl {
	char *id;
	struct uidl *next;
} uidl_t;

static int g_socket = -1;
static uidl_t *g_uidls = NULL;

static char g_error[LINE_SIZE];
static char g_program[LINE_SIZE];

/* The buffer of read_char. */
static int g_readPos;
static int g_readLength;
static char g_readBuffer[READ_SIZE];

void free_uidls(void)
{
	uidl_t *p;
	uidl_t *next;

	if (g_uidls == NULL) /* redundant as written */
		return;
	/* NOTE: bug: g_uidls is not cleared: a signal after this frees the list again */
	for (p = g_uidls; p != NULL; p = next) {
		next = p->next;
		if (p->id != NULL) /* redundant as written */
			free(p->id);
		free(p);
	}
}

/* Ends the program on a signal; SIGALRM comes when the server does not answer in time. */
static void interrupted(int sig)
{
	printf("-ERR interrupted\n");
	if (g_socket >= 0) {
		close(g_socket);
		g_socket = -1;
	}
	free_uidls(); /* NOTE: bug: the lock file of compare_uidls stays if the signal comes there */
	exit(EXIT_FAILURE); /* NOTE: bug: the same status as STATUS_NO_MAIL */
}

/* Returns 1 or, with the reason in g_error, 0. */
int connect_server(const char *host, int port)
{
	struct hostent *server;
	struct sockaddr_in address;

	server = gethostbyname(host);
	if (server == NULL) {
		sprintf(g_error, "unknown host \"%s\"\n", host); /* NOTE: bug: a long name overruns the buffer */
		return 0;
	}
	g_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (g_socket < 0) {
		sprintf(g_error, "socket error\n");
		return 0;
	}
	address.sin_port = htons(port);
	address.sin_family = AF_INET;
	memcpy(&address.sin_addr, server->h_addr, server->h_length);
	if (connect(g_socket, (struct sockaddr *)&address, sizeof(address)) < 0) {
		sprintf(g_error, "connect error\n");
		close(g_socket);
		g_socket = -1;
		return 0;
	}
	return 1;
}

/* Ends the check with the general error message. */
int fail(void)
{
	sprintf(g_error, "mail check error\n");
	if (g_socket >= 0) {
		close(g_socket);
		g_socket = -1;
	}
	free_uidls();
	return CHECK_FAILED;
}

/* Ends the check when g_error is already set. */
int cleanup(void)
{
	if (g_socket >= 0) {
		close(g_socket);
		g_socket = -1;
	}
	free_uidls();
	return CHECK_FAILED;
}

void init_read(void)
{
	g_readPos = 0;
	g_readLength = -1;
}

/* Returns 1, 0 at the end of the file, or the error of scepfsRead. */
int read_char(int fd, char *c)
{
	if (g_readPos >= g_readLength) {
		g_readLength = scepfsRead(fd, g_readBuffer, READ_SIZE);
		g_readPos = 0;
	}
	if (g_readLength <= 0)
		return g_readLength;
	*c = g_readBuffer[g_readPos];
	g_readPos++;
	return 1;
}

/* Removes from g_uidls the unique ids that are in the file, and counts those left. */
static int compare_uidls(const char *path, const char *lockPath, int *count)
{
	char line[LINE_SIZE];
	uidl_t *p;
	uidl_t *prev;
	char *end;
	int error = 0;
	int eof = 0;
	int lock;
	int fd;
	int i;
	int r;
	int n;

	*count = 0;
	if (scepfsInit() != 0) {
		sprintf(g_error, "pfslib initialize error\n");
		return CHECK_FAILED;
	}
	if (scepfsMount(CONTENTS_MOUNT, CONTENTS_PARTITION, 0, NULL, 0) < 0) {
		sprintf(g_error, "pfslib initialize error\n");
		scepfsExit();
		return CHECK_FAILED;
	}
	lock = scepfsOpen(lockPath, SCE_CREAT | SCE_EXCL, 644); /* NOTE: bug: the mode is decimal, not octal */
	if (lock < 0) {
		if (lock == -EEXIST) {
			sprintf(g_error, "already locked\n");
		} else {
			error = 1;
			sprintf(g_error, "uidl lock file open error\n");
		}
		scepfsUmount(CONTENTS_MOUNT);
		scepfsExit();
		return error ? CHECK_FAILED : CHECK_LOCKED;
	}
	fd = scepfsOpen(path, SCE_RDONLY, 0);
	if (fd < 0 && fd != -ENOENT) {
		sprintf(g_error, "uidl file open error\n");
		scepfsClose(lock);
		scepfsRemove(lockPath);
		scepfsUmount(CONTENTS_MOUNT);
		scepfsExit();
		return CHECK_FAILED;
	}
	init_read();
	if (fd >= 0) {
		for (;;) {
			for (i = 0; i < LINE_SIZE; i++) {
				r = read_char(fd, &line[i]);
				if (r <= 0) {
					eof = 1;
					if (r < 0)
						error = 1;
					break;
				}
				if (line[i] == '\n') {
					line[i + 1] = '\0'; /* NOTE: bug: writes past a line that fills the buffer */
					break;
				}
			}
			if (error || eof) /* NOTE: bug: a last line without LF is not compared */
				break;
			/* The unique id ends at the tab; the time when the mailer received the message, or a marker, follows. */
			/* NOTE: bug: a line that does not fit in the buffer has no NUL: reads past it, and end can be NULL */
			end = strchr(line, ' ');
			if (end == NULL)
				end = strchr(line, '\t');
			if (end == NULL)
				end = strchr(line, '\r');
			if (end == NULL)
				end = strchr(line, '\n');
			*end = '\0';
			prev = NULL;
			for (p = g_uidls; p != NULL; p = p->next) {
				if (strcmp(line, p->id) == 0) {
					if (prev == NULL)
						g_uidls = p->next;
					else
						prev->next = p->next;
					if (p->id != NULL) /* redundant as written */
						free(p->id);
					if (p != NULL) /* redundant as written */
						free(p);
					break;
				}
				prev = p;
			}
		}
	}
	if (fd >= 0)
		scepfsClose(fd);
	scepfsClose(lock);
	scepfsRemove(lockPath);
	scepfsUmount(CONTENTS_MOUNT);
	scepfsExit();
	if (error) {
		sprintf(g_error, "uidl file read error\n");
		return CHECK_FAILED;
	}
	n = 0;
	for (p = g_uidls; p != NULL; p = p->next)
		n++;
	*count = n;
	return CHECK_OK;
}

/* Reads a line from the server and removes the CR LF at its end; fd is not used. Returns its length, 0 for an empty
   line or at the end of the connection, or -1. */
int read_line(int fd, char *line, unsigned int size)
{
	unsigned int i;
	int r = -1;

	for (i = 0; i < size; i++) {
		alarm(TIMEOUT);
		r = read(g_socket, &line[i], 1);
		if (r <= 0)
			return r;
		if (line[i] == '\n') {
			/* NOTE: bug: without a CR the last character is lost; a LF alone writes before line and gives size - 1 */
			r = i - 1;
			line[r] = '\0';
			break;
		}
	}
	if (r < 0) { /* NOTE: bug: not true for a line that fills the buffer, which returns 1 */
		r = size - 1;
		line[r] = '\0';
	}
	return r;
}

/* Logs in and sets count to the number of messages or, with path, of those whose unique id is not in that file. */
static int check_mail(const char *host, int port, int protocol, const char *user, const char *password,
    const char *path, const char *lockPath, int *count)
{
	char line[LINE_SIZE];
	char digest[LINE_SIZE]; /* the time stamp and the password, then their digest */
	uidl_t *p;
	uidl_t *last;
	char *id;
	int messages;
	int noMemory;
	int start;
	int n;
	int i;

	*count = 0;
	g_uidls = NULL;
	if (strlen(user) > ARG_MAX_LENGTH) {
		sprintf(g_error, "too long username\n");
		return CHECK_FAILED;
	}
	if (strlen(password) > ARG_MAX_LENGTH) {
		sprintf(g_error, "too long password\n");
		return CHECK_FAILED;
	}
	if (!connect_server(host, port))
		return CHECK_FAILED;
	signal(SIGINT, interrupted);
	signal(SIGTERM, interrupted);
	signal(SIGHUP, interrupted);
	signal(SIGQUIT, interrupted);
	signal(SIGPIPE, interrupted);
	signal(SIGALRM, interrupted);
	for (;;) {
		alarm(TIMEOUT); /* redundant as written */
		n = read_line(g_socket, line, sizeof(line));
		if (n <= 0)
			return fail();
		line[n] = '\0';
		if (IS_OK(line))
			break;
		if (IS_ERROR(line))
			return fail();
	}
	switch (protocol) {
	case PROTOCOL_POP3:
		sprintf(line, "USER %s\n", user); /* NOTE: bug: the commands end with LF, POP3 requires CR LF */
		write(g_socket, line, strlen(line));
		alarm(TIMEOUT); /* redundant as written */
		n = read_line(g_socket, line, sizeof(line));
		if (n <= 0)
			return fail();
		line[n] = '\0';
		if (!IS_OK(line))
			return fail();
		sprintf(line, "PASS %s\n", password);
		write(g_socket, line, strlen(line));
		alarm(TIMEOUT); /* redundant as written */
		n = read_line(g_socket, line, sizeof(line));
		if (n <= 0)
			return fail();
		line[n] = '\0';
		if (!IS_OK(line))
			return fail();
		break;
	case PROTOCOL_APOP:
		for (i = 0; i < n; i++) {
			if (line[i] == '<')
				break;
		}
		if (i >= n - 1 || line[i] != '<') { /* the second is redundant as written */
			sprintf(g_error, "APOP time stamp start mark not found\n");
			return cleanup();
		}
		start = i;
		for (; i < n - 1; i++) {
			if (line[i] == '>')
				break;
		}
		if (i > n - 1 || line[i] != '>') { /* the first is redundant as written */
			sprintf(g_error, "APOP time stamp end mark not found\n");
			return cleanup();
		}
		if (start + 1 >= i) {
			sprintf(g_error, "Illegal APOP time stamp.\n");
			return cleanup();
		}
		line[i + 1] = '\0';
		sprintf(digest, "%s%s", &line[start], password); /* NOTE: bug: the two can overrun the buffer */
		if (!md5hex(digest, digest))
			return fail();
		/* NOTE: bug: a user name over 984 characters overruns the buffer */
		sprintf(line, "APOP %s %s\n", user, digest);
		write(g_socket, line, strlen(line));
		alarm(TIMEOUT); /* redundant as written */
		n = read_line(g_socket, line, sizeof(line));
		if (n <= 0)
			return fail();
		line[n] = '\0';
		if (!IS_OK(line))
			return fail();
		break;
	default:
		return fail();
	}
	if (path == NULL) {
		sprintf(line, "STAT\n");
		write(g_socket, line, strlen(line));
		alarm(TIMEOUT); /* redundant as written */
		n = read_line(g_socket, line, sizeof(line));
		if (n <= 0)
			return fail();
		line[n] = '\0';
		if (!IS_OK(line) || strlen(line) < 5)
			return fail();
		if (sscanf(line + 4, "%d", &messages) != 1)
			return fail();
	} else {
		noMemory = 0;
		last = NULL;
		sprintf(line, "UIDL\n");
		write(g_socket, line, strlen(line));
		alarm(TIMEOUT); /* redundant as written */
		n = read_line(g_socket, line, sizeof(line));
		if (n <= 0)
			return fail();
		line[n] = '\0';
		if (!IS_OK(line))
			return fail();
		for (;;) {
			n = read_line(g_socket, line, sizeof(line));
			if (n <= 0)
				return fail();
			/* The second test of line[1] is redundant as written. */
			if (line[0] == '.' && (line[1] == '\r' || line[1] == '\n' || line[1] == '\0'))
				break;
			p = malloc(sizeof(uidl_t));
			if (p == NULL) {
				sprintf(g_error, "out of memory.\n");
				noMemory = 1;
				break;
			}
			p->next = NULL;
			p->id = malloc(n + 1);
			if (p->id == NULL) {
				free(p);
				sprintf(g_error, "out of memory.\n");
				noMemory = 1;
				break;
			}
			id = strchr(line, ' ');
			if (id == NULL) {
				if (p->id != NULL) /* redundant as written */
					free(p->id);
				free(p);
				continue;
			}
			/* NOTE: bug: a line that fills the buffer has n = 1 and no NUL: overruns id */
			strcpy(p->id, id + 1);
			if (g_uidls == NULL) {
				g_uidls = last = p;
			} else {
				last->next = p;
				last = p;
			}
		}
		if (noMemory)
			return cleanup();
	}
	strcpy(line, "QUIT\n");
	write(g_socket, line, strlen(line));
	alarm(TIMEOUT); /* redundant as written */
	n = read_line(g_socket, line, sizeof(line));
	if (n <= 0)
		return fail();
	line[n] = '\0';
	if (!IS_OK(line))
		return fail();
	close(g_socket);
	g_socket = -1;
	alarm(0);
	if (path != NULL) {
		switch (compare_uidls(path, lockPath, &messages)) {
		case CHECK_OK:
			break;
		case CHECK_LOCKED:
			cleanup();
			return CHECK_LOCKED;
		default:
			return cleanup();
		}
	}
	free_uidls();
	*count = messages;
	return CHECK_OK;
}

int usage(void)
{
	fprintf(stderr, "POP3/APOP checker Ver0.08 written by Toshio Fukui.\n");
	fprintf(stderr,
	    "Usage: %s <hostname> <port> <pop3=0 or apop=1> <user> <password> [<uidl file> <uidl lock file>]\n",
	    g_program);
	return STATUS_FAILED;
}

int main(int argc, char **argv)
{
	char pathBuffer[LINE_SIZE];
	char lockBuffer[LINE_SIZE];
	char *path = NULL;
	char *lockPath = NULL;
	int port;
	int protocol;
	int count;
	int r;

	strcpy(g_program, argv[0]); /* NOTE: bug: a long name overruns the buffer */
	if (argc == 1)
		return usage();
	if (argv[1][0] == '-')
		return usage();
	if (argc < 6 || argc > 8 || argc == 7)
		return usage();
	if (sscanf(argv[2], "%d", &port) != 1)
		return usage();
	if (sscanf(argv[3], "%d", &protocol) != 1)
		return usage();
	if (argc >= 7) {
		if (strlen(argv[6]) > ARG_MAX_LENGTH)
			return usage();
		if (strlen(argv[7]) > ARG_MAX_LENGTH)
			return usage();
		sprintf(pathBuffer, CONTENTS_MOUNT "%s", argv[6]);
		path = pathBuffer;
		sprintf(lockBuffer, CONTENTS_MOUNT "%s", argv[7]);
		lockPath = lockBuffer;
	}
	r = check_mail(argv[1], port, protocol, argv[4], argv[5], path, lockPath, &count);
	switch (r) {
	case CHECK_OK:
		printf("%c%d\n", count > 0 ? '+' : '-', count);
		if (count > 0)
			return STATUS_NEW_MAIL;
		return STATUS_NO_MAIL;
	case CHECK_LOCKED:
		printf("-NLK %s", g_error);
		return STATUS_LOCKED;
	default:
		printf("-ERR %s", g_error);
		return STATUS_FAILED;
	}
}
