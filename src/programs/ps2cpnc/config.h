/*
 * Settings files: lines of text, each of them a line of columns. The first column is the name of the line.
 */

#ifndef PS2CPNC_CONFIG_H
#define PS2CPNC_CONFIG_H

#define COLUMN_SIZE 128
#define LINE_COLUMNS 32
#define CONFIG_LINES 100

/* The first empty column ends the line. */
typedef struct {
	char column[LINE_COLUMNS][COLUMN_SIZE];
} line_t; /* size = 0x1000 */

/* A line whose first character is CONFIG_END ends the settings. */
typedef struct {
	line_t line[CONFIG_LINES];
} config_t; /* size = 0x64000 */

#define CONFIG_END (-1)

/* The functions that return int give 0, or -1 on error or if nothing is found, except count_lines. */

/* Files */
int read_config(const char *path, config_t *config);
int write_config(const char *path, config_t *config, char separator);

/* Lines of the settings */
void init_config(config_t *config);
int print_config(config_t *config);
int count_lines(config_t *config);
int find_line(config_t *config, const char *name, line_t **found);
int find_line_ex(config_t *config, const char *name, line_t **found, int *index);
int find_line_index(config_t *config, const char *name, int *index);
int append_line(config_t *config, line_t *line);
int delete_line(config_t *config, const char *name);
int join_configs(config_t *first, config_t *second, config_t *joined);
int get_string(config_t *config, const char *name, int index, char *value);

/* Columns of a line */
int parse(char *text, line_t *line);
int find_column(line_t *line, const char *value, int *index);
int get_column(line_t *line, int index, char *value);
int append_string(line_t *line, const char *value);
int add_quotation(char *value, char mark);

#endif
