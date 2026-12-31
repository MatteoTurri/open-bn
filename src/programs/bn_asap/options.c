/*
 * Command line options of bn_asap: a table of names, types and variables, set from the arguments or from
 * an option file.
 */

#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "programs/bn_asap/options.h"

#define PROGRAM_NAME "bn_asap" /* also the environment variable that sets VerboseFlag */
#define OPTION_FILE_NAME ".bn_asap"

#define OPTION_NAME_WIDTH 30 /* of the names shown by ShowDefault */

typedef enum OptionType {
	OPTION_COMMENT = 0, /* accepted and ignored */
	OPTION_FLAG = 1,    /* takes no argument: stores OptionEntry.setValue */
	OPTION_STRING = 2,
	OPTION_INT = 4,
	OPTION_LONG = 5,
	OPTION_FLOAT = 6,
	OPTION_BOOL = 8, /* one of boolNames */
	OPTION_HEX = 9
} OptionType;

typedef struct OptionEntry {
	/* 0x00 */ const char *name;
	/* 0x04 */ OptionType type;
	/* 0x08 */ void *value;
	/* 0x0C */ int setValue;
} OptionEntry; /* size = 0x10 */

typedef struct BoolName {
	/* 0x00 */ const char *name;
	/* 0x04 */ int value;
} BoolName; /* size = 0x08 */

#define COUNT(array) ((int)(sizeof(array) / sizeof((array)[0])))

static int CompareOptions(const void *a, const void *b);
static int CompareBoolNames(const void *a, const void *b);
static int SetOption(const char *name, int nameLength, char *arg, int copyArg, int *used);
static int ReadOptionFile(const char *path);
static char *CollapseRuns(char *str, char c);
static int FindBool(const char *name);
static void SortOptions(void);
static void SortBoolNames(void);
static char *SkipBlanks(char *p);
static char *SkipName(char *p, int *nameLength);
static char *GetHomeDirectory(const char *userName);
static char *GetUserName(void);

static OptionEntry options[] = {
	{ "#", OPTION_COMMENT, NULL, 0 },
	{ "V", OPTION_FLAG, &versionFlag, 1 },
	{ "verbose", OPTION_FLAG, &VerboseFlag, 1 },
	{ "debug", OPTION_FLAG, &DebugFlag, 1 },
	{ "help", OPTION_FLAG, &helpFlag, 1 },
	{ "tmp", OPTION_STRING, &tmpFilename, 0 },
	{ "in", OPTION_STRING, &pSrcFilename, 0 },
	{ "out", OPTION_STRING, &outFilename, 0 },
	{ "showDefault", OPTION_FLAG, &showDefaultFlag, 1 },
	{ "table", OPTION_STRING, &tableFilename, 0 },
	{ "autoIncInterval", OPTION_INT, &autoIncInterval, 0 },
	{ "autoIncValue", OPTION_INT, &autoIncValue, 0 },
	{ "overRunCount", OPTION_INT, &overRunCount, 0 },
	{ "overRunLimitValue", OPTION_INT, &overRunLimitValue, 0 },
};

static BoolName boolNames[] = {
	{ "True", 1 },
	{ "False", 0 },
	{ "true", 1 },
	{ "false", 0 },
};

void Usage(const char *progName)
{
	const char *header = "USAGE: %s ";
	static const char *usageLines[] = {
		"[-table <table file>]",
		"[-autoIncInterval <micro second>]",
		"[-autoIncValue <value>]",
		"[-overRunCount <count>] [-overRunLimitValue <value>]",
		"[-showDefault]",
		"[-V] [-help] [-verbose] [-debug]",
		NULL,
	};
	int indent;
	int i;

	indent = strlen(progName) + 8;
	fprintf(stdout, header, progName);
	fprintf(stdout, "%s\n", usageLines[0]);
	for (i = 1; usageLines[i] != NULL; i++)
		fprintf(stdout, "%*.*s%s\n", indent, indent, "", usageLines[i]);
	exit(-1);
}

