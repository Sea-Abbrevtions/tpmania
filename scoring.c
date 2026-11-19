#include "scoring.h"
#include "system_time.h"

uint8_t timing_config_valid(const TimingConfig* config)
{
    return config->perfectWindow >= 1 &&
        config->perfectWindow < config->goodWindow &&
        config->goodWindow < config->okWindow &&
        config->okWindow < config->poorWindow && config->poorWindow <= 500;
}

/* Windows are FULL widths from the GUI/EEPROM, centred on the note time.
 * Integer timestamps naturally round an odd half-window down. */
uint8_t judge_timing(uint32_t timeDiff, const TimingConfig* config)
{
    if (timeDiff <= config->perfectWindow / 2) return PERFECT_HIT;
    if (timeDiff <= config->goodWindow / 2) return GOOD_HIT;
    if (timeDiff <= config->okWindow / 2) return OK_HIT;
    if (timeDiff <= config->poorWindow / 2) return POOR_HIT;
    return MISS_HIT;
}

uint32_t beat_time_ms(const GameContext* game, uint16_t beat)
{
    if (!game->timingBpm) return game->gameStartTimeMs;
    // Calculate from the origin, avoiding accumulated integer BPM rounding.
    return game->gameStartTimeMs + (uint32_t)beat * 60000UL / game->timingBpm;
}

uint32_t timing_distance(uint32_t actual, uint32_t expected)
{
    int32_t delta = (int32_t)(actual - expected);
    return delta < 0 ? (uint32_t)(-delta) : (uint32_t)delta;
}

/* Kept for compatibility; gameplay judges each event against its own note. */
uint32_t calc_hit_zone_time(GameContext* game, GameSequence* sequence)
{
    (void)sequence;
    uint16_t beat = game->currentBeatIndex ? game->currentBeatIndex - 1 : 0;
    return timing_distance(get_system_time(), beat_time_ms(game, beat));
}

int calculate_score(uint8_t rating)
{
    if (rating == PERFECT_HIT) return PERFECT_SCORE;
    if (rating == GOOD_HIT) return GOOD_SCORE;
    if (rating == OK_HIT) return OK_SCORE;
    if (rating == POOR_HIT) return POOR_SCORE;
    return MISS_SCORE;
}

void apply_hit_rating(GameContext* game, uint8_t rating, uint32_t timeMs)
{
    game->score += calculate_score(rating);
    if (rating >= GOOD_HIT) {
        game->combo++;
        game->score += game->combo;
    } else {
        game->combo = 0;
    }
    // Clamp after EVERY judgement, including multiple events in one poll.
    if (game->score < 0) game->score = 0;
    game->lastHitRating = rating;
    game->hitRatingDisplayStart = timeMs;
}
