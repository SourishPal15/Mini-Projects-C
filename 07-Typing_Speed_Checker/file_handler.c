#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <direct.h>
#include "file_handler.h"

#define LINE_BUFFER_SIZE 256
#define INITIAL_CAPACITY 256
#define MAX_DISPLAYED_RESULTS 20
#define DIFFICULTY_LABEL_COUNT 3

#define READ_OK 1
#define READ_END 0
#define READ_TOO_LONG -1

static const char *difficulty_labels[DIFFICULTY_LABEL_COUNT] = {"Easy", "Medium", "Hard"};

static int read_file_line(FILE *file, char *buffer, size_t size)
{
    size_t length;
    int character;

    if (fgets(buffer, (int)size, file) == NULL) {
        return READ_END;
    }

    length = strlen(buffer);

    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
        return READ_OK;
    }

    if (feof(file)) {
        return READ_OK;
    }

    while ((character = fgetc(file)) != '\n' && character != EOF) {
    }

    return READ_TOO_LONG;
}

static char *trim_whitespace(char *text)
{
    char *end;

    while (*text != '\0' && isspace((unsigned char)*text)) {
        text++;
    }

    if (*text == '\0') {
        return text;
    }

    end = text + strlen(text) - 1;

    while (end > text && isspace((unsigned char)*end)) {
        *end = '\0';
        end--;
    }

    return text;
}

static int is_valid_word(const char *word)
{
    size_t length = strlen(word);
    size_t index;

    if (length == 0 || length > MAX_WORD_LENGTH) {
        return 0;
    }

    if (!isalpha((unsigned char)word[0]) || !isalpha((unsigned char)word[length - 1])) {
        return 0;
    }

    for (index = 0; index < length; index++) {
        if (!isalpha((unsigned char)word[index]) && word[index] != '\'' && word[index] != '-') {
            return 0;
        }
    }

    return 1;
}

static int append_word(WordBank *bank, const char *word)
{
    char **resized;
    char *copy;
    size_t new_capacity;
    size_t length = strlen(word);

    if (bank->count == bank->capacity) {
        new_capacity = bank->capacity == 0 ? INITIAL_CAPACITY : bank->capacity * 2;
        resized = (char **)realloc(bank->words, new_capacity * sizeof(char *));
        if (resized == NULL) {
            return 0;
        }
        bank->words = resized;
        bank->capacity = new_capacity;
    }

    copy = (char *)malloc(length + 1);
    if (copy == NULL) {
        return 0;
    }

    memcpy(copy, word, length + 1);
    bank->words[bank->count] = copy;
    bank->count++;

    return 1;
}

void free_word_bank(WordBank *bank)
{
    size_t index;

    if (bank == NULL) {
        return;
    }

    for (index = 0; index < bank->count; index++) {
        free(bank->words[index]);
    }

    free(bank->words);
    bank->words = NULL;
    bank->count = 0;
    bank->capacity = 0;
}

LoadStatus load_word_bank(const char *path, WordBank *bank)
{
    FILE *file;
    char line[LINE_BUFFER_SIZE];
    char *word;
    int status;
    int first_line = 1;
    size_t length;

    bank->words = NULL;
    bank->count = 0;
    bank->capacity = 0;

    file = fopen(path, "r");
    if (file == NULL) {
        return LOAD_FILE_ERROR;
    }

    while ((status = read_file_line(file, line, sizeof(line))) != READ_END) {
        if (first_line) {
            first_line = 0;
            length = strlen(line);
            if (length >= 3 && (unsigned char)line[0] == 0xEF &&
                (unsigned char)line[1] == 0xBB && (unsigned char)line[2] == 0xBF) {
                memmove(line, line + 3, length - 2);
            }
        }

        if (status == READ_TOO_LONG) {
            continue;
        }

        word = trim_whitespace(line);

        if (!is_valid_word(word)) {
            continue;
        }

        if (!append_word(bank, word)) {
            fclose(file);
            free_word_bank(bank);
            return LOAD_MEMORY_ERROR;
        }
    }

    if (ferror(file)) {
        fclose(file);
        free_word_bank(bank);
        return LOAD_FILE_ERROR;
    }

    fclose(file);

    if (bank->count == 0) {
        free_word_bank(bank);
        return LOAD_EMPTY;
    }

    if (bank->count < MIN_WORDS_REQUIRED) {
        free_word_bank(bank);
        return LOAD_TOO_FEW_WORDS;
    }

    return LOAD_OK;
}

