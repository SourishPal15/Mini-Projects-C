#ifndef TYPING_TEST_H
#define TYPING_TEST_H

#include <stddef.h>

#define DEFAULT_WORD_COUNT 100

typedef enum {
    DIFFICULTY_EASY = 1,
    DIFFICULTY_MEDIUM = 2,
    DIFFICULTY_HARD = 3
} Difficulty;

typedef struct {
    Difficulty difficulty;
    int word_count;
} TestSettings;

void init_random(void);
const char *difficulty_name(Difficulty difficulty);
void clear_screen(void);
int read_line(char *buffer, size_t size);
int read_menu_choice(const char *prompt, int minimum, int maximum);
void wait_for_enter(const char *prompt);
void select_difficulty(TestSettings *settings);
void show_instructions(void);
void run_typing_test(const TestSettings *settings);

#endif
