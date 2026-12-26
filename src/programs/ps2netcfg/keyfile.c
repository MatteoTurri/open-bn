/*
 * Files with one setting per line, such as KEY=value: finds and removes lines by the text they start with, adds a line
 * at the end. The search skips the lines that start with '#'.
 */

#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "ps2netcfg.h"

/* Copies the first line that starts with key to line, which has KEY_LINE_SIZE bytes, without its newline. */
int get_line(const char *path, const char *key, char *line)
{
	FILE *file;

	file = fopen(path, "r");
	if (file == NULL)
		goto error;
	for (;;) {
		if (fgets(line, KEY_LINE_SIZE, file) == NULL)
			goto error;
		if (line[0] == '#' || line[0] == '\n')
			continue;
		if (strncmp(key, line, strlen(key)) == 0)
			break;
	}
	line[strlen(line) - 1] = '\0'; /* NOTE: bug: a last line without a newline loses its last character */
	fclose(file);
	return 0;

error:
	if (file != NULL)
		fclose(file);
	return -1;
}

/* Adds a line at the end of a file. */
int add_line(const char *path, const char *line)
{
	FILE *file;

	file = fopen(path, "a");
	if (file == NULL)
		goto error;
	if (fprintf(file, "%s\n", line) < 0)
		goto error;
	fclose(file);
	return 0;

error:
	if (file != NULL)
		fclose(file);
	return -1;
}

/* Removes every line that starts with key: the others go to a new file, which takes the place of the old one. */
int del_line(const char *path, const char *key)
{
	char new_path[PATH_MAX];
	char line[KEY_LINE_SIZE];
	FILE *in = NULL;
	FILE *out = NULL;

	strcpy(new_path, path);
	strcat(new_path, ".bnux");
	in = fopen(path, "r");
	if (in == NULL)
		goto error;
	out = fopen(new_path, "w");
	if (out == NULL)
		goto error;
	while (fgets(line, sizeof(line), in) != NULL) {
		if (strncmp(key, line, strlen(key)) != 0) {
			if (fprintf(out, "%s", line) < 0)
				goto error;
		}
	}
	fclose(in);
	fclose(out);
	rename(new_path, path);
	return 0;

error:
	if (in != NULL)
		fclose(in);
	if (out != NULL)
		fclose(out);
	return -1;
}