void ShowDefault(const char *progName)
{
	int i;
	int width;
	const char *name;

	fprintf(stdout, "%s> DEFAULT VALUES...\n\n", progName);
	for (i = 0; i < COUNT(options); i++) {
		name = options[i].name;
		width = OPTION_NAME_WIDTH - strlen(name);
		fprintf(stderr, "%*.*s-%s: ", width, width, "", name);
		switch (options[i].type) {
		case OPTION_FLAG:
			if (*(int *)options[i].value)
				fprintf(stderr, "true");
			else
				fprintf(stderr, "false");
			break;
		case OPTION_STRING:
			if (*(char **)options[i].value != NULL)
				fprintf(stderr, "\"%s\"", *(char **)options[i].value);
			else
				fprintf(stderr, "NONE");
			break;
		case OPTION_INT:
			fprintf(stderr, "%d", *(int *)options[i].value);
			break;
		case OPTION_LONG:
			fprintf(stderr, "%ld", *(long *)options[i].value);
			break;
		case OPTION_FLOAT:
			fprintf(stderr, "%f", *(float *)options[i].value);
			break;
		case OPTION_HEX:
			fprintf(stderr, "0x%8.8x", *(int *)options[i].value);
			break;
		case OPTION_BOOL:
			fprintf(stderr, "%ld", *(long *)options[i].value);
			break;
		}
		fprintf(stderr, "\n");
	}
	fprintf(stderr, "\n");
	exit(-1);
}

/* Returns 0 at the first unknown option. */
int Option(int argc, char **argv)
{
	int ok = 1;
	int i;
	int used;
	char *arg;

	if (getenv(PROGRAM_NAME) != NULL)
		VerboseFlag = 1;
	i = 1;
	while (i < argc && ok == 1) {
		arg = argv[i];
		if (*arg == '-') {
			arg++;
			ok = SetOption(arg, strlen(arg), argv[i + 1], 0, &used);
			i += used;
		} else {
			pSrcFilename = arg;
			i++;
		}
	}
	return ok;
}

/* Reads the option file in the home directory of the user. Unused. */
int ReadUserOptionFile(void)
{
	char path[4096];

	sprintf(path, "%s%c%s", GetHomeDirectory(GetUserName()), DIR_SEPARATOR, OPTION_FILE_NAME);
	CollapseRuns(path, DIR_SEPARATOR);
	return ReadOptionFile(path);
}

/* Lines "name: value"; # starts a comment line. Returns the result of the last option, or -1. */
static int ReadOptionFile(const char *path)
{
	int ok = 1;
	int lineNo;
	FILE *fp;
	char line[256];
	char *p;
	char *arg;
	int nameLength;
	int used;

	if (getenv(PROGRAM_NAME) != NULL)
		VerboseFlag = 1;
	if ((fp = fopen(path, "r")) == NULL)
		return -1;
	lineNo = 0;
	while (fgets(line, sizeof(line), fp) != NULL) {
		p = SkipBlanks(line);
		lineNo++;
		if (p != NULL && *p != '\0' && *(p + strlen(p) - 1) == '\n')
			*(p + strlen(p) - 1) = '\0';
		if (*p == '#' || *p == '\0')
			continue;
		arg = SkipName(p, &nameLength);
		ok = SetOption(p, nameLength, arg, 1, &used);
		if (!ok)
			fprintf(stdout, "Syntax error in %d. %s\n", lineNo, line);
	}
	fclose(fp);
	return ok;
}

/* Sets the option `name` from `arg`; `*used` is the number of arguments consumed, the name included.
 * Returns 0 when the option is unknown or its argument is missing. */
