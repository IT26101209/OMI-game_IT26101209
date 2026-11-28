#include "game.h"
#include <stdarg.h>
#include <stdio.h>

static void clear_input_buffer(void) {
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF) {
        /* Discard remaining characters on the input line */
    }
}

static int read_int_in_range(const char *prompt, int min_val, int max_val) {
    int value = 0;

    while (1) {
        printf("%s", prompt);
        if (scanf("%d", &value) == 1) {
            clear_input_buffer();
            if (value >= min_val && value <= max_val) {
                return value;
            }
        } else {
            clear_input_buffer();
        }
        printf("Invalid choice. Please enter a number between %d and %d.\n", min_val, max_val);
    }
}

static void remove_card_from_hand(Player *player, int card_index) {
    for (int i = card_index; i < player->card_count - 1; i++) {
        player->hand[i] = player->hand[i + 1];
    }
    player->card_count--;
}

void log_event(const char *message) {
    FILE *fp = fopen(LOG_FILE_PATH, "a");
    if (fp == NULL) {
        return;
    }
    fprintf(fp, "%s\n", message);
    fclose(fp);
}

static void log_formatted(const char *format, ...) {
    char buffer[256];
    va_list args;

    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    log_event(buffer);
}

void init_game(Game *game) {
    for (int i = 0; i < NUM_PLAYERS; i++) {
        game->players[i].id = i + 1;
        game->players[i].card_count = 0;
    }

    game->next_card_index = 0;
    game->trump_suit = SUIT_CLUBS;
    game->trump_selector = 1;
    game->trick_leader = 1;
    game->team_tricks[0] = 0;
    game->team_tricks[1] = 0;
    game->team_scores[0] = 0;
    game->team_scores[1] = 0;
    game->deal_number = 0;
    game->special_draw_deal = 0;
}

int get_player_team(int player_id) {
    /* Players 1 and 3 form Team 1; Players 2 and 4 form Team 2 */
    if (player_id == 1 || player_id == 3) {
        return 1;
    }
    return 2;
}

/*
 * Trump selection and first-trick lead rule (from Assignment Specification):
 * - Deal 1: Player 1 (human) selects trump and leads the first trick.
 * - Deal 2+: The responsibility for selecting trump rotates to the next player
 *   in turn order ((current_selector % 4) + 1), and that selector leads the
 *   first trick of the new deal.
 */
int next_trump_selector(const Game *game) {
    if (game->deal_number <= 1) {
        return 1;
    }
    return (game->trump_selector % NUM_PLAYERS) + 1;
}

Suit choose_computer_trump(const Player *player) {
    int suit_counts[NUM_SUITS] = {0};
    int highest_rank[NUM_SUITS] = {0};

    if (player == NULL || player->card_count <= 0) {
        return SUIT_CLUBS;
    }

    /* Count cards per suit in the selector's initial 4-card hand;
     * break ties by the highest-ranked card held in that suit. */
    for (int i = 0; i < player->card_count; i++) {
        Suit s = player->hand[i].suit;
        int r = (int)player->hand[i].rank;

        suit_counts[s]++;
        if (r > highest_rank[s]) {
            highest_rank[s] = r;
        }
    }

    Suit best_suit = SUIT_CLUBS;
    for (int s = 1; s < NUM_SUITS; s++) {
        if (suit_counts[s] > suit_counts[best_suit]) {
            best_suit = (Suit)s;
        } else if (suit_counts[s] == suit_counts[best_suit] &&
                   highest_rank[s] > highest_rank[best_suit]) {
            best_suit = (Suit)s;
        }
    }

    return best_suit;
}

Suit select_trump(Game *game) {
    int selector = game->trump_selector;
    Suit chosen;

    if (selector == 1) {
        printf("\nPlayer 1 (You), select the trump suit:\n");
        for (int i = 0; i < NUM_SUITS; i++) {
            printf("  %d. %s\n", i + 1, suit_to_string((Suit)i));
        }
        int choice = read_int_in_range("Enter suit choice (1-4): ", 1, NUM_SUITS);
        chosen = (Suit)(choice - 1);
    } else {
        chosen = choose_computer_trump(&game->players[selector - 1]);
        printf("\nPlayer %d (Computer) selects %s as trump.\n",
               selector, suit_to_string(chosen));
    }

    game->trump_suit = chosen;
    printf("Trump suit for Deal %d: %s\n", game->deal_number, suit_to_string(chosen));
    log_formatted("[Deal %d] Player %d (Team %d) selected trump suit: %s",
                  game->deal_number, selector, get_player_team(selector),
                  suit_to_string(chosen));
    return chosen;
}

