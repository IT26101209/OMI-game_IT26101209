#ifndef CARD_H
#define CARD_H

#define NUM_PLAYERS 4
#define HAND_SIZE 8
#define NUM_SUITS 4
#define NUM_RANKS 8
#define DECK_SIZE (NUM_SUITS * NUM_RANKS)

typedef enum {
    SUIT_CLUBS = 0,
    SUIT_DIAMONDS,
    SUIT_HEARTS,
    SUIT_SPADES
} Suit;

typedef enum {
    RANK_7 = 7,
    RANK_8 = 8,
    RANK_9 = 9,
    RANK_10 = 10,
    RANK_J = 11,
    RANK_Q = 12,
    RANK_K = 13,
    RANK_A = 14
} Rank;

typedef struct {
    Suit suit;
    Rank rank;
} Card;

typedef struct {
    int id;                 /* 1 to 4 (1 & 3 = Team 1, 2 & 4 = Team 2) */
    Card hand[HAND_SIZE];
    int card_count;
} Player;

/* Deck & dealing functions */
void init_deck(Card deck[DECK_SIZE]);
void shuffle_deck(Card deck[DECK_SIZE]);
void deal_initial_cards(Card deck[DECK_SIZE], int *next_card_index, Player players[NUM_PLAYERS]);
void deal_remaining_cards(Card deck[DECK_SIZE], int *next_card_index, Player players[NUM_PLAYERS]);

/* Display & helper functions */
const char *suit_to_string(Suit suit);
const char *rank_to_string(Rank rank);
void display_player_hand(const Player *player);

#endif /* CARD_H */


	 