const char *load_status_message(LoadStatus status)
{
    switch (status) {
        case LOAD_OK:
            return "The word bank was loaded successfully.";
        case LOAD_FILE_ERROR:
            return "The word bank file is missing or cannot be read. Run the program from the project folder.";
        case LOAD_EMPTY:
            return "The word bank file contains no valid words.";
        case LOAD_TOO_FEW_WORDS:
            return "The word bank file does not contain enough valid words (at least 10 are required).";
        case LOAD_MEMORY_ERROR:
            return "Not enough memory to load the word bank.";
    }

    return "An unknown error occurred while loading the word bank.";
}

void get_current_timestamp(char *buffer, size_t size)
{
    time_t now = time(NULL);
    struct tm *local_time = localtime(&now);

    if (local_time == NULL || strftime(buffer, size, "%Y-%m-%d %H:%M:%S", local_time) == 0) {
        snprintf(buffer, size, "unknown");
    }
}

int save_result(const TestResult *result)
{
    FILE *file;

    if (result == NULL) {
        return 0;
    }

    (void)_mkdir(RESULTS_DIRECTORY);

    file = fopen(RESULTS_FILE_PATH, "a");
    if (file == NULL) {
        return 0;
    }

    if (fprintf(file, "%s|%s|%d|%.2f|%.2f|%.2f|%.2f\n",
                result->timestamp,
                result->difficulty,
                result->word_count,
                result->time_seconds,
                result->gross_wpm,
                result->net_wpm,
                result->accuracy) < 0) {
        fclose(file);
        return 0;
    }

    if (fclose(file) != 0) {
        return 0;
    }

    return 1;
}

static int parse_result_line(const char *line, TestResult *result)
{
    char timestamp[TIMESTAMP_LENGTH];
    char difficulty[DIFFICULTY_NAME_LENGTH];
    int word_count;
    double time_seconds;
    double gross_wpm;
    double net_wpm;
    double accuracy;
    int fields;

    fields = sscanf(line, "%19[^|]|%15[^|]|%d|%lf|%lf|%lf|%lf",
                    timestamp, difficulty, &word_count,
                    &time_seconds, &gross_wpm, &net_wpm, &accuracy);

    if (fields != 7) {
        return 0;
    }

    if (word_count <= 0 || time_seconds < 0.0 || gross_wpm < 0.0 ||
        net_wpm < 0.0 || accuracy < 0.0 || accuracy > 100.0) {
        return 0;
    }

    memcpy(result->timestamp, timestamp, TIMESTAMP_LENGTH);
    memcpy(result->difficulty, difficulty, DIFFICULTY_NAME_LENGTH);
    result->word_count = word_count;
    result->time_seconds = time_seconds;
    result->gross_wpm = gross_wpm;
    result->net_wpm = net_wpm;
    result->accuracy = accuracy;

    return 1;
}

static int append_result(ResultList *list, const TestResult *result)
{
    TestResult *resized;
    size_t new_capacity;

    if (list->count == list->capacity) {
        new_capacity = list->capacity == 0 ? 32 : list->capacity * 2;
        resized = (TestResult *)realloc(list->items, new_capacity * sizeof(TestResult));
        if (resized == NULL) {
            return 0;
        }
        list->items = resized;
        list->capacity = new_capacity;
    }

    list->items[list->count] = *result;
    list->count++;

    return 1;
}

int load_results(ResultList *list)
{
    FILE *file;
    char line[LINE_BUFFER_SIZE];
    TestResult result;
    int status;

    list->items = NULL;
    list->count = 0;
    list->capacity = 0;

    file = fopen(RESULTS_FILE_PATH, "r");
    if (file == NULL) {
        return 1;
    }

    while ((status = read_file_line(file, line, sizeof(line))) != READ_END) {
        if (status == READ_TOO_LONG) {
            continue;
        }

        if (!parse_result_line(line, &result)) {
            continue;
        }

        if (!append_result(list, &result)) {
            fclose(file);
            free_results(list);
            return 0;
        }
    }

    fclose(file);
    return 1;
}

