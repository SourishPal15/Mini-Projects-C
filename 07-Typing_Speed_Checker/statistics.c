#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <windows.h>
#include "statistics.h"

int timer_start(Timer *timer)
{
    LARGE_INTEGER frequency;
    LARGE_INTEGER counter;

    if (timer == NULL) {
        return 0;
    }

    timer->running = 0;

    if (!QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0) {
        return 0;
    }

    if (!QueryPerformanceCounter(&counter)) {
        return 0;
    }

    timer->frequency = (long long)frequency.QuadPart;
    timer->start_ticks = (long long)counter.QuadPart;
    timer->running = 1;

    return 1;
}

double timer_stop(Timer *timer)
{
    LARGE_INTEGER counter;
    double elapsed;

    if (timer == NULL || !timer->running) {
        return 0.0;
    }

    if (!QueryPerformanceCounter(&counter)) {
        return 0.0;
    }

    timer->running = 0;
    elapsed = (double)((long long)counter.QuadPart - timer->start_ticks) / (double)timer->frequency;

    if (elapsed < 0.0) {
        elapsed = 0.0;
    }

    return elapsed;
}

size_t count_words(const char *text)
{
    size_t count = 0;
    int in_word = 0;

    if (text == NULL) {
        return 0;
    }

    while (*text != '\0') {
        if (isspace((unsigned char)*text)) {
            in_word = 0;
        } else if (!in_word) {
            in_word = 1;
            count++;
        }
        text++;
    }

    return count;
}

double calculate_accuracy(size_t correct_characters, size_t total_characters)
{
    if (total_characters == 0) {
        return 0.0;
    }

    return ((double)correct_characters / (double)total_characters) * 100.0;
}

double calculate_gross_wpm(size_t total_characters, double time_seconds)
{
    double time_minutes;

    if (time_seconds <= 0.0 || total_characters == 0) {
        return 0.0;
    }

    time_minutes = time_seconds / 60.0;

    return (double)total_characters / (5.0 * time_minutes);
}

double calculate_net_wpm(double gross_wpm, double accuracy)
{
    if (gross_wpm <= 0.0 || accuracy <= 0.0) {
        return 0.0;
    }

    return gross_wpm * (accuracy / 100.0);
}

void calculate_statistics(const char *passage, const char *typed_text, double time_seconds, TypingStats *stats)
{
    size_t passage_length;
    size_t typed_length;
    size_t index;
    size_t correct = 0;

    if (stats == NULL) {
        return;
    }

    memset(stats, 0, sizeof(*stats));

    if (passage == NULL || typed_text == NULL) {
        return;
    }

    passage_length = strlen(passage);
    typed_length = strlen(typed_text);

    for (index = 0; index < typed_length; index++) {
        if (index < passage_length && typed_text[index] == passage[index]) {
            correct++;
        }
    }

    stats->time_seconds = time_seconds;
    stats->total_characters = typed_length;
    stats->total_words = count_words(typed_text);
    stats->correct_characters = correct;
    stats->incorrect_characters = typed_length - correct;
    stats->accuracy = calculate_accuracy(correct, typed_length);
    stats->gross_wpm = calculate_gross_wpm(typed_length, time_seconds);
    stats->net_wpm = calculate_net_wpm(stats->gross_wpm, stats->accuracy);

    if (passage_length > 0) {
        stats->completion = ((double)typed_length / (double)passage_length) * 100.0;
        if (stats->completion > 100.0) {
            stats->completion = 100.0;
        }
    }
}

void print_statistics(const TypingStats *stats)
{
    if (stats == NULL) {
        return;
    }

    printf("\n");
    printf("==========================================\n");
    printf("               TEST RESULTS\n");
    printf("==========================================\n");
    printf(" Time Taken            : %.2f seconds\n", stats->time_seconds);
    printf(" Total Characters Typed: %lu\n", (unsigned long)stats->total_characters);
    printf(" Total Words Typed     : %lu\n", (unsigned long)stats->total_words);
    printf(" Correct Characters    : %lu\n", (unsigned long)stats->correct_characters);
    printf(" Incorrect Characters  : %lu\n", (unsigned long)stats->incorrect_characters);
    printf(" Passage Completed     : %.1f%%\n", stats->completion);
    printf("------------------------------------------\n");
    printf(" Accuracy              : %.2f%%\n", stats->accuracy);
    printf(" Gross WPM (raw speed) : %.2f\n", stats->gross_wpm);
    printf(" Net WPM (after errors): %.2f\n", stats->net_wpm);
    printf("==========================================\n");
}
