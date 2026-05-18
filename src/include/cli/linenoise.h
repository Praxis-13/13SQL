#ifndef MINI_LINENOISE_H
#define MINI_LINENOISE_H

#ifdef __cplusplus
extern "C" {
#endif

char* linenoise(const char* prompt);
void  linenoiseFree(void* ptr);

int linenoiseHistoryAdd(const char* line);
int linenoiseHistorySave(const char* filename);
int linenoiseHistoryLoad(const char* filename);
int linenoiseHistorySetMaxLen(int len);

#ifdef __cplusplus
}
#endif

#endif