void free_results(ResultList *list)
{
    if (list == NULL) {
        return;
    }

    free(list->items);
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

int get_best_net_wpm(double *best)
{
    ResultList list;
    size_t index;
    int found = 0;

    if (best == NULL || !load_results(&list)) {
        return 0;
    }

    for (index = 0; index < list.count; index++) {
        if (!found || list.items[index].net_wpm > *best) {
            *best = list.items[index].net_wpm;
            found = 1;
        }
    }

    free_results(&list);
    return found;
}

void view_previous_results(void)
{
    ResultList list;
    size_t start;
    size_t index;

    if (!load_results(&list)) {
        printf("Not enough memory to read the saved results.\n");
        return;
    }

    printf("==============================================================================\n");
    printf("                              PREVIOUS RESULTS\n");
    printf("==============================================================================\n");

    if (list.count == 0) {
        printf("\nNo previous results found. Complete a typing test to record one.\n");
        free_results(&list);
        return;
    }

    start = list.count > MAX_DISPLAYED_RESULTS ? list.count - MAX_DISPLAYED_RESULTS : 0;

    printf("%-4s %-19s %-9s %5s %9s %7s %7s %9s\n",
           "No.", "Date & Time", "Level", "Words", "Time(s)", "Gross", "Net", "Accuracy");
    printf("------------------------------------------------------------------------------\n");

    for (index = start; index < list.count; index++) {
        printf("%-4lu %-19s %-9s %5d %9.2f %7.2f %7.2f %8.2f%%\n",
               (unsigned long)(index + 1),
               list.items[index].timestamp,
               list.items[index].difficulty,
               list.items[index].word_count,
               list.items[index].time_seconds,
               list.items[index].gross_wpm,
               list.items[index].net_wpm,
               list.items[index].accuracy);
    }

    printf("------------------------------------------------------------------------------\n");
    printf("Showing %lu of %lu saved result(s). Gross and Net are in words per minute.\n",
           (unsigned long)(list.count - start),
           (unsigned long)list.count);

    free_results(&list);
}

static void print_best_record(const TestResult *record)
{
    printf("   Net WPM   : %.2f\n", record->net_wpm);
    printf("   Gross WPM : %.2f\n", record->gross_wpm);
    printf("   Accuracy  : %.2f%%\n", record->accuracy);
    printf("   Level     : %s (%d words)\n", record->difficulty, record->word_count);
    printf("   Time      : %.2f seconds\n", record->time_seconds);
    printf("   Date      : %s\n", record->timestamp);
}

void view_personal_best(void)
{
    ResultList list;
    size_t index;
    size_t best_index = 0;
    size_t level_best_index;
    int level;
    int level_found;

    if (!load_results(&list)) {
        printf("Not enough memory to read the saved results.\n");
        return;
    }

    printf("==========================================\n");
    printf("              PERSONAL BEST\n");
    printf("==========================================\n");

    if (list.count == 0) {
        printf("\nNo results recorded yet. Complete a typing test to set your personal best.\n");
        free_results(&list);
        return;
    }

    for (index = 1; index < list.count; index++) {
        if (list.items[index].net_wpm > list.items[best_index].net_wpm) {
            best_index = index;
        }
    }

    printf("\n Overall best net WPM:\n");
    print_best_record(&list.items[best_index]);

    printf("\n Best net WPM by difficulty:\n");

    for (level = 0; level < DIFFICULTY_LABEL_COUNT; level++) {
        level_found = 0;
        level_best_index = 0;

        for (index = 0; index < list.count; index++) {
            if (strcmp(list.items[index].difficulty, difficulty_labels[level]) != 0) {
                continue;
            }
            if (!level_found || list.items[index].net_wpm > list.items[level_best_index].net_wpm) {
                level_best_index = index;
                level_found = 1;
            }
        }

        if (level_found) {
            printf("   %-7s: %.2f net WPM (%.2f%% accuracy)\n",
                   difficulty_labels[level],
                   list.items[level_best_index].net_wpm,
                   list.items[level_best_index].accuracy);
        } else {
            printf("   %-7s: no results yet\n", difficulty_labels[level]);
        }
    }

    printf("\n Total tests completed: %lu\n", (unsigned long)list.count);

    free_results(&list);
}
