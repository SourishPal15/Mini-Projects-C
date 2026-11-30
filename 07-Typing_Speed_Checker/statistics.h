#ifndef STATISTICS_H
#define STATISTICS_H

#include <stddef.h>

typedef struct {
    long long frequency;
    long long start_ticks;
    int running;
} Timer;

typedef struct {
    double time_seconds;
    size_t total_characters;
    size_t total_words;
    size_t correct_characters;
    size_t incorrect_characters;
    double accuracy;
    double gross_wpm;
    double net_wpm;
    double completion;
} TypingStats;

int timer_start(Timer *timer);
double timer_stop(Timer *timer);
size_t count_words(const char *text);
double calculate_accuracy(size_t correct_characters, size_t total_characters);
double calculate_gross_wpm(size_t total_characters, double time_seconds);
double calculate_net_wpm(double gross_wpm, double accuracy);
void calculate_statistics(const char *passage, const char *typed_text, double time_seconds, TypingStats *stats);
void print_statistics(const TypingStats *stats);

#endif
