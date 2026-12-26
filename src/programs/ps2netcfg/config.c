/*
 * Settings files: reads a file into lines of columns, searches and edits the lines, writes them back.
 */

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "config.h"

#define BUF_SIZE 512

static FILE *g_file = NULL; /* the open settings file, read by read_text */

/* Goes over the columns of a line without any output. */
static void print_line(line_t *line)
{
	int i;

	for (i = 0; line->column[i][0] != '\0'; i++)
		;
}

static void skip_separators(char **text)
{
	for (;;) {
		if (**text == ' ' || **text == '\t' || **text == '\n' || **text == '=')
			(*text)++;
		else
			break;
	}
}

/* Copies the word at *text, up to a separator, and moves *text past it; -1 if the word has
   COLUMN_SIZE - 1 characters or more. */
static int get_word(char **text, char *word)
{
	int i = 0;

	for (;;) {
		if (i == COLUMN_SIZE - 1)
			goto error;
		if (**text != ' ' && **text != '\t' && **text != '=' && **text != '\n' && **text != '\0') {
			*word = **text;
			word++;
			i++;
			(*text)++;
		} else
			break;
	}
	*word = '\0';
	return 0;

error:
	return -1;
}

/* The same for a word in double quotes, which may contain separators. */
static int get_quoted(char **text, char *word)
{
	int i; /* NOTE: bug: never initialized, so a quoted word is refused before it fills a column */

	(*text)++;
	for (;; i++) {
		if (i == COLUMN_SIZE - 1)
			goto error;
		if (**text == '"' || **text == '\n' || **text == '\0')
			break;
		*word++ = **text;
		(*text)++;
	}
	if (**text == '"')
		(*text)++;
	*word = '\0';
	return 0;

error:
	return -1;
}

/*
 * Splits a line into columns, words separated by blanks or '='. At most LINE_COLUMNS - 1; on error it returns -1 and
 * the line is empty.
 */
static int parse(char *text, line_t *line)
{
	int i = 0;

	for (;;) {
		skip_separators(&text);
		if (*text == '\0')
			break;
		if (i == LINE_COLUMNS - 1)
			goto error;
		if (*text != '"') {
			if (get_word(&text, line->column[i]) != 0)
				goto error;
		} else {
			if (get_quoted(&text, line->column[i]) != 0)
				goto error;
		}
		i++;
	}
	line->column[i][0] = '\0';
	return 0;

error:
	line->column[0][0] = '\0';
	return -1;
}

/*
 * Reads a line, joined with the next ones as long as it ends with a backslash. At the end of the file the line is
 * CONFIG_END. A last line without a newline is an error.
 */
static int read_text(char *text, size_t size)
{
	char buf[BUF_SIZE];
	size_t len;

	if (g_file == NULL)
		goto error;
	text[0] = '\0';
	for (;;) {
		errno = 0;
		if (fgets(buf, sizeof(buf), g_file) == NULL) {
			if (errno != 0)
				goto error;
			text[0] = CONFIG_END;
			text[1] = '\0';
			goto end;
		}
		len = strlen(buf);
		if (len == 0 || buf[len - 1] != '\n')
			goto error;
		if (len >= 2 && buf[len - 2] == '\\') {
			buf[len - 2] = ' ';
			buf[len - 1] = '\0';
			if (strlen(text) + strlen(buf) >= size)
				goto error;
			strcat(text, buf);
		} else
			break;
	}
	if (strlen(text) + strlen(buf) >= size)
		goto error;
	strcat(text, buf);
end:
	return 0;

error:
	return -1;
}

/* Ends the line at the first column that starts with '#'. */
static void remove_comment(line_t *line)
{
	char (*column)[COLUMN_SIZE] = line->column;

	while (**column != '\0') {
		if (**column == '#') {
			**column = '\0';
			break;
		}
		column++;
	}
}

static int read_line(line_t *line)
{
	char text[BUF_SIZE];

	if (read_text(text, sizeof(text)) != 0)
		goto error;
	if (parse(text, line) != 0)
		goto error;
	remove_comment(line);
	return 0;

error:
	return -1;
}

/* Unused. */
static int print_config(config_t *config)
{
	line_t *line = config->line;

	while (line->column[0][0] != CONFIG_END) {
		print_line(line);
		line++;
	}
	return 0;
}

static int open_config(const char *path)
{
	if (g_file != NULL)
		goto error;
	g_file = fopen(path, "r");
	if (g_file == NULL)
		goto error;
	return 0;

error:
	return -1;
}

static int close_config(void)
{
	int ret;

	if (g_file == NULL)
		goto error;
	ret = fclose(g_file);
	g_file = NULL;
	if (ret != 0)
		goto error;
	return 0;

error:
	return -1;
}

static int write_line(int fd, line_t *line, char separator)
{
	char (*column)[COLUMN_SIZE] = line->column;
	int ret;

	while (**column != '\0') {
		ret = write(fd, *column, strlen(*column));
		if (ret != strlen(*column))
			goto error;
		column++;
		if (**column != '\0') {
			ret = write(fd, &separator, 1);
			if (ret != 1)
				goto error;
		}
	}
	ret = write(fd, "\n", 1);
	if (ret != 1)
		goto error;
	return 0;

error:
	return -1;
}

int write_config(const char *path, config_t *config, char separator)
{
	line_t *line = config->line;
	int fd;

	fd = open(path, O_RDWR | O_CREAT | O_TRUNC, S_IRUSR | S_IWUSR);
	if (fd == -1)
		goto error;
	while (line->column[0][0] != CONFIG_END) {
		if (write_line(fd, line, separator) != 0)
			goto error;
		line++;
	}
	close(fd);
	return 0;

error:
	if (fd != -1 && fd != 0)
		close(fd);
	return -1;
}

