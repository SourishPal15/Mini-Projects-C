#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#define MAX_WORD_LENGTH 24
#define MIN_WORDS_REQUIRED 10
#define TIMESTAMP_LENGTH 20
#define DIFFICULTY_NAME_LENGTH 16
#define RESULTS_DIRECTORY "results"
#define RESULTS_FILE_PATH "results/results.txt"

typedef struct {
    char **words;
    size_t count;
    size_t capacity;
} WordBank;

typedef enum {
    LOAD_OK,
    LOAD_FILE_ERROR,
    LOAD_EMPTY,
    LOAD_TOO_FEW_WORDS,
    LOAD_MEMORY_ERROR
} LoadStatus;

typedef struct {
    char timestamp[TIMESTAMP_LENGTH];
    char difficulty[DIFFICULTY_NAME_LENGTH];
    int word_count;
    double time_seconds;
    double gross_wpm;
    double net_wpm;
    double accuracy;
} TestResult;

typedef struct {
    TestResult *items;
    size_t count;
    size_t capacity;
} ResultList;

LoadStatus load_word_bank(const char *path, WordBank *bank);
void free_word_bank(WordBank *bank);
const char *load_status_message(LoadStatus status);

void get_current_timestamp(char *buffer, size_t size);
int save_result(const TestResult *result);
int load_results(ResultList *list);
void free_results(ResultList *list);
int get_best_net_wpm(double *best);
void view_previous_results(void);
void view_personal_best(void);

#endif
