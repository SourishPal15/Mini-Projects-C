#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <conio.h>
#include <windows.h>
#include "typing_test.h"
#include "file_handler.h"
#include "statistics.h"

#define INPUT_BUFFER_SIZE 64
#define DISPLAY_LINE_WIDTH 70
#define CAPTURE_LIMIT_FACTOR 2
#define COMMA_PERCENT 65
#define WORD_COUNT_OPTIONS 4

typedef struct {
    int capital_chance;
    int punctuation_chance;
} DifficultyProfile;

typedef enum {
    CAPTURE_OK,
    CAPTURE_CANCELLED,
    CAPTURE_ERROR
} CaptureStatus;

static int random_initialized = 0;

void init_random(void)
{
    LARGE_INTEGER counter;
    unsigned int seed;

    if (random_initialized) {
        return;
    }

    seed = (unsigned int)time(NULL);

    if (QueryPerformanceCounter(&counter)) {
        seed ^= (unsigned int)counter.QuadPart;
    }

    srand(seed);
    random_initialized = 1;
}

static size_t random_index(size_t limit)
{
    unsigned long value;

    if (limit == 0) {
        return 0;
    }

    value = ((unsigned long)rand() << 15) ^ (unsigned long)rand();

    return (size_t)(value % (unsigned long)limit);
}

static int random_percent(void)
{
    return (int)random_index(100);
}

const char *difficulty_name(Difficulty difficulty)
{
    switch (difficulty) {
        case DIFFICULTY_EASY:
            return "Easy";
        case DIFFICULTY_MEDIUM:
            return "Medium";
        case DIFFICULTY_HARD:
            return "Hard";
    }

    return "Medium";
}

static const char *difficulty_word_file(Difficulty difficulty)
{
    switch (difficulty) {
        case DIFFICULTY_EASY:
            return "words/easy.txt";
        case DIFFICULTY_MEDIUM:
            return "words/medium.txt";
        case DIFFICULTY_HARD:
            return "words/hard.txt";
    }

    return "words/medium.txt";
}

static DifficultyProfile get_profile(Difficulty difficulty)
{
    DifficultyProfile profile;

    switch (difficulty) {
        case DIFFICULTY_EASY:
            profile.capital_chance = 2;
            profile.punctuation_chance = 3;
            break;
        case DIFFICULTY_HARD:
            profile.capital_chance = 22;
            profile.punctuation_chance = 16;
            break;
        case DIFFICULTY_MEDIUM:
        default:
            profile.capital_chance = 10;
            profile.punctuation_chance = 9;
            break;
    }

    return profile;
}

void clear_screen(void)
{
    int status = system("cls");

    (void)status;
}

int read_line(char *buffer, size_t size)
{
    size_t length;
    int character;

    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }

    length = strlen(buffer);

    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
    } else {
        while ((character = getchar()) != '\n' && character != EOF) {
        }
    }

    return 1;
}

static int is_blank(const char *text)
{
    while (*text != '\0') {
        if (!isspace((unsigned char)*text)) {
            return 0;
        }
        text++;
    }

    return 1;
}

int read_menu_choice(const char *prompt, int minimum, int maximum)
{
    char input[INPUT_BUFFER_SIZE];
    char *end;
    long value;

    while (1) {
        printf("%s", prompt);
        fflush(stdout);

        if (!read_line(input, sizeof(input))) {
            return -1;
        }

        value = strtol(input, &end, 10);

        while (*end != '\0' && isspace((unsigned char)*end)) {
            end++;
        }

        if (end == input || *end != '\0' || value < minimum || value > maximum) {
            printf("Invalid input. Please enter a number between %d and %d.\n", minimum, maximum);
            continue;
        }

        return (int)value;
    }
}

void wait_for_enter(const char *prompt)
{
    char input[INPUT_BUFFER_SIZE];

    printf("%s", prompt);
    fflush(stdout);
    read_line(input, sizeof(input));
}

static int ask_yes_no(const char *prompt)
{
    char input[INPUT_BUFFER_SIZE];
    char *cursor;

    while (1) {
        printf("%s", prompt);
        fflush(stdout);

        if (!read_line(input, sizeof(input))) {
            return 0;
        }

        cursor = input;
        while (*cursor != '\0' && isspace((unsigned char)*cursor)) {
            cursor++;
        }

        if (*cursor == 'y' || *cursor == 'Y') {
            return 1;
        }

        if (*cursor == 'n' || *cursor == 'N') {
            return 0;
        }

        printf("Please enter y or n.\n");
    }
}

static void select_word_count(TestSettings *settings)
{
    static const int options[WORD_COUNT_OPTIONS] = {25, 50, 100, 200};
    char input[INPUT_BUFFER_SIZE];
    char *end;
    long value;
    int index;

    while (1) {
        printf("Passage length (25, 50, 100 or 200 words) [Enter keeps %d]: ", settings->word_count);
        fflush(stdout);

        if (!read_line(input, sizeof(input))) {
            return;
        }

        if (is_blank(input)) {
            return;
        }

        value = strtol(input, &end, 10);

        while (*end != '\0' && isspace((unsigned char)*end)) {
            end++;
        }

        if (end != input && *end == '\0') {
            for (index = 0; index < WORD_COUNT_OPTIONS; index++) {
                if (value == options[index]) {
                    settings->word_count = options[index];
                    return;
                }
            }
        }

        printf("Invalid passage length. Please choose 25, 50, 100 or 200.\n");
    }
}