int has_suit(const Player *player, Suit suit) {
    for (int i = 0; i < player->card_count; i++) {
        if (player->hand[i].suit == suit) {
            return 1;
        }
    }
    return 0;
}

int is_legal_card(const Player *player, int card_index, int is_leading, Suit led_suit) {
    if (card_index < 0 || card_index >= player->card_count) {
        return 0;
    }
    if (is_leading) {
        return 1;
    }
    if (has_suit(player, led_suit)) {
        return player->hand[card_index].suit == led_suit;
    }
    return 1;
}

int choose_human_card(const Player *player, int is_leading, Suit led_suit) {
    display_player_hand(player);

    if (!is_leading) {
        printf("Suit led: %s\n", suit_to_string(led_suit));
    } else {
        printf("You are leading this trick.\n");
    }

    while (1) {
        int choice = read_int_in_range("Select card number to play: ", 1, player->card_count);
        int idx = choice - 1;

        if (is_legal_card(player, idx, is_leading, led_suit)) {
            return idx;
        }
        printf("Illegal move: You hold %s cards and must follow the led suit.\n",
               suit_to_string(led_suit));
    }
}

/* Computerized Partner (Player 3) strategy:
 * - When leading: lead highest non-trump Ace/King if available, else lowest card.
 * - When following: if partner (Player 1) is currently winning the trick, play the
 *   lowest legal card to conserve high cards; otherwise try to win with the cheapest
 *   winning card in the led suit or trump suit. */
int choose_partner_card(const Player *player, int is_leading, Suit led_suit, Suit trump_suit,
                        const Card played_cards[NUM_PLAYERS], int num_played) {
    int legal_indices[HAND_SIZE];
    int legal_count = 0;

    for (int i = 0; i < player->card_count; i++) {
        if (is_legal_card(player, i, is_leading, led_suit)) {
            legal_indices[legal_count++] = i;
        }
    }

    if (is_leading) {
        int best = legal_indices[0];
        for (int i = 1; i < legal_count; i++) {
            Card c = player->hand[legal_indices[i]];
            if (c.suit != trump_suit && c.rank > player->hand[best].rank) {
                best = legal_indices[i];
            }
        }
        return best;
    }

    /* Check highest rank currently winning among already-played cards */
    int partner_winning = 0;
    Suit winning_suit = led_suit;
    Rank winning_rank = RANK_7;
    int first = 1;

    for (int p = 0; p < NUM_PLAYERS; p++) {
        /* Identify played slots by checking rank >= RANK_7 */
        if (played_cards[p].rank >= RANK_7 && played_cards[p].rank <= RANK_A) {
            Card c = played_cards[p];
            int beats = 0;
            if (first) {
                beats = 1;
                first = 0;
            } else if (c.suit == trump_suit && winning_suit != trump_suit) {
                beats = 1;
            } else if (c.suit == winning_suit && c.rank > winning_rank) {
                beats = 1;
            }
            if (beats) {
                winning_suit = c.suit;
                winning_rank = c.rank;
                partner_winning = (p == 0); /* Player 1 is index 0 */
            }
        }
    }

    (void)num_played;

    if (partner_winning) {
        int lowest = legal_indices[0];
        for (int i = 1; i < legal_count; i++) {
            if (player->hand[legal_indices[i]].rank < player->hand[lowest].rank) {
                lowest = legal_indices[i];
            }
        }
        return lowest;
    }

    /* Otherwise play the highest legal card available to contest the trick */
    int highest = legal_indices[0];
    for (int i = 1; i < legal_count; i++) {
        Card cand = player->hand[legal_indices[i]];
        Card curr = player->hand[highest];
        if (cand.suit == trump_suit && curr.suit != trump_suit) {
            highest = legal_indices[i];
        } else if (cand.suit == curr.suit && cand.rank > curr.rank) {
            highest = legal_indices[i];
        }
    }
    return highest;
}

/* Computerized Opponent (Players 2 and 4) strategy:
 * - Play the highest legal card in the led suit to win tricks aggressively,
 *   or ruff with the lowest trump if void in the led suit. */
