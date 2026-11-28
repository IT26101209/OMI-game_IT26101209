#include "card.h"
#include <stdio.h>
#include <stdlib.h>

#define INITIAL_CARDS_PER_PLAYER 4

void init_deck(Card deck[DECK_SIZE]) {
    int index = 0;

    for (int s = SUIT_CLUBS; s < NUM_SUITS; s++) {
        for (int r = RANK_7; r <= RANK_A; r++) {
            deck[index].suit = (Suit)s;
            deck[index].rank = (Rank)r;
            index++;
        }
    }
}

void shuffle_deck(Card deck[DECK_SIZE]) {
    for (int i = DECK_SIZE - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Card temp = deck[i];
        deck[i] = deck[j];
        deck[j] = temp;
    }
}

void deal_initial_cards(Card deck[DECK_SIZE], int *next_card_index, Player players[NUM_PLAYERS]) {
    for (int p = 0; p < NUM_PLAYERS; p++) {
        players[p].card_count = 0;
        for (int c = 0; c < INITIAL_CARDS_PER_PLAYER; c++) {
            players[p].hand[players[p].card_count] = deck[*next_card_index];
            players[p].card_count++;
            (*next_card_index)++;
        }
    }
}

void deal_remaining_cards(Card deck[DECK_SIZE], int *next_card_index, Player players[NUM_PLAYERS]) {
    int remaining_per_player = HAND_SIZE - INITIAL_CARDS_PER_PLAYER;

    for (int p = 0; p < NUM_PLAYERS; p++) {
        for (int c = 0; c < remaining_per_player; c++) {
            if (players[p].card_count < HAND_SIZE) {
                players[p].hand[players[p].card_count] = deck[*next_card_index];
                players[p].card_count++;
                (*next_card_index)++;
            }
        }
    }
}

const char *suit_to_string(Suit suit) {
    switch (suit) {
        case SUIT_CLUBS:
            return "Clubs";
        case SUIT_DIAMONDS:
            return "Diamonds";
        case SUIT_HEARTS:
            return "Hearts";
        case SUIT_SPADES:
            return "Spades";
        default:
            return "Unknown";
    }
}

const char *rank_to_string(Rank rank) {
    switch (rank) {
        case RANK_7:
            return "7";
        case RANK_8:
            return "8";
        case RANK_9:
            return "9";
        case RANK_10:
            return "10";
        case RANK_J:
            return "J";
        case RANK_Q:
            return "Q";
        case RANK_K:
            return "K";
        case RANK_A:
            return "A";
        default:
            return "?";
    }
}

void display_player_hand(const Player *player) {
    if (player == NULL) {
        return;
    }

    printf("Player %d hand (%d cards):\n", player->id, player->card_count);
    for (int i = 0; i < player->card_count; i++) {
        printf("  [%d] %s of %s\n",
               i + 1,
               rank_to_string(player->hand[i].rank),
               suit_to_string(player->hand[i].suit));
    }
} 