void select_difficulty(TestSettings *settings)
{
    int choice;

    clear_screen();
    printf("==========================================\n");
    printf("            SELECT DIFFICULTY\n");
    printf("==========================================\n");
    printf(" 1. Easy   - short, common words, minimal punctuation\n");
    printf(" 2. Medium - mixed words, some punctuation and capitals\n");
    printf(" 3. Hard   - long, uncommon words, more punctuation and capitals\n");
    printf("------------------------------------------\n");
    printf(" Current difficulty: %s\n\n", difficulty_name(settings->difficulty));

    choice = read_menu_choice("Select difficulty (1-3): ", 1, 3);

    if (choice == -1) {
        return;
    }

    settings->difficulty = (Difficulty)choice;

    printf("\n");
    select_word_count(settings);

    printf("\nSettings updated: %s difficulty, %d words.\n", difficulty_name(settings->difficulty), settings->word_count);
    wait_for_enter("Press Enter to return to the main menu...");
}

void show_instructions(void)
{
    printf("==========================================\n");
    printf("              INSTRUCTIONS\n");
    printf("==========================================\n");
    printf(" 1. Choose a difficulty and passage length with\n");
    printf("    'Select Difficulty' (default: Medium, 100 words).\n");
    printf(" 2. Choose 'Start Typing Test'. A random passage is shown.\n");
    printf(" 3. Read the passage, then press Enter when you are ready.\n");
    printf(" 4. Start typing the passage exactly as shown, including\n");
    printf("    spaces, capital letters and punctuation.\n");
    printf("    The timer starts when you press your first key.\n");
    printf(" 5. Press Backspace to correct mistakes.\n");
    printf(" 6. Press Enter when you finish to stop the timer and see\n");
    printf("    your results. Press Esc to cancel the test.\n");
    printf("\n Scoring:\n");
    printf("   Gross WPM = characters typed / (5 x minutes)\n");
    printf("   Accuracy  = correct characters / characters typed x 100\n");
    printf("   Net WPM   = Gross WPM x accuracy / 100\n");
    printf("\n Results are saved automatically in results/results.txt.\n");
}

static char *generate_passage(const WordBank *bank, int word_count, Difficulty difficulty)
{
    DifficultyProfile profile = get_profile(difficulty);
    char *passage;
    size_t capacity;
    size_t length = 0;
    size_t previous_index = bank->count;
    size_t index;
    size_t word_length;
    int position;
    int capitalize_next = 1;
    int is_last;

    if (bank->count == 0 || word_count <= 0) {
        return NULL;
    }

    capacity = (size_t)word_count * (MAX_WORD_LENGTH + 3) + 2;
    passage = (char *)malloc(capacity);

    if (passage == NULL) {
        return NULL;
    }

    for (position = 0; position < word_count; position++) {
        is_last = (position == word_count - 1);
        index = random_index(bank->count);

        if (bank->count > 1 && index == previous_index) {
            index = (index + 1) % bank->count;
        }

        previous_index = index;
        word_length = strlen(bank->words[index]);
        memcpy(passage + length, bank->words[index], word_length);

        if (capitalize_next || random_percent() < profile.capital_chance) {
            passage[length] = (char)toupper((unsigned char)passage[length]);
        }

        capitalize_next = 0;
        length += word_length;

        if (is_last) {
            passage[length++] = '.';
        } else if (random_percent() < profile.punctuation_chance) {
            if (random_percent() < COMMA_PERCENT) {
                passage[length++] = ',';
            } else {
                passage[length++] = '.';
                capitalize_next = 1;
            }
        }

        if (!is_last) {
            passage[length++] = ' ';
        }
    }

    passage[length] = '\0';

    return passage;
}

static void print_wrapped_passage(const char *passage)
{
    size_t line_length = 0;
    size_t word_length;
    const char *end;

    while (*passage != '\0') {
        end = passage;
        while (*end != '\0' && *end != ' ') {
            end++;
        }

        word_length = (size_t)(end - passage);

        if (line_length > 0 && line_length + 1 + word_length > DISPLAY_LINE_WIDTH) {
            putchar('\n');
            line_length = 0;
        }

        if (line_length > 0) {
            putchar(' ');
            line_length++;
        }

        fwrite(passage, 1, word_length, stdout);
        line_length += word_length;

        passage = end;
        while (*passage == ' ') {
            passage++;
        }
    }

    putchar('\n');
}

static void erase_last_character(void)
{
    HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD position;

    if (output == INVALID_HANDLE_VALUE || !GetConsoleScreenBufferInfo(output, &info)) {
        printf("\b \b");
        fflush(stdout);
        return;
    }

    position = info.dwCursorPosition;

    if (position.X > 0) {
        position.X--;
    } else if (position.Y > 0) {
        position.Y--;
        position.X = (SHORT)(info.dwSize.X - 1);
    } else {
        return;
    }

    SetConsoleCursorPosition(output, position);
    putchar(' ');
    fflush(stdout);
    SetConsoleCursorPosition(output, position);
}

