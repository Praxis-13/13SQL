#include "cli/linenoise.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#define LINE_MAX_LEN 4096

static char	**g_history = NULL;
static int	g_history_len = 0;
static int	g_history_max = 1000;

static char	*mini_strdup(const char *s)
{
	size_t	len;
	char	*copy;

	if (s == NULL)
		return (NULL);
	len = strlen(s) + 1;
	copy = malloc(len);
	if (copy == NULL)
		return (NULL);
	memcpy(copy, s, len);
	return (copy);
}

static void	refresh_line(const char *prompt, const char *buf, size_t pos)
{
	size_t	len;

	len = strlen(buf);
	printf("\r\033[2K%s%s", prompt, buf);
	if (len > pos)
		printf("\033[%zuD", len - pos);
	fflush(stdout);
}

static int	enable_raw_mode(struct termios *old_term)
{
	struct termios	raw;

	if (tcgetattr(STDIN_FILENO, old_term) == -1)
		return (-1);
	raw = *old_term;
	raw.c_lflag &= (tcflag_t) ~(ICANON | ECHO);
	if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) == -1)
		return (-1);
	return (0);
}

static void	disable_raw_mode(const struct termios *old_term)
{
	tcsetattr(STDIN_FILENO, TCSANOW, old_term);
}

char	*linenoise(const char *prompt)
{
	struct termios	old_term;
	char			buffer[LINE_MAX_LEN];
	size_t			len;
	size_t			pos;
	int				history_index;
	char			c;
	char			seq[2];

	len = 0;
	pos = 0;
	history_index = g_history_len;
	buffer[0] = '\0';
	if (!isatty(STDIN_FILENO))
	{
		if (fgets(buffer, sizeof(buffer), stdin) == NULL)
			return (NULL);
		buffer[strcspn(buffer, "\n")] = '\0';
		return (mini_strdup(buffer));
	}
	if (enable_raw_mode(&old_term) == -1)
		return (NULL);
	printf("%s", prompt);
	fflush(stdout);
	while (1)
	{
		if (read(STDIN_FILENO, &c, 1) != 1)
		{
			disable_raw_mode(&old_term);
			return (NULL);
		}
		if (c == '\n' || c == '\r')
		{
			buffer[len] = '\0';
			printf("\n");
			disable_raw_mode(&old_term);
			return (mini_strdup(buffer));
		}
		if (c == 4)
		{
			printf("\n");
			disable_raw_mode(&old_term);
			return (NULL);
		}
		if (c == 12)
		{
			printf("\033[2J\033[H");
			refresh_line(prompt, buffer, pos);
			continue ;
		}
		if (c == 127 || c == 8)
		{
			if (pos > 0)
			{
				memmove(buffer + pos - 1, buffer + pos, len - pos + 1);
				pos--;
				len--;
				refresh_line(prompt, buffer, pos);
			}
			continue ;
		}
		if (c == '\033')
		{
			if (read(STDIN_FILENO, &seq[0], 1) != 1)
				continue ;
			if (read(STDIN_FILENO, &seq[1], 1) != 1)
				continue ;
			if (seq[0] == '[' && seq[1] == 'A')
			{
				if (history_index > 0)
				{
					history_index--;
					strncpy(buffer, g_history[history_index], LINE_MAX_LEN - 1);
					buffer[LINE_MAX_LEN - 1] = '\0';
					len = strlen(buffer);
					pos = len;
					refresh_line(prompt, buffer, pos);
				}
			}
			else if (seq[0] == '[' && seq[1] == 'B')
			{
				if (history_index + 1 < g_history_len)
				{
					history_index++;
					strncpy(buffer, g_history[history_index], LINE_MAX_LEN - 1);
					buffer[LINE_MAX_LEN - 1] = '\0';
				}
				else
				{
					history_index = g_history_len;
					buffer[0] = '\0';
				}
				len = strlen(buffer);
				pos = len;
				refresh_line(prompt, buffer, pos);
			}
			else if (seq[0] == '[' && seq[1] == 'D')
			{
				if (pos > 0)
				{
					pos--;
					refresh_line(prompt, buffer, pos);
				}
			}
			else if (seq[0] == '[' && seq[1] == 'C')
			{
				if (pos < len)
				{
					pos++;
					refresh_line(prompt, buffer, pos);
				}
			}
			continue ;
		}
		if (len + 1 < LINE_MAX_LEN)
		{
			memmove(buffer + pos + 1, buffer + pos, len - pos + 1);
			buffer[pos] = c;
			pos++;
			len++;
			refresh_line(prompt, buffer, pos);
		}
	}
}

void	linenoiseFree(void *ptr)
{
	free(ptr);
}

int	linenoiseHistorySetMaxLen(int len)
{
	if (len <= 0)
		return (0);
	g_history_max = len;
	return (1);
}

int	linenoiseHistoryAdd(const char *line)
{
	char	**new_history;

	if (line == NULL || line[0] == '\0')
		return (0);
	if (g_history_len > 0 && strcmp(g_history[g_history_len - 1], line) == 0)
		return (1);
	if (g_history_len >= g_history_max)
	{
		free(g_history[0]);
		memmove(g_history, g_history + 1, (size_t)(g_history_len - 1)
			* sizeof(char *));
		g_history_len--;
	}
	new_history = realloc(g_history, (size_t)(g_history_len + 1)
			* sizeof(char *));
	if (new_history == NULL)
		return (0);
	g_history = new_history;
	g_history[g_history_len] = mini_strdup(line);
	if (g_history[g_history_len] == NULL)
		return (0);
	g_history_len++;
	return (1);
}

int	linenoiseHistorySave(const char *filename)
{
	FILE	*file;
	int		i;

	file = fopen(filename, "w");
	if (file == NULL)
		return (-1);
	for (i = 0; i < g_history_len; i++)
		fprintf(file, "%s\n", g_history[i]);
	fclose(file);
	return (0);
}

int	linenoiseHistoryLoad(const char *filename)
{
	FILE	*file;
	char	line[LINE_MAX_LEN];

	file = fopen(filename, "r");
	if (file == NULL)
		return (-1);
	while (fgets(line, sizeof(line), file) != NULL)
	{
		line[strcspn(line, "\n")] = '\0';
		linenoiseHistoryAdd(line);
	}
	fclose(file);
	return (0);
}
