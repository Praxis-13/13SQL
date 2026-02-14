#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>

static int is_whitespace_only(const char *s)
{
    while (*s)
    {
        if (!isspace((unsigned char)*s))
            return 0;
        s++;
    }
    return 1;
}

int main(void)
{
    char line[1024];

    while (1)
    {
        write(1, "13db > ", 7);

        if (!fgets(line, sizeof(line), stdin))
            break;

        line[strcspn(line, "\n")] = '\0';

        if (line[0] == '\0' || is_whitespace_only(line))
            continue;

        if (strcmp(line, "exit") == 0)
        {
            write(1, "Bye!\n", 5);
            return 0;
        }

        // TODO:
        // parse_result = parse(line);
        // if parse_error -> print error; continue;
        // exec(parse_result);
    }
    return 0;
}

   
