#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static void clear_input_buffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Discard invalid or extra characters until newline */
    }
}

static int read_menu_choice(int min_option, int max_option) {
    int choice = 0;

    while (1) {
        printf("Enter choice (%d-%d): ", min_option, max_option);
        if (scanf("%d", &choice) == 1) {
            clear_input_buffer();
            if (choice >= min_option && choice <= max_option) {
                return choice;
            }
        } else {
            clear_input_buffer();
        }
        printf("Invalid input. Please enter a number between %d and %d.\n",
               min_option, max_option);
    }
}

int main(void) {
    Game game;
    int running = 1;

    srand((unsigned int)time(NULL));
    init_game(&game);

    while (running) {
        printf("\n=== OMI CARD GAME ===\n");
        printf("1. Start New Match (First to %d Points)\n", TARGET_SCORE);
        printf("2. Quit\n");

        int choice = read_menu_choice(1, 2);
        switch (choice) {
            case 1:
                play_match(&game);
                break;
            case 2:
                running = 0;
                printf("Exiting game.\n");
                break;
            default:
                break;
        }
    }

    return 0;
} 
