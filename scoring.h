#ifndef SCORING_H
#define SCORING_H

#include "game_setting.h" // For TimingConfig
#include "game_state.h"
#include "song.h"
#include <stdint.h>

// Scoring Criteria
#define PERFECT_SCORE 50
#define GOOD_SCORE 20
#define OK_SCORE 10
#define POOR_SCORE 0
#define MISS_SCORE -10

// Hit ratings
#define PERFECT_HIT 4
#define GOOD_HIT 3
#define OK_HIT 2
#define POOR_HIT 1
#define MISS_HIT 0

// Function Prototypes
uint32_t calc_hit_zone_time(GameContext* game, GameSequence* sequence);
uint8_t judge_timing(uint32_t timeDiff, const TimingConfig* config);
int calculate_score(uint8_t rating);
uint8_t timing_config_valid(const TimingConfig* config);
uint32_t beat_time_ms(const GameContext* game, uint16_t beat);
uint32_t timing_distance(uint32_t actual, uint32_t expected);
void apply_hit_rating(GameContext* game, uint8_t rating, uint32_t timeMs);

#endif