static CaptureStatus capture_typed_input(size_t expected_length, char **typed_text, double *elapsed_seconds)
{
    size_t maximum_length = expected_length * CAPTURE_LIMIT_FACTOR;
    size_t length = 0;
    int started = 0;
    int key;
    char *buffer;
    Timer timer = {0, 0, 0};

    buffer = (char *)malloc(maximum_length + 1);

    if (buffer == NULL) {
        return CAPTURE_ERROR;
    }

    buffer[0] = '\0';

    while (1) {
        key = _getch();

        if (key == 0 || key == 224) {
            _getch();
            continue;
        }

        if (key == 27 || key == EOF) {
            free(buffer);
            return CAPTURE_CANCELLED;
        }

        if (key == '\r' || key == '\n') {
            if (length == 0) {
                continue;
            }
            break;
        }

        if (key == 8) {
            if (length > 0) {
                length--;
                erase_last_character();
            }
            continue;
        }

        if (key >= 32 && key <= 126) {
            if (!started) {
                if (!timer_start(&timer)) {
                    free(buffer);
                    return CAPTURE_ERROR;
                }
                started = 1;
            }

            if (length < maximum_length) {
                buffer[length++] = (char)key;
                putchar(key);
            } else {
                putchar('\a');
            }

            fflush(stdout);
        }
    }

    *elapsed_seconds = timer_stop(&timer);
    buffer[length] = '\0';
    putchar('\n');

    *typed_text = buffer;

    return CAPTURE_OK;
}

static void build_result(TestResult *result, const TestSettings *settings, const TypingStats *stats)
{
    memset(result, 0, sizeof(*result));
    get_current_timestamp(result->timestamp, sizeof(result->timestamp));
    snprintf(result->difficulty, sizeof(result->difficulty), "%s", difficulty_name(settings->difficulty));
    result->word_count = settings->word_count;
    result->time_seconds = stats->time_seconds;
    result->gross_wpm = stats->gross_wpm;
    result->net_wpm = stats->net_wpm;
    result->accuracy = stats->accuracy;
}

static void perform_single_test(const char *passage, const TestSettings *settings)
{
    char *typed_text = NULL;
    double elapsed_seconds = 0.0;
    double previous_best = 0.0;
    int has_previous_best;
    CaptureStatus status;
    TypingStats stats;
    TestResult result;

    clear_screen();
    printf("==========================================\n");
    printf("  TYPING TEST - %s difficulty, %d words\n", difficulty_name(settings->difficulty), settings->word_count);
    printf("==========================================\n\n");
    print_wrapped_passage(passage);
    printf("\n------------------------------------------\n");
    printf("Read the passage above. The timer starts with your first keystroke.\n");
    printf("Enter = submit, Backspace = correct, Esc = cancel.\n\n");

    wait_for_enter("Press Enter when you are ready to start...");

    printf("\nStart typing now:\n\n");

    status = capture_typed_input(strlen(passage), &typed_text, &elapsed_seconds);

    if (status == CAPTURE_CANCELLED) {
        printf("\nTest cancelled. No result was saved.\n");
        return;
    }

    if (status == CAPTURE_ERROR) {
        printf("\nAn error occurred while reading your input (memory or timer failure).\n");
        return;
    }

    calculate_statistics(passage, typed_text, elapsed_seconds, &stats);
    print_statistics(&stats);

    has_previous_best = get_best_net_wpm(&previous_best);

    build_result(&result, settings, &stats);

    if (!save_result(&result)) {
        printf("\nWarning: the result could not be saved to %s.\n", RESULTS_FILE_PATH);
    } else {
        printf("\nResult saved.\n");
    }

    if (stats.net_wpm > 0.0 && (!has_previous_best || stats.net_wpm > previous_best)) {
        printf("*** New personal best! ***\n");
    } else if (has_previous_best) {
        printf("Your personal best is %.2f net WPM.\n", previous_best);
    }

    free(typed_text);
}

void run_typing_test(const TestSettings *settings)
{
    WordBank bank;
    LoadStatus load_status;
    char *passage;
    int again = 1;

    load_status = load_word_bank(difficulty_word_file(settings->difficulty), &bank);

    if (load_status != LOAD_OK) {
        printf("\nError: %s\n", load_status_message(load_status));
        printf("File: %s\n\n", difficulty_word_file(settings->difficulty));
        wait_for_enter("Press Enter to return to the main menu...");
        return;
    }

    while (again) {
        passage = generate_passage(&bank, settings->word_count, settings->difficulty);

        if (passage == NULL) {
            printf("\nError: not enough memory to generate the passage.\n");
            break;
        }

        perform_single_test(passage, settings);
        free(passage);

        printf("\n");
        again = ask_yes_no("Take another test? (y/n): ");
    }

    free_word_bank(&bank);
}