int choose_opponent_card(const Player *player, int is_leading, Suit led_suit, Suit trump_suit,
                         const Card played_cards[NUM_PLAYERS], int num_played) {
    int legal_indices[HAND_SIZE];
    int legal_count = 0;

    (void)played_cards;
    (void)num_played;

    for (int i = 0; i < player->card_count; i++) {
        if (is_legal_card(player, i, is_leading, led_suit)) {
            legal_indices[legal_count++] = i;
        }
    }

    int chosen = legal_indices[0];
    for (int i = 1; i < legal_count; i++) {
        Card cand = player->hand[legal_indices[i]];
        Card curr = player->hand[chosen];

        if (is_leading) {
            if (cand.rank > curr.rank) {
                chosen = legal_indices[i];
            }
        } else if (has_suit(player, led_suit)) {
            if (cand.rank > curr.rank) {
                chosen = legal_indices[i];
            }
        } else {
            /* Void in led suit: prefer lowest trump, otherwise lowest discard */
            if (cand.suit == trump_suit && curr.suit != trump_suit) {
                chosen = legal_indices[i];
            } else if (cand.suit == trump_suit && curr.suit == trump_suit &&
                       cand.rank < curr.rank) {
                chosen = legal_indices[i];
            } else if (cand.suit != trump_suit && curr.suit != trump_suit &&
                       cand.rank < curr.rank) {
                chosen = legal_indices[i];
            }
        }
    }

    return chosen;
}

int determine_trick_winner(const Card played_cards[NUM_PLAYERS], int leader_id, Suit trump_suit) {
    int winner_id = leader_id;
    Card winning_card = played_cards[leader_id - 1];
    Suit led_suit = winning_card.suit;

    for (int offset = 1; offset < NUM_PLAYERS; offset++) {
        int current_id = ((leader_id - 1 + offset) % NUM_PLAYERS) + 1;
        Card current_card = played_cards[current_id - 1];

        if (winning_card.suit == trump_suit) {
            if (current_card.suit == trump_suit && current_card.rank > winning_card.rank) {
                winning_card = current_card;
                winner_id = current_id;
            }
        } else {
            if (current_card.suit == trump_suit) {
                winning_card = current_card;
                winner_id = current_id;
            } else if (current_card.suit == led_suit && current_card.rank > winning_card.rank) {
                winning_card = current_card;
                winner_id = current_id;
            }
        }
    }

    return winner_id;
}

void play_trick(Game *game, int trick_number) {
    Card played_cards[NUM_PLAYERS];
    for (int i = 0; i < NUM_PLAYERS; i++) {
        played_cards[i].suit = SUIT_CLUBS;
        played_cards[i].rank = (Rank)0;
    }

    Suit led_suit = SUIT_CLUBS;
    printf("\n--- Deal %d | Trick %d (Trump: %s) ---\n",
           game->deal_number, trick_number, suit_to_string(game->trump_suit));

    for (int turn = 0; turn < NUM_PLAYERS; turn++) {
        int player_id = ((game->trick_leader - 1 + turn) % NUM_PLAYERS) + 1;
        Player *current_player = &game->players[player_id - 1];
        int is_leading = (turn == 0);
        int card_idx = 0;

        if (player_id == 1) {
            card_idx = choose_human_card(current_player, is_leading, led_suit);
        } else if (player_id == 3) {
            card_idx = choose_partner_card(current_player, is_leading, led_suit,
                                           game->trump_suit, played_cards, turn);
        } else {
            card_idx = choose_opponent_card(current_player, is_leading, led_suit,
                                            game->trump_suit, played_cards, turn);
        }

        Card chosen_card = current_player->hand[card_idx];
        if (is_leading) {
            led_suit = chosen_card.suit;
        }

        played_cards[player_id - 1] = chosen_card;
        remove_card_from_hand(current_player, card_idx);

        printf("Player %d (Team %d) played: %s of %s\n",
               player_id, get_player_team(player_id),
               rank_to_string(chosen_card.rank),
               suit_to_string(chosen_card.suit));

        log_formatted("[Deal %d | Trick %d] Player %d (Team %d) played %s of %s",
                      game->deal_number, trick_number, player_id,
                      get_player_team(player_id),
                      rank_to_string(chosen_card.rank),
                      suit_to_string(chosen_card.suit));
    }

    int winner_id = determine_trick_winner(played_cards, game->trick_leader, game->trump_suit);
    int winning_team = get_player_team(winner_id);

    game->team_tricks[winning_team - 1]++;
    game->trick_leader = winner_id;

    printf("Trick %d winner: Player %d (Team %d) | Tricks -> Team 1: %d, Team 2: %d\n",
           trick_number, winner_id, winning_team,
           game->team_tricks[0], game->team_tricks[1]);

    log_formatted("[Deal %d | Trick %d] Winner: Player %d (Team %d) | Tricks: T1=%d, T2=%d",
                  game->deal_number, trick_number, winner_id, winning_team,
                  game->team_tricks[0], game->team_tricks[1]);
}