/* Reads the lines of a file, without the empty ones; on error it returns -1 and the settings are empty. */
int read_config(const char *path, config_t *config)
{
	line_t line;
	int count;

	memset(config, 0, sizeof(*config));
	if (open_config(path) != 0)
		goto error;
	count = 0;
	for (;;) {
		if (count == CONFIG_LINES - 1)
			goto error;
		memset(&line, 0, sizeof(line));
		if (read_line(&line) != 0)
			goto error;
		if (line.column[0][0] == CONFIG_END)
			break;
		if (line.column[0][0] == '\n' || line.column[0][0] == '\0') /* the first is redundant as written */
			continue;
		memcpy(&config->line[count], &line, sizeof(line));
		count++;
	}
	config->line[count].column[0][0] = CONFIG_END;
	close_config();
	return 0;

error:
	close_config();
	config->line[0].column[0][0] = CONFIG_END;
	return -1;
}

int find_line(config_t *config, const char *name, line_t **found)
{
	line_t *line = config->line;

	for (;;) {
		if (line->column[0][0] == CONFIG_END)
			goto error;
		if (strcmp(line->column[0], name) != 0) {
			line++;
			continue;
		}
		*found = line;
		return 0;
	}

error:
	return -1;
}

/* Searches from the line *index, and moves *index past the line found. */
int find_line_ex(config_t *config, const char *name, line_t **found, int *index)
{
	line_t *line = &config->line[*index];
	int i = 0;

	for (;;) {
		if (line->column[0][0] == CONFIG_END)
			goto error;
		if (strcmp(line->column[0], name) != 0) {
			line++;
			i++;
			continue;
		}
		*found = line;
		i++;
		*index += i;
		return 0;
	}

error:
	return -1;
}

/* Unused. */
static int find_line_index(config_t *config, const char *name, int *index)
{
	line_t *line = config->line;
	int i = 0;

	for (;;) {
		if (line->column[0][0] == CONFIG_END)
			goto error;
		if (strcmp(line->column[0], name) != 0) {
			line++;
			i++;
			continue;
		}
		*index = i;
		return 0;
	}

error:
	return -1;
}

static int count_lines(config_t *config)
{
	int i;

	for (i = 0; config->line[i].column[0][0] != CONFIG_END; i++)
		;
	return i;
}

int find_column(line_t *line, const char *value, int *index)
{
	int i = 0;
	char (*column)[COLUMN_SIZE] = line->column;

	for (;;) {
		if (**column == '\0')
			goto error;
		if (strcmp(*column, value) != 0) {
			column++;
			i++;
			continue;
		}
		*index = i;
		return 0;
	}

error:
	return -1;
}

int get_column(line_t *line, int index, char *value)
{
	int i;

	for (i = 0;; i++) {
		if (line->column[i][0] == '\0')
			goto error;
		if (i == index)
			break;
	}
	strcpy(value, line->column[i]);
	return 0;

error:
	return -1;
}

/* Copies a column of the first line whose first column is name. */
int get_string(config_t *config, const char *name, int index, char *value)
{
	line_t *line;

	if (find_line(config, name, &line) != 0)
		goto error;
	if (get_column(line, index, value) != 0)
		goto error;
	return 0;

error:
	return -1;
}

void init_config(config_t *config)
{
	memset(config, 0, sizeof(*config));
	config->line[0].column[0][0] = CONFIG_END;
}

int append_string(line_t *line, const char *value)
{
	int i;

	if (value[0] != '\0') {
		for (i = 0; line->column[i][0] != '\0';) {
			i++;
			if (i == LINE_COLUMNS - 1)
				goto error;
		}
		strcpy(line->column[i], value);
		line->column[i + 1][0] = '\0';
	}
	return 0;

error:
	return -1;
}

int append_line(config_t *config, line_t *line)
{
	int i;

	for (i = 0; config->line[i].column[0][0] != CONFIG_END;) {
		i++;
		if (i == CONFIG_LINES - 1)
			goto error;
	}
	memcpy(&config->line[i], line, sizeof(*line));
	config->line[i + 1].column[0][0] = CONFIG_END;
	return 0;

error:
	return -1;
}

/* Removes the first line whose first column is name. */
int delete_line(config_t *config, const char *name)
{
	config_t rest;
	int deleted = 0;
	line_t *src = config->line;
	line_t *dst = rest.line;

	for (;;) {
		if (src->column[0][0] == CONFIG_END) {
			dst->column[0][0] = CONFIG_END;
			break;
		}
		if (strcmp(src->column[0], name) == 0 && !deleted) {
			src++;
			deleted = 1;
			continue;
		}
		*dst++ = *src++;
	}
	*config = rest;
	return 0;
}

/* Unused. */
static int join_configs(config_t *first, config_t *second, config_t *joined)
{
	int count1 = count_lines(first);
	int count2 = count_lines(second);

	if (count1 + count2 >= CONFIG_LINES - 1)
		goto error;
	memcpy(joined, first, count1 * sizeof(line_t));
	memcpy(&joined->line[count1], second, (count2 + 1) * sizeof(line_t));
	return 0;

error:
	return -1;
}

/* Puts mark around the value, in place: the buffer must have room for a whole column. */
int add_quotation(char *value, char mark)
{
	char buf[COLUMN_SIZE];

	if (strlen(value) >= COLUMN_SIZE - 3)
		goto error;
	buf[0] = mark;
	buf[1] = '\0';
	strcat(buf, value);
	buf[strlen(buf)] = mark;
	buf[strlen(value) + 2] = '\0';
	strcpy(value, buf);
	return 0;

error:
	return -1;
}
