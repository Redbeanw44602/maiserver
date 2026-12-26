// SPDX-License-Identifier: GPL-3.0-only
/*
 * Copyright (C) 2026-present, RedbeanW.
 * This file is part of the Maibox open source project.
 */

#include "service/maimai-dx/helper.h"
#include "service/maimai-dx/record/music_detail.h"

using namespace mai::util;
using namespace mai::util::string;

namespace mai::service {

namespace {

std::expected<RecentPlayRecordExtraInfo, MaiError> parse(std::string&& html) {
    auto xml_doc = parse_html(std::move(html));
    if (!xml_doc) {
        UNEXPECTED_WEBPAGE_WITH_ERR(xml_doc);
    }

    // clang-format off
    auto gray_block = xml_doc->select_node(".//div[@class='gray_block m_10 m_t_0 p_b_5 f_0']").node();
    auto fast_late = gray_block.select_nodes(".//div[@class='p_t_5']");
    if (fast_late.size() != 2) {
        UNEXPECTED_WEBPAGE;
    }
    auto fast_str = fast_late[0].node().text().as_string();
    auto late_str = fast_late[1].node().text().as_string();
    auto judgements = gray_block.select_node(".//table[@class='playlog_notes_detail t_r f_l f_11 f_b']").node();
    auto tap_perfect_str = judgements.select_node("./tr[2]/td[2]").node().text().as_string();
    auto tap_great_str = judgements.select_node("./tr[2]/td[3]").node().text().as_string();
    auto tap_good_str = judgements.select_node("./tr[2]/td[4]").node().text().as_string();
    auto tap_miss_str = judgements.select_node("./tr[2]/td[5]").node().text().as_string();
    auto hold_perfect_str = judgements.select_node("./tr[3]/td[2]").node().text().as_string();
    auto hold_great_str = judgements.select_node("./tr[3]/td[3]").node().text().as_string();
    auto hold_good_str = judgements.select_node("./tr[3]/td[4]").node().text().as_string();
    auto hold_miss_str = judgements.select_node("./tr[3]/td[5]").node().text().as_string();
    auto slide_perfect_str = judgements.select_node("./tr[4]/td[2]").node().text().as_string();
    auto slide_great_str = judgements.select_node("./tr[4]/td[3]").node().text().as_string();
    auto slide_good_str = judgements.select_node("./tr[4]/td[4]").node().text().as_string();
    auto slide_miss_str = judgements.select_node("./tr[4]/td[5]").node().text().as_string();
    auto touch_perfect_str = judgements.select_node("./tr[5]/td[2]").node().text().as_string();
    auto touch_great_str = judgements.select_node("./tr[5]/td[3]").node().text().as_string();
    auto touch_good_str = judgements.select_node("./tr[5]/td[4]").node().text().as_string();
    auto touch_miss_str = judgements.select_node("./tr[5]/td[5]").node().text().as_string();
    auto break_critical_perfect_str = judgements.select_node("./tr[6]/td[1]").node().text().as_string();
    auto break_perfect_str = judgements.select_node("./tr[6]/td[2]").node().text().as_string();
    auto break_great_str = judgements.select_node("./tr[6]/td[3]").node().text().as_string();
    auto break_good_str = judgements.select_node("./tr[6]/td[4]").node().text().as_string();
    auto break_miss_str = judgements.select_node("./tr[6]/td[5]").node().text().as_string();
    auto dx_rating_str = gray_block.select_node(".//div[@class='rating_block']").node().text().as_string();
    auto dx_rating_diff_str = gray_block.select_node(".//span[@class='f_l f_11 v_t']").node().text().as_string();
    auto max_combo_sync = gray_block.select_nodes(".//div[@class='f_r f_14 white']");
    if (max_combo_sync.size() != 2) {
        UNEXPECTED_WEBPAGE;
    }
    auto max_combo_str = max_combo_sync[0].node().text().as_string();
    auto max_sync_str = max_combo_sync[1].node().text().as_string();
    // clang-format on

    DBG("fast='{}',late={},dx_rating='{}',dx_rating_diff='{}',max_combo='{}',"
        "max_sync='{}',break_critical_perfect='{}'",
        fast_str,
        late_str,
        dx_rating_str,
        dx_rating_diff_str,
        max_combo_str,
        max_sync_str,
        break_critical_perfect_str);

    auto fast           = to_numeric<uint32_t>(fast_str);
    auto late           = to_numeric<uint32_t>(late_str);
    auto dx_rating      = to_numeric<uint32_t>(dx_rating_str);
    auto dx_rating_diff = dx_rating_growth_value_from_str(dx_rating_diff_str);
    auto max_combo_t    = max_combo_or_sync_from_str(max_combo_str);
    auto max_sync_t     = max_combo_or_sync_from_str(max_sync_str);

    // clang-format off
    auto parse_judgements = [](std::string_view perfect_sv, std::string_view great_sv, std::string_view good_sv, std::string_view miss_sv)
        -> std::expected<std::optional<RecentPlayRecordExtraInfo::Judgement>, MaiError> {
        auto perfect = to_numeric<uint32_t>(perfect_sv);
        auto great   = to_numeric<uint32_t>(great_sv);
        auto good    = to_numeric<uint32_t>(good_sv);
        auto miss    = to_numeric<uint32_t>(miss_sv);
        DBG("perfect='{}',great='{}',good='{}',miss='{}'", perfect_sv, great_sv, good_sv, miss_sv);
        if (!perfect && !great && !good && !miss) {
            // Boundary case: The chart does not contain this note.
            return std::nullopt;
        }
        if (auto error = check_multiple_expected(perfect, great, good, miss)) {
            UNEXPECTED_WEBPAGE_WITH_ERR_R(*error);
        }
        return RecentPlayRecordExtraInfo::Judgement{std::nullopt, *perfect, *great, *good, *miss};
    };

    auto tap   = parse_judgements(tap_perfect_str, tap_great_str, tap_good_str, tap_miss_str);
    auto hold  = parse_judgements(hold_perfect_str, hold_great_str, hold_good_str, hold_miss_str);
    auto slide = parse_judgements(slide_perfect_str, slide_great_str, slide_good_str, slide_miss_str);
    auto touch = parse_judgements(touch_perfect_str, touch_great_str, touch_good_str, touch_miss_str);
    auto breaK = parse_judgements(break_perfect_str, break_great_str, break_good_str, break_miss_str);
    if (!breaK || !*breaK) {
        UNEXPECTED_WEBPAGE;
    }
    auto critical_perfect = to_numeric<uint32_t>(break_critical_perfect_str);
    if (!critical_perfect) {
        UNEXPECTED_WEBPAGE_WITH_ERR(critical_perfect);
    }
    (*breaK)->critical_perfect = *critical_perfect;
    // clang-format on

    if (auto error = check_multiple_expected(
            fast,
            late,
            dx_rating,
            dx_rating_diff,
            max_combo_t,
            max_sync_t,
            tap,
            hold,
            slide,
            touch
        )) {
        return std::unexpected(*error);
    }

    auto [max_combo, max_combo_full] = *max_combo_t;
    auto [max_sync, max_sync_full]   = *max_sync_t;

    return RecentPlayRecordExtraInfo{
        *fast,
        *late,
        *dx_rating,
        *dx_rating_diff,
        max_combo,
        max_combo_full,
        max_sync,
        max_sync_full,
        {*tap, *hold, *slide, *touch, **breaK}
    };
}

} // namespace

std::expected<RecentPlayRecordExtraInfo, MaiError>
get_recent_play_record_detail(std::string id) {
    // clang-format off
    auto webpage = session::get_text(
        url::HOME_RECORD_PLAYLOG_DETAIL,
        cpr::Parameters{{"idx", std::move(id)}}
    );
    // clang-format on
    if (!webpage) {
        UNEXPECTED_WEBPAGE_WITH_ERR(webpage);
    }
    return parse(std::move(*webpage));
}

} // namespace mai::service