static int SetOption(const char *name, int nameLength, char *arg, int copyArg, int *used)
{
	int ok = 1;
	OptionEntry key;
	OptionEntry *option;
	unsigned int hex;

	if (name == NULL || *name == '\0')
		return 0;
	SortOptions();
	SortBoolNames();
	*used = 0;
	key.name = malloc(nameLength + 1);
	strncpy((char *)key.name, name, nameLength);
	((char *)key.name)[nameLength] = '\0';
	option = bsearch(&key, options, COUNT(options), sizeof(options[0]), CompareOptions);
	free((char *)key.name);
	if (option == NULL)
		return 0;

	(*used)++;
	switch (option->type) {
	case OPTION_COMMENT:
		break;
	case OPTION_FLAG:
		*(int *)option->value = option->setValue;
		if (DebugFlag == 1)
			fprintf(stdout, "OPTION: %s=%d\n", option->name, option->setValue);
		break;
	case OPTION_STRING:
	case OPTION_INT:
	case OPTION_LONG:
	case OPTION_FLOAT:
	case OPTION_BOOL:
	case OPTION_HEX:
		if (arg == NULL || *arg == '\0') {
			ok = 0;
			break;
		}
		(*used)++;
		switch (option->type) {
		case OPTION_STRING:
			if (!copyArg)
				*(char **)option->value = arg;
			else
				*(char **)option->value = strdup(arg);
			if (DebugFlag == 1)
				fprintf(stdout, "OPTION: %s=%s\n", option->name, *(char **)option->value);
			break;
		case OPTION_INT:
			*(int *)option->value = atoi(arg);
			if (DebugFlag == 1)
				fprintf(stdout, "OPTION: %s=%d\n", option->name, *(int *)option->value);
			break;
		case OPTION_LONG:
			*(long *)option->value = atol(arg);
			if (DebugFlag == 1)
				fprintf(stdout, "OPTION: %s=%ld\n", option->name, *(long *)option->value);
			break;
		case OPTION_FLOAT:
			*(float *)option->value = atof(arg);
			if (DebugFlag == 1)
				fprintf(stdout, "OPTION: %s=%f\n", option->name, *(float *)option->value);
			break;
		case OPTION_HEX:
			sscanf(arg, "%x", &hex);
			*(unsigned int *)option->value = hex;
			if (DebugFlag == 1)
				fprintf(stdout, "OPTION: %s=0x%8.8lx\n", option->name, *(unsigned long *)option->value);
			break;
		case OPTION_BOOL:
			*(int *)option->value = FindBool(arg);
			if (DebugFlag == 1)
				fprintf(stdout, "OPTION: %s=%s(=%d)\n", option->name, arg, *(int *)option->value);
			if (*(int *)option->value < 0)
				ok = 0;
			break;
		}
		break;
	default:
		ok = 0;
		break;
	}
	return ok;
}

static int CompareOptions(const void *a, const void *b)
{
	return strcmp(((const OptionEntry *)a)->name, ((const OptionEntry *)b)->name);
}

static int CompareBoolNames(const void *a, const void *b)
{
	return strcmp(((const BoolName *)a)->name, ((const BoolName *)b)->name);
}

/* Replaces each run of `c` in `str` with one. */
static char *CollapseRuns(char *str, char c)
{
	char *src = str;
	char *dst = str;

	while ((*dst = *src) != '\0') {
		src++;
		while (*dst == c && *src == c)
			src++;
		dst++;
	}
	return str;
}

static int FindBool(const char *name)
{
	BoolName key;
	BoolName *found;

	key.name = name;
	found = bsearch(&key, boolNames, COUNT(boolNames), sizeof(boolNames[0]), CompareBoolNames);
	if (found == NULL)
		return -1;
	return found->value;
}

static void SortOptions(void)
{
	static int sorted = 0;

	if (sorted == 1)
		return;
	sorted = 1;
	qsort(options, COUNT(options), sizeof(options[0]), CompareOptions);
}

static void SortBoolNames(void)
{
	static int sorted = 0;

	if (sorted == 1)
		return;
	sorted = 1;
	qsort(boolNames, COUNT(boolNames), sizeof(boolNames[0]), CompareBoolNames);
}

static char *SkipBlanks(char *p)
{
	while (*p == ' ' || *p == '\t')
		p++;
	return p;
}

/* Returns the value after "name:" and the length of the name. */
static char *SkipName(char *p, int *nameLength)
{
	*nameLength = 0;
	if (p == NULL)
		return NULL;
	while (*p != '\0') {
		if (*p == ':') {
			p++;
			break;
		}
		(*nameLength)++;
		p++;
	}
	while (*p == ' ' || *p == '\t')
		p++;
	return p;
}

static char *GetHomeDirectory(const char *userName)
{
	static char *home = NULL;
	char *dir = NULL;
	struct passwd *pw;

	if (home != NULL) {
		free(home);
		home = NULL;
	}
	if (userName != NULL) {
		setpwent();
		pw = getpwnam(userName);
		if (pw != NULL)
			dir = pw->pw_dir;
		endpwent();
	}
	if (dir != NULL)
		home = strdup(dir);
	return home;
}

static char *GetUserName(void)
{
	static char *userName = NULL;
	char *name = NULL;
	struct passwd *pw;

	if (userName != NULL) {
		free(userName);
		userName = NULL;
	}
	setpwent();
	pw = getpwuid(geteuid());
	if (pw != NULL)
		name = pw->pw_name;
	endpwent();
	if (name != NULL)
		userName = strdup(name);
	return userName;
}
