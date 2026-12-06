#ifndef GAME_H
#define GAME_H

#include "card.h"

#define TARGET_SCORE 10
#define TRICKS_PER_DEAL 8
#define NUM_TEAMS 2
#define LOG_FILE_PATH "logs/game_log.txt"

typedef struct {
    Player players[NUM_PLAYERS];
    Card deck[DECK_SIZE];
    int next_card_index;
    Suit trump_suit;
    int trump_selector;          /* Player ID (1-4) who selected trump this deal */
    int trick_leader;            /* Player ID (1-4) who leads the current trick */
    int team_tricks[NUM_TEAMS];  /* Index 0 = Team 1, Index 1 = Team 2 */
    int team_scores[NUM_TEAMS];  /* Index 0 = Team 1, Index 1 = Team 2 */
    int deal_number;
    int special_draw_deal;       /* 1 if previous deal ended in a 4-4 draw, else 0 */
} Game;

/* Initialization & match loop */
void init_game(Game *game);
void play_match(Game *game);

/* Team & rotation helpers */
int get_player_team(int player_id);
int next_trump_selector(const Game *game);

/* Trump selection */
Suit choose_computer_trump(const Player *player);
Suit select_trump(Game *game);

/* Card validation & move selection */
int has_suit(const Player *player, Suit suit);
int is_legal_card(const Player *player, int card_index, int is_leading, Suit led_suit);
int choose_human_card(const Player *player, int is_leading, Suit led_suit);
int choose_partner_card(const Player *player, int is_leading, Suit led_suit, Suit trump_suit,
                        const Card played_cards[NUM_PLAYERS], int num_played);
int choose_opponent_card(const Player *player, int is_leading, Suit led_suit, Suit trump_suit,
                         const Card played_cards[NUM_PLAYERS], int num_played);

/* Trick & deal evaluation */
int determine_trick_winner(const Card played_cards[NUM_PLAYERS], int leader_id, Suit trump_suit);
void play_trick(Game *game, int trick_number);
void score_deal(Game *game);

/* Logging */
void log_event(const char *message);

#endif /* GAME_H */
