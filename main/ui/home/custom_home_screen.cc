cpp
#include "ui/home/custom_home_screen.h"
#include <cstdio>
#include <ctime>
#include <vector>
#include "ui/common/drawing/font/ui_fonts.h"
#include "ui/common/drawing/ui_theme.h"
#include "ui/common/runtime/haptic_feedback.h"

namespace {
const std::vector<DailyVocabSnapshot> kBuiltinVocabList = {
    {"while", "/wail/", "n. 當...的時候", "He was here for a little while.", "他在這裡待了一會兒。"},
    {"ephemeral", "/ɪˈfem.ər.əl/", "adj. 短暫的；朝生暮死的", "Fame in the digital age is often ephemeral.", "數位時代的名聲往往是短暫的。"},
    {"serendipity", "/ˌser.ənˈdɪp.ə.ti/", "n. 意外發現珍奇事物的運氣", "Finding this quiet bookstore was pure serendipity.", "發現這間安靜的書店純屬意外的驚喜。"},
    {"resilient", "/rɪˈzɪl.jənt/", "adj. 有韌性的；能迅速恢復的", "Children are often more resilient than adults think.", "孩子的適應力往往比大人想像的還要強。"}
};
} // namespace

CustomHomeScreen::CustomHomeScreen() {}
CustomHomeScreen::~CustomHomeScreen() {}

