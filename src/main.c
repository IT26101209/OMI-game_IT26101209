#include "card.h"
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

static Suit select_trump_placeholder(int dealer_or_selector_id) {
    printf("\nPlayer %d selects trump suit.\n", dealer_or_selector_id);
    for (int i = 0; i < NUM_SUITS; i++) {
        printf("  %d. %s\n", i + 1, suit_to_string((Suit)i));
    }
    int choice = read_menu_choice(1, NUM_SUITS);
    Suit trump = (Suit)(choice - 1);
    printf("Trump suit set to %s.\n", suit_to_string(trump));
    return trump;
}

static void start_new_deal_preview(Player players[NUM_PLAYERS], int *trump_selector) {
    Card deck[DECK_SIZE];
    int next_card_index = 0;

    for (int i = 0; i < NUM_PLAYERS; i++) {
        players[i].id = i + 1;
        players[i].card_count = 0;
    }

    init_deck(deck);
    shuffle_deck(deck);

    deal_initial_cards(deck, &next_card_index, players);
    display_player_hand(&players[0]);

    Suit trump = select_trump_placeholder(*trump_selector);
    (void)trump; /* Will be passed to game logic in game.c */

    deal_remaining_cards(deck, &next_card_index, players);
    printf("\nAll 8 cards dealt to each player.\n");
    display_player_hand(&players[0]);

    *trump_selector = (*trump_selector % NUM_PLAYERS) + 1;
}

int main(void) {
    Player players[NUM_PLAYERS];
    int trump_selector = 1;
    int running = 1;

    srand((unsigned int)time(NULL));

    for (int i = 0; i < NUM_PLAYERS; i++) {
        players[i].id = i + 1;
        players[i].card_count = 0;
    }

    while (running) {
        printf("\n=== OMI CARD GAME ===\n");
        printf("1. Start Deal (Deal & Select Trump)\n");
        printf("2. View My Hand (Player 1)\n");
        printf("3. Quit\n");

        int choice = read_menu_choice(1, 3);
        switch (choice) {
            case 1:
                start_new_deal_preview(players, &trump_selector);
                break;
            case 2:
                display_player_hand(&players[0]);
                break;
            case 3:
                running = 0;
                printf("Exiting game.\n");
                break;
            default:
                break;
        }
    }

    return 0;
}
