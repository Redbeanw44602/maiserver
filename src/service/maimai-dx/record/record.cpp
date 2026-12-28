// SPDX-License-Identifier: GPL-3.0-only
/*
 * Copyright (C) 2026-present, RedbeanW.
 * This file is part of the Maibox open source project.
 */

#include "service/maimai-dx/record/record.h"
#include "service/maimai-dx/helper.h"

using namespace mai::util;

namespace mai::service {

namespace {

std::expected<RecentPlayRecords, MaiError> parse(std::string&& html) {
    auto xml_doc = parse_html(std::move(html));
    if (!xml_doc) {
        UNEXPECTED_WEBPAGE_WITH_ERR(xml_doc);
    }

    auto nodes = xml_doc->select_nodes(
        "/html/body/div[@class='wrapper main_wrapper t_c']/div"
    );

    RecentPlayRecords result;

    for (const auto& node_ : nodes) {
        auto node       = node_.node();
        auto class_name = std::string_view(node.attribute("class").as_string());
        if (class_name != "p_10 t_l f_0 v_b") {
            continue;
        }
        // clang-format off
        auto top = node.select_node(".//div[@class='playlog_top_container p_r']").node();
        auto difficulty_img = top.find_child_by_attribute("class", "playlog_diff v_b").attribute("src").as_string();
        auto no_str = top.select_node(".//span[@class='red f_b v_b']").node().text().as_string();
        auto play_time = std::string(top.select_node(".//span[@class='v_b']").node().text().as_string());
        auto name = std::string(string::strip(node.select_node(".//div[@class='basic_block m_5 m_t_17 m_r_60 p_5 p_l_10 f_13 break']").node().text().as_string()));
        auto level = std::string(node.select_node(".//div[@class='music_lv_back m_3 m_b_0 f_r t_c f_14 p_a playlog_level_icon']").node().text().as_string());
        auto cover_url = std::string(node.select_node(".//img[@class='music_img m_5 m_b_17 m_r_0 f_l']").node().attribute("src").as_string());
        auto kind_img = node.select_node(".//img[@class='playlog_music_kind_icon']").node().attribute("src").as_string();
        auto new_record_img = node.select_node(".//img[@class='playlog_achievement_newrecord']").node();
        auto score_rank_img = node.select_node(".//img[@class='playlog_scorerank']").node().attribute("src").as_string();
        auto score_integer_str = string::strip(node.select_node(".//div[@class='playlog_achievement_txt t_r']").node().text().as_string()); // 100
        auto score_fractional_str = node.select_node(".//span[@class='f_20']").node().text().as_string(); // .1000%
        auto score_str = std::format("{}{}", score_integer_str, score_fractional_str);
        auto dx_score_new_record_img = node.select_node(".//img[@class='playlog_deluxscore_newrecord']").node();
        auto dx_score_str = std::string(node.select_node(".//div[@class='white p_r_5 f_15 f_r']").node().text().as_string());
        auto dx_star_img = node.select_node(".//img[@class='playlog_deluxscore_star']").node().attribute("src").as_string();
        auto bonus_images = node.select_nodes(".//img[@class='h_35 m_5 f_l']");
        auto rank_img = node.select_node(".//img[@class='playlog_matching_icon f_r']").node().attribute("src").as_string();
        auto id = std::string(node.select_node(".//input[@name='idx']").node().attribute("value").as_string());
        if (bonus_images.size() != 2) {
            DBG("bonus_images {}", bonus_images.size());
            UNEXPECTED_WEBPAGE;
        }
        auto singleplayer_bonus_img = bonus_images[0].node().attribute("src").as_string();
        auto multiplayer_bonus_img = bonus_images[1].node().attribute("src").as_string();
        // clang-format on
        DBG("play_time = {}, cover_url = {}, level = {}",
            play_time,
            cover_url,
            level);
        if (play_time.empty() || cover_url.empty() || level.empty()
            || id.empty()) {
            UNEXPECTED_WEBPAGE;
        }
        auto difficulty = chart_difficulty_from_url(difficulty_img);
        auto no         = no_from_str(no_str);
        auto kind       = chart_kind_from_url(kind_img);
        auto score      = score_from_str(score_str);
        auto score_rank = score_rank_from_url(score_rank_img);
        auto dx_score_t = dx_score_from_str(dx_score_str);
        auto dx_star    = dx_star_from_url(dx_star_img);
        auto sp_bonus   = singleplayer_bonus_from_url(singleplayer_bonus_img);
        auto mp_bonus   = multiplayer_bonus_from_url(multiplayer_bonus_img);
        auto rank       = rank_from_url(rank_img);
        if (auto error = check_multiple_expected(
                difficulty,
                no,
                kind,
                score,
                score_rank,
                dx_score_t,
                dx_star,
                sp_bonus,
                mp_bonus,
                rank
            )) {
            return std::unexpected(*error);
        }
        auto [dx_score, dx_score_full] = *dx_score_t;
        result.records.emplace_back(
            std::move(name),
            session::rewrite_api_resource_url(std::move(cover_url)),
            *kind,
            *difficulty,
            std::move(level),
            *score,
            *score_rank,
            dx_score,
            dx_score_full,
            *dx_star,
            RecentPlayRecord::NewRecord{
                !new_record_img.empty(),
                !dx_score_new_record_img.empty()
            },
            *sp_bonus,
            *mp_bonus,
            *no,
            *rank,
            std::move(play_time),
            std::move(id)
        );
    }

    if (result.records.empty()) {
        UNEXPECTED_WEBPAGE;
    }

    return result;
}

} // namespace

std::expected<RecentPlayRecords, MaiError> get_recent_play_records() {
    auto webpage = session::get_text(url::HOME_RECORD);
    if (!webpage) {
        UNEXPECTED_WEBPAGE_WITH_ERR(webpage);
    }
    return parse(std::move(*webpage));
}

} // namespace mai::service