void score_deal(Game *game) {
    int t1_tricks = game->team_tricks[0];
    int t2_tricks = game->team_tricks[1];
    int selector_team = get_player_team(game->trump_selector);

    printf("\n=== Deal %d Summary ===\n", game->deal_number);
    printf("Tricks won -> Team 1: %d | Team 2: %d\n", t1_tricks, t2_tricks);

    if (t1_tricks == t2_tricks) {
        game->special_draw_deal = 1;
        printf("Deal ended in a 4-4 draw! Next deal is a special 2-point deal.\n");
        log_formatted("[Deal %d] Outcome: Draw (4-4). Next deal awards 2 points to winner.",
                      game->deal_number);
    } else {
        int winning_team = (t1_tricks > t2_tricks) ? 1 : 2;
        int points_awarded = 1;

        if (game->special_draw_deal) {
            points_awarded = 2;
            game->special_draw_deal = 0;
        } else if (winning_team != selector_team) {
            points_awarded = 2;
        }

        game->team_scores[winning_team - 1] += points_awarded;

        printf("Team %d wins Deal %d and earns %d point(s)!\n",
               winning_team, game->deal_number, points_awarded);
        log_formatted("[Deal %d] Outcome: Team %d won (%d-%d), +%d point(s) (Trump selector: Team %d)",
                      game->deal_number, winning_team, t1_tricks, t2_tricks,
                      points_awarded, selector_team);
    }

    printf("Match Score -> Team 1: %d | Team 2: %d (Target: %d)\n",
           game->team_scores[0], game->team_scores[1], TARGET_SCORE);
    log_formatted("[Deal %d] Match Score -> Team 1: %d | Team 2: %d",
                  game->deal_number, game->team_scores[0], game->team_scores[1]);
}

void play_match(Game *game) {
    init_game(game);
    log_event("=== New Omi Match Started ===");

    while (game->team_scores[0] < TARGET_SCORE && game->team_scores[1] < TARGET_SCORE) {
        game->deal_number++;
        game->next_card_index = 0;
        game->team_tricks[0] = 0;
        game->team_tricks[1] = 0;
        game->trump_selector = next_trump_selector(game);
        game->trick_leader = game->trump_selector;

        for (int i = 0; i < NUM_PLAYERS; i++) {
            game->players[i].card_count = 0;
        }

        printf("\n==============================\n");
        printf("DEAL %d (Trump Selector & Lead: Player %d - Team %d)\n",
               game->deal_number, game->trump_selector,
               get_player_team(game->trump_selector));
        printf("==============================\n");

        init_deck(game->deck);
        shuffle_deck(game->deck);

        /* Step 1 of dealing: 4 cards per player before trump selection */
        deal_initial_cards(game->deck, &game->next_card_index, game->players);
        if (game->trump_selector == 1) {
            display_player_hand(&game->players[0]);
        }

        select_trump(game);

        /* Step 2 of dealing: remaining 4 cards per player */
        deal_remaining_cards(game->deck, &game->next_card_index, game->players);

        for (int trick = 1; trick <= TRICKS_PER_DEAL; trick++) {
            play_trick(game, trick);
        }

        score_deal(game);
    }

    int match_winner = (game->team_scores[0] >= TARGET_SCORE) ? 1 : 2;
    printf("\n******************************\n");
    printf("MATCH OVER! Team %d wins (%d - %d)!\n",
           match_winner, game->team_scores[0], game->team_scores[1]);
    printf("******************************\n");

    log_formatted("=== Match Over: Team %d wins (%d - %d) ===",
                  match_winner, game->team_scores[0], game->team_scores[1]);
}
