#include <stdio.h>
#include "typing_test.h"
#include "file_handler.h"

#define MENU_START 1
#define MENU_DIFFICULTY 2
#define MENU_RESULTS 3
#define MENU_BEST 4
#define MENU_INSTRUCTIONS 5
#define MENU_EXIT 6

static void show_main_menu(const TestSettings *settings)
{
    clear_screen();
    printf("==========================================\n");
    printf("          TYPING SPEED CHECKER\n");
    printf("==========================================\n");
    printf(" Current settings: %s, %d words\n", difficulty_name(settings->difficulty), settings->word_count);
    printf("------------------------------------------\n");
    printf(" 1. Start Typing Test\n");
    printf(" 2. Select Difficulty\n");
    printf(" 3. View Previous Results\n");
    printf(" 4. View Personal Best\n");
    printf(" 5. Instructions\n");
    printf(" 6. Exit\n");
    printf("==========================================\n");
}

int main(void)
{
    TestSettings settings;
    int choice;
    int running = 1;

    settings.difficulty = DIFFICULTY_MEDIUM;
    settings.word_count = DEFAULT_WORD_COUNT;

    init_random();

    while (running) {
        show_main_menu(&settings);
        choice = read_menu_choice("Enter your choice (1-6): ", 1, 6);

        switch (choice) {
            case MENU_START:
                run_typing_test(&settings);
                break;
            case MENU_DIFFICULTY:
                select_difficulty(&settings);
                break;
            case MENU_RESULTS:
                clear_screen();
                view_previous_results();
                wait_for_enter("\nPress Enter to return to the main menu...");
                break;
            case MENU_BEST:
                clear_screen();
                view_personal_best();
                wait_for_enter("\nPress Enter to return to the main menu...");
                break;
            case MENU_INSTRUCTIONS:
                clear_screen();
                show_instructions();
                wait_for_enter("\nPress Enter to return to the main menu...");
                break;
            case MENU_EXIT:
            default:
                running = 0;
                break;
        }
    }

    printf("\nThank you for using Typing Speed Checker. Goodbye!\n");

    return 0;
}
