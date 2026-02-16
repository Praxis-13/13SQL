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
    write(1,"13DB: Release 0.0.1 - Development\n", 34);
    write(1, "MVP Database\n\n", 14);
    write(1, "Type \"exit\" to quit\n\n", 21);
    while (1)
    {
        write(1, "13SQL > ", 8);

        if (!fgets(line, sizeof(line), stdin))
            break;

        line[strcspn(line, "\n")] = '\0';

        if (line[0] == '\0' || is_whitespace_only(line))
            continue;

        if (strcmp(line, "exit") == 0)
        {
            write(1, "Bye! see you later \n", 21);
            return 0;
        }

        // TODO:
        // parse_result = parse(line);
        // if parse_error -> print error; continue;
        // exec(parse_result);
    }
    return 0;
}

   
