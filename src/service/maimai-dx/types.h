// SPDX-License-Identifier: GPL-3.0-only
/*
 * Copyright (C) 2026-present, RedbeanW.
 * This file is part of the Maibox open source project.
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <rfl.hpp>

namespace mai::service {

enum class ChartDifficulty { BASIC, ADVANCED, EXPERT, MASTER, RE_MASTER };

enum class ChartKind { STANDARD, DX };

// clang-format off
enum class ClassRank { 
    B5,   B4,   B3,   B2,   B1,
    A5,   A4,   A3,   A2,   A1,
    S5,   S4,   S3,   S2,   S1,
    SS5,  SS4,  SS3,  SS2,  SS1,
    SSS5, SSS4, SSS3, SSS2, SSS1,
    LEGEND
};

enum class ScoreRank {
    SSS_PLUS, SSS, SS_PLUS, SS, S_PLUS, S,
    AAA, AA, A,
    BBB, BB, B,
    C,
    D
};
// clang-format on

enum class SingleplayerBonus {
    NONE,
    FULL_COMBO,
    FULL_COMBO_PLUS,
    ALL_PERFECT,
    ALL_PERFECT_PLUS
};

enum class MultiplayerBonus {
    NONE,
    SYNC_PLAY,
    FULL_SYNC,
    FULL_SYNC_PLUS,
    FULL_SYNC_DX,
    FULL_SYNC_DX_PLUS
};

struct PlayerInformation {
    std::string avatar_url;
    std::string name;
    std::string trophy;
    uint32_t    dx_rating;
    uint32_t    star_count;
    std::string course_rank;
    ClassRank   class_rank;
};

struct RatingDetail {
    struct Music {
        std::string     id;
        std::string     name;
        ChartKind       kind;
        ChartDifficulty difficulty;
        std::string     level;
        double          score;
        ScoreRank       score_rank;
    };
    std::vector<Music> best_15;
    std::vector<Music> best_35;
    std::vector<Music> candidate_best_15;
    std::vector<Music> candidate_best_35;
};

struct RecordDetail {
    struct Level {
        std::string       level;
        double            score;
        ScoreRank         score_rank;
        uint32_t          dx_score;
        uint32_t          dx_score_full;
        uint8_t           dx_star;
        SingleplayerBonus singleplayer_bonus;
        MultiplayerBonus  multiplayer_bonus;
        std::string       last_play_time; // format: YYYY/mm/dd HH:MM:SS
        uint32_t          play_count;
    };
    std::string        name;
    std::string        description;
    std::string        cover_url;
    ChartKind          kind;
    std::string        category;
    std::vector<Level> levels;
};

struct RecentPlayRecord {
    struct NewRecord {
        bool score;
        bool dx_score;
    };
    std::string       name;
    std::string       cover_url;
    ChartKind         kind;
    ChartDifficulty   difficulty;
    std::string       level;
    double            score;
    ScoreRank         score_rank;
    uint32_t          dx_score;
    uint32_t          dx_score_full;
    uint8_t           dx_star;
    NewRecord         new_record;
    SingleplayerBonus singleplayer_bonus;
    MultiplayerBonus  multiplayer_bonus;
    uint8_t           no;
    uint8_t           rank;      // zero if not available
    std::string       play_time; // format: YYYY/mm/dd HH:MM:SS
    std::string       id;
};

struct RecentPlayRecordExtraInfo {
    struct Judgement {
        std::optional<uint32_t> critical_perfect;
        uint32_t                perfect;
        uint32_t                great;
        uint32_t                good;
        uint32_t                miss;
    };
    struct NoteJudgement {
        std::optional<Judgement> tap;
        std::optional<Judgement> hold;
        std::optional<Judgement> slide;
        std::optional<Judgement> touch;

        // Maybe there's no chart without a 'break'.
        rfl::Rename<"break", Judgement> breaK;
    };
    uint32_t      fast;
    uint32_t      late;
    uint32_t      dx_rating;
    uint32_t      dx_rating_growth_value;
    uint32_t      max_combo;      // zero if not available
    uint32_t      max_combo_full; // zero if not available
    uint32_t      max_sync;       // zero if not available
    uint32_t      max_sync_full;  // zero if not available
    NoteJudgement judgements;
};

struct RecentPlayRecords {
    std::vector<RecentPlayRecord> records;
};

} // namespace mai::service