lv_obj_t* CustomHomeScreen::Create(lv_obj_t* parent, int status_bar_h, const CustomHomeCallbacks& callbacks) {
    callbacks_ = callbacks;
    root_ = lv_obj_create(parent);
    lv_obj_remove_style_all(root_);
    lv_obj_set_size(root_, LV_HOR_RES, LV_VER_RES - status_bar_h);
    lv_obj_set_pos(root_, 0, status_bar_h);
    lv_obj_set_style_bg_color(root_, UiColorBackground(), 0);
    lv_obj_set_style_bg_opa(root_, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(root_, UiFont(), 0);
    lv_obj_set_style_text_color(root_, UiColorForeground(), 0);
    lv_obj_clear_flag(root_, LV_OBJ_FLAG_SCROLLABLE);

    BuildTopHeroSection(root_, 12);
    BuildReadingSection(root_, 286);
    BuildVocabSection(root_, 588);
    BuildBottomNavBar(root_);

    // 同步目前系統時間
    time_t now = time(nullptr);
    struct tm tm_info;
    if (localtime_r(&now, &tm_info) && tm_info.tm_year > 100) {
        const char* wdays[] = {"週日", "週一", "週二", "週三", "週四", "週五", "週六"};
        char t_buf[16];
        char d_buf[32];
        snprintf(t_buf, sizeof(t_buf), "%02d:%02d", tm_info.tm_hour, tm_info.tm_min);
        snprintf(d_buf, sizeof(d_buf), "%02d/%02d %s", tm_info.tm_mon + 1, tm_info.tm_mday, wdays[tm_info.tm_wday]);
        UpdateClock(t_buf, d_buf);
    }

    LoadVocabByIndex(0);
    return root_;
}

lv_obj_t* CustomHomeScreen::CreateEinkCard(lv_obj_t* parent, int32_t w, int32_t h, int32_t radius) {
    lv_obj_t* card = lv_obj_create(parent);
    lv_obj_remove_style_all(card);
    lv_obj_set_size(card, w, h);
    lv_obj_set_style_bg_color(card, UiColorBackground(), 0);
    lv_obj_set_style_bg_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(card, UiColorForeground(), 0);
    lv_obj_set_style_border_width(card, 3, 0);
    lv_obj_set_style_border_opa(card, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(card, radius, 0);
    lv_obj_clear_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    return card;
}

lv_obj_t* CustomHomeScreen::CreatePillButton(lv_obj_t* parent, const char* text, std::function<void()>* cb_ptr) {
    lv_obj_t* btn = lv_obj_create(parent);
    lv_obj_remove_style_all(btn);
    lv_obj_set_size(btn, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_color(btn, UiColorBackground(), 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, UiColorForeground(), 0);
    lv_obj_set_style_border_width(btn, 2, 0);
    lv_obj_set_style_border_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(btn, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_pad_hor(btn, 16, 0);
    lv_obj_set_style_pad_ver(btn, 6, 0);
    lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
    HapticAttachClick(btn);

    lv_obj_t* lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, UiFont(UiFontRole::Caption), 0);
    lv_obj_set_style_text_color(lbl, UiColorForeground(), 0);
    lv_obj_center(lbl);

    if (cb_ptr) {
        lv_obj_add_event_cb(btn, [](lv_event_t* e) {
            auto* fn = static_cast<std::function<void()>*>(lv_event_get_user_data(e));
            if (fn && *fn) (*fn)();
        }, LV_EVENT_CLICKED, cb_ptr);
    }
    return btn;
}

void CustomHomeScreen::BuildTopHeroSection(lv_obj_t* parent, int top_y) {
    lv_obj_t* time_card = CreateEinkCard(parent, 320, 258, 18);
    lv_obj_set_pos(time_card, 16, top_y);

    label_big_time_ = lv_label_create(time_card);
    lv_label_set_text(label_big_time_, "14:45");
    lv_obj_set_style_text_font(label_big_time_, UiFont(UiFontRole::LargeEmphasis), 0);
    lv_obj_set_style_text_color(label_big_time_, UiColorForeground(), 0);
    lv_obj_align(label_big_time_, LV_ALIGN_CENTER, 0, -24);

    label_date_week_ = lv_label_create(time_card);
    lv_label_set_text(label_date_week_, "12/04 週五");
    lv_obj_set_style_text_font(label_date_week_, UiFont(UiFontRole::Title), 0);
    lv_obj_set_style_text_color(label_date_week_, UiColorForeground(), 0);
    lv_obj_align(label_date_week_, LV_ALIGN_CENTER, 0, 42);

    const char* grid_names[4] = {"閒置", "閒置", "電台", "音樂"};
    std::function<void()>* grid_cbs[4] = {nullptr, nullptr, &callbacks_.on_open_radio, &callbacks_.on_open_music};

    for (int i = 0; i < 4; ++i) {
        lv_obj_t* box = CreateEinkCard(parent, 152, 122, 16);
        lv_obj_set_pos(box, 352 + (i % 2) * 160, top_y + (i / 2) * 136);
        lv_obj_t* lbl = lv_label_create(box);
        lv_label_set_text(lbl, grid_names[i]);
        lv_obj_set_style_text_color(lbl, UiColorForeground(), 0);
        lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -14);

        if (grid_cbs[i]) {
            lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE);
            HapticAttachClick(box);
            lv_obj_add_event_cb(box, [](lv_event_t* e) {
                auto* fn = static_cast<std::function<void()>*>(lv_event_get_user_data(e));
                if (fn && *fn) (*fn)();
            }, LV_EVENT_CLICKED, grid_cbs[i]);
        }
    }
}

void CustomHomeScreen::BuildReadingSection(lv_obj_t* parent, int top_y) {
    lv_obj_t* card = CreateEinkCard(parent, 648, 284, 18);
    lv_obj_set_pos(card, 16, top_y);

    lv_obj_t* header = lv_label_create(card);
    lv_label_set_text(header, "目前閱讀進度");
    lv_obj_set_style_text_font(header, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_style_text_color(header, UiColorForeground(), 0);
    lv_obj_set_pos(header, 18, 16);

    lv_obj_t* btn_cont = CreatePillButton(card, "繼續閱讀>", &callbacks_.on_continue_reading);
    lv_obj_align(btn_cont, LV_ALIGN_TOP_RIGHT, -16, 12);

    img_book_cover_ = lv_obj_create(card);
    lv_obj_remove_style_all(img_book_cover_);
    lv_obj_set_size(img_book_cover_, 126, 176);
    lv_obj_set_pos(img_book_cover_, 18, 76);
    lv_obj_set_style_border_color(img_book_cover_, UiColorForeground(), 0);
    lv_obj_set_style_border_width(img_book_cover_, 2, 0);
    lv_obj_set_style_border_opa(img_book_cover_, LV_OPA_COVER, 0);

    label_book_title_ = lv_label_create(card);
    lv_label_set_text(label_book_title_, "贅婿1195");
    lv_obj_set_style_text_font(label_book_title_, UiFont(UiFontRole::LargeEmphasis), 0);
    lv_obj_set_style_text_color(label_book_title_, UiColorForeground(), 0);
    lv_obj_set_pos(label_book_title_, 166, 78);

    label_chapter_ = lv_label_create(card);
    lv_label_set_text(label_chapter_, "憤怒的香蕉");
    lv_obj_set_style_text_color(label_chapter_, UiColorForeground(), 0);
    lv_obj_set_pos(label_chapter_, 166, 126);

    bar_reading_ = lv_bar_create(card);
    lv_obj_set_size(bar_reading_, 360, 16);
    lv_obj_set_pos(bar_reading_, 166, 182);
    lv_obj_set_style_border_color(bar_reading_, UiColorForeground(), 0);
    lv_obj_set_style_border_width(bar_reading_, 2, 0);
    lv_obj_set_style_bg_color(bar_reading_, UiColorBackground(), LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar_reading_, UiColorForeground(), LV_PART_INDICATOR);
    lv_bar_set_value(bar_reading_, 14, LV_ANIM_OFF);

    label_percent_ = lv_label_create(card);
    lv_label_set_text(label_percent_, "14%");
    lv_obj_set_style_text_font(label_percent_, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_style_text_color(label_percent_, UiColorForeground(), 0);
    lv_obj_set_pos(label_percent_, 540, 175);

    label_reading_stats_ = lv_label_create(card);
    lv_label_set_text(label_reading_stats_, "已讀14%，累計閱讀362分鐘");
    lv_obj_set_style_text_color(label_reading_stats_, UiColorForeground(), 0);
    lv_obj_set_pos(label_reading_stats_, 166, 222);
}

void CustomHomeScreen::BuildVocabSection(lv_obj_t* parent, int top_y) {
    lv_obj_t* card = CreateEinkCard(parent, 648, 396, 18);
    lv_obj_set_pos(card, 16, top_y);

    lv_obj_t* header = lv_label_create(card);
    lv_label_set_text(header, "★ 每日單字");
    lv_obj_set_style_text_font(header, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_style_text_color(header, UiColorForeground(), 0);
    lv_obj_set_pos(header, 18, 18);

    lv_obj_t* btn_say = CreatePillButton(card, "發音", &callbacks_.on_vocab_pronounce);
    lv_obj_set_pos(btn_say, 225, 12);

    // 綁定上一個、下一個單字切換
    lv_obj_t* btn_prev = CreatePillButton(card, "上一個", nullptr);
    lv_obj_set_pos(btn_prev, 345, 12);
    lv_obj_add_event_cb(btn_prev, [](lv_event_t* e) {
        auto* self = static_cast<CustomHomeScreen*>(lv_event_get_user_data(e));
        if (self) self->LoadVocabByIndex(self->vocab_index_ - 1);
    }, LV_EVENT_CLICKED, this);

    lv_obj_t* btn_next = CreatePillButton(card, "下一個", nullptr);
    lv_obj_set_pos(btn_next, 488, 12);
    lv_obj_add_event_cb(btn_next, [](lv_event_t* e) {
        auto* self = static_cast<CustomHomeScreen*>(lv_event_get_user_data(e));
        if (self) self->LoadVocabByIndex(self->vocab_index_ + 1);
    }, LV_EVENT_CLICKED, this);

    label_vocab_word_ = lv_label_create(card);
    lv_obj_set_style_text_font(label_vocab_word_, UiFont(UiFontRole::LargeEmphasis), 0);
    lv_obj_set_style_text_color(label_vocab_word_, UiColorForeground(), 0);
    lv_obj_set_pos(label_vocab_word_, 22, 92);

    label_vocab_def_ = lv_label_create(card);
    lv_obj_set_style_text_font(label_vocab_def_, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_style_text_color(label_vocab_def_, UiColorForeground(), 0);
    lv_obj_set_pos(label_vocab_def_, 22, 160);

    // 英文例句反白標籤
    lv_obj_t* tag_en = lv_obj_create(card);
    lv_obj_remove_style_all(tag_en);
    lv_obj_set_size(tag_en, 68, 36);
    lv_obj_set_pos(tag_en, 22, 236);
    lv_obj_set_style_bg_color(tag_en, UiColorForeground(), 0);
    lv_obj_set_style_bg_opa(tag_en, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(tag_en, 6, 0);
    lv_obj_t* lbl_tag_en = lv_label_create(tag_en);
    lv_label_set_text(lbl_tag_en, "英文");
    lv_obj_set_style_text_font(lbl_tag_en, UiFont(UiFontRole::Caption), 0);
    lv_obj_set_style_text_color(lbl_tag_en, UiColorBackground(), 0);
    lv_obj_center(lbl_tag_en);

    label_example_en_ = lv_label_create(card);
    lv_obj_set_width(label_example_en_, 520);
    lv_label_set_long_mode(label_example_en_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(label_example_en_, UiColorForeground(), 0);
    lv_obj_set_pos(label_example_en_, 102, 238);

    // 中文例句反白標籤
    lv_obj_t* tag_zh = lv_obj_create(card);
    lv_obj_remove_style_all(tag_zh);
    lv_obj_set_size(tag_zh, 68, 36);
    lv_obj_set_pos(tag_zh, 22, 310);
    lv_obj_set_style_bg_color(tag_zh, UiColorForeground(), 0);
    lv_obj_set_style_bg_opa(tag_zh, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(tag_zh, 6, 0);
    lv_obj_t* lbl_tag_zh = lv_label_create(tag_zh);
    lv_label_set_text(lbl_tag_zh, "中文");
    lv_obj_set_style_text_font(lbl_tag_zh, UiFont(UiFontRole::Caption), 0);
    lv_obj_set_style_text_color(lbl_tag_zh, UiColorBackground(), 0);
    lv_obj_center(lbl_tag_zh);

    label_example_zh_ = lv_label_create(card);
    lv_obj_set_width(label_example_zh_, 520);
    lv_label_set_long_mode(label_example_zh_, LV_LABEL_LONG_WRAP);
    lv_obj_set_style_text_color(label_example_zh_, UiColorForeground(), 0);
    lv_obj_set_pos(label_example_zh_, 102, 312);
}

void CustomHomeScreen::BuildBottomNavBar(lv_obj_t* parent) {
    const char* nav_names[5] = {"設定", "小智AI", "閱讀", "壁紙", "傳檔"};
    std::function<void()>* nav_cbs[5] = {
        &callbacks_.on_nav_settings,
        &callbacks_.on_nav_ai,
        &callbacks_.on_nav_reader,
        &callbacks_.on_nav_wallpaper,
        &callbacks_.on_nav_transfer
    };

    for (int i = 0; i < 5; ++i) {
        lv_obj_t* btn = CreateEinkCard(parent, 120, 128, 16);
        lv_obj_align(btn, LV_ALIGN_BOTTOM_LEFT, 16 + i * 132, -16);
        lv_obj_add_flag(btn, LV_OBJ_FLAG_CLICKABLE);
        HapticAttachClick(btn);

        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, nav_names[i]);
        lv_obj_set_style_text_color(lbl, UiColorForeground(), 0);
        lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -14);

        lv_obj_add_event_cb(btn, [](lv_event_t* e) {
            auto* fn = static_cast<std::function<void()>*>(lv_event_get_user_data(e));
            if (fn && *fn) (*fn)();
        }, LV_EVENT_CLICKED, nav_cbs[i]);
    }
}

void CustomHomeScreen::LoadVocabByIndex(int index) {
    const int count = static_cast<int>(kBuiltinVocabList.size());
    vocab_index_ = (index % count + count) % count;
    UpdateDailyVocab(kBuiltinVocabList[vocab_index_]);
}

void CustomHomeScreen::UpdateClock(const std::string& time_str, const std::string& date_weekday_str) {
    if (label_big_time_) lv_label_set_text(label_big_time_, time_str.c_str());
    if (label_date_week_) lv_label_set_text(label_date_week_, date_weekday_str.c_str());
}

void CustomHomeScreen::UpdateReadingProgress(const ReadingProgressSnapshot& snapshot) {
    char buf[64];
    if (label_book_title_) lv_label_set_text(label_book_title_, snapshot.book_title.c_str());
    if (label_chapter_) lv_label_set_text(label_chapter_, snapshot.chapter_name.c_str());
    if (bar_reading_) lv_bar_set_value(bar_reading_, snapshot.progress_percent, LV_ANIM_OFF);
    snprintf(buf, sizeof(buf), "%u%%", snapshot.progress_percent);
    if (label_percent_) lv_label_set_text(label_percent_, buf);
    snprintf(buf, sizeof(buf), "已讀%u%%，累計閱讀%u分鐘", snapshot.progress_percent, snapshot.total_minutes);
    if (label_reading_stats_) lv_label_set_text(label_reading_stats_, buf);
}

void CustomHomeScreen::UpdateDailyVocab(const DailyVocabSnapshot& snapshot) {
    std::string title = snapshot.word + "  " + snapshot.phonetic;
    if (label_vocab_word_) lv_label_set_text(label_vocab_word_, title.c_str());
    if (label_vocab_def_) lv_label_set_text(label_vocab_def_, snapshot.definition.c_str());
    if (label_example_en_) lv_label_set_text(label_example_en_, snapshot.example_en.c_str());
    if (label_example_zh_) lv_label_set_text(label_example_zh_, snapshot.example_zh.c_str());
}