cpp
#include "ui/home/custom_home_screen.h"
#include <cstdio>
#include <ctime>
#include "ui/common/drawing/font/ui_fonts.h"
#include "ui/common/drawing/ui_theme.h"
#include "ui/common/runtime/haptic_feedback.h"

namespace {
struct RadioItem { const char* name; const char* tag; };
struct TagSlot { const char* no; const char* title; const char* desc; bool active; };

const std::vector<DailyVocabSnapshot> kVocabList = {
    {"tomorrow", "/təˈmɑːroʊ/", "n. 明天", "What are our tasks for tomorrow?", "我們明天的任務是什麼？"},
    {"while", "/wail/", "n. 當...的時候", "He was here for a little while.", "他在這裡待了一會兒。"},
    {"ephemeral", "/ɪˈfem.ər.əl/", "adj. 短暫的；朝生暮死的", "Fame in the digital age is often ephemeral.", "數位時代的名聲往往是短暫的。"}
};

const std::vector<RadioItem> kRadioStations = {
    {"01. ICRT 台北國際社區廣播", "英語 / 音樂"},
    {"02. 飛碟聯播網 UFO Radio", "新聞 / 談話"},
    {"03. 大千電台 Super FM99.1", "台中 / 流行音樂"},
    {"04. News98 九八新聞台", "新聞 / 財經"},
    {"05. 中廣新聞網 BCC News", "新聞 / 即時資訊"},
    {"06. 中廣流行網 i like radio", "流行 / 娛樂"},
    {"07. Hit FM 聯播網北部", "華語 / 流行音樂"},
    {"08. POP Radio 台北流行", "流行 / 音樂"},
    {"09. 警廣全國治安交通網", "路況 / 資訊"},
    {"10. 台北愛樂電台", "古典 / 爵士"}
};

const std::vector<const char*> kMusicTracks = {
    "1. G.E.M.邓紫棋 - 光年之外",
    "2. 不管有多苦",
    "3. 傳奇",
    "4. 傷心的我傷心的歌",
    "5. 兩隻蝴蝶",
    "6. 再會中港路",
    "7. 晴天 - 周杰倫",
    "8. 小幸運 - 田馥甄"
};

const TagSlot kTagSlots[8] = {
    {"NO.01", "小智朗讀聽書", "SD 卡選書與記憶續讀", true},
    {"NO.02", "開啟目前閱讀", "直接回到上次閱讀進度", true},
    {"NO.03", "待辦便利貼", "極簡隨手清單", true},
    {"NO.04", "擴充商店", "功能模組管理", true},
    {"NO.05", "擴充位 05", "預留功能插槽", false},
    {"NO.06", "擴充位 06", "預留功能插槽", false},
    {"NO.07", "擴充位 07", "預留功能插槽", false},
    {"NO.08", "擴充位 08", "預留功能插槽", false}
};

struct ClickCtx { std::function<void()> fn; };
void BindClick(lv_obj_t* obj, std::function<void()> fn) {
    if (!fn) return;
    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    HapticAttachClick(obj);
    auto* ctx = new ClickCtx{std::move(fn)};
    lv_obj_add_event_cb(obj, [](lv_event_t* e) {
        auto* c = static_cast<ClickCtx*>(lv_event_get_user_data(e));
        if (c && c->fn) c->fn();
    }, LV_EVENT_CLICKED, ctx);
    lv_obj_add_event_cb(obj, [](lv_event_t* e) {
        delete static_cast<ClickCtx*>(lv_event_get_user_data(e));
    }, LV_EVENT_DELETE, ctx);
}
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

    BuildHomePage(root_);
    BuildRadioPage(root_);
    BuildMusicPage(root_);
    BuildMoreTagsPage(root_);

    time_t now = time(nullptr);
    struct tm tm_info;
    if (localtime_r(&now, &tm_info) && tm_info.tm_year > 100) {
        const char* wdays[] = {"週日", "週一", "週二", "週三", "週四", "週五", "週六"};
        char t_buf[16], d_buf[32];
        snprintf(t_buf, sizeof(t_buf), "%02d:%02d", tm_info.tm_hour, tm_info.tm_min);
        snprintf(d_buf, sizeof(d_buf), "%02d/%02d %s", tm_info.tm_mon + 1, tm_info.tm_mday, wdays[tm_info.tm_wday]);
        UpdateClock(t_buf, d_buf);
    }

    LoadVocabByIndex(0);
    ShowHomePage();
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

lv_obj_t* CustomHomeScreen::CreatePillButton(lv_obj_t* parent, const char* text, std::function<void()> on_click) {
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
    BindClick(btn, std::move(on_click));

    lv_obj_t* lbl = lv_label_create(btn);
    lv_label_set_text(lbl, text);
    lv_obj_set_style_text_font(lbl, UiFont(UiFontRole::Caption), 0);
    lv_obj_set_style_text_color(lbl, UiColorForeground(), 0);
    lv_obj_center(lbl);
    return btn;
}

void CustomHomeScreen::BuildHomePage(lv_obj_t* parent) {
    page_home_ = lv_obj_create(parent);
    lv_obj_remove_style_all(page_home_);
    lv_obj_set_size(page_home_, LV_PCT(100), LV_PCT(100));

    // 左上大時鐘卡片
    lv_obj_t* time_card = CreateEinkCard(page_home_, 320, 258, 18);
    lv_obj_set_pos(time_card, 16, 12);
    label_big_time_ = lv_label_create(time_card);
    lv_label_set_text(label_big_time_, "08:28");
    lv_obj_set_style_text_font(label_big_time_, UiFont(UiFontRole::LargeEmphasis), 0);
    lv_obj_align(label_big_time_, LV_ALIGN_CENTER, 0, -24);

    label_date_week_ = lv_label_create(time_card);
    lv_label_set_text(label_date_week_, "12/18 週五");
    lv_obj_set_style_text_font(label_date_week_, UiFont(UiFontRole::Title), 0);
    lv_obj_align(label_date_week_, LV_ALIGN_CENTER, 0, 42);

    // 右上四宮格：更多 / 網路小說 / 電台 / 音樂
    const char* icons[4] = {LV_SYMBOL_APPS, LV_SYMBOL_FILE, LV_SYMBOL_WIFI, LV_SYMBOL_AUDIO};
    const char* titles[4] = {"更多", "網路小說", "電台", "音樂"};
    std::function<void()> cbs[4] = {
        [this]() { ShowMoreTagsPage(); },
        callbacks_.on_nav_reader,
        [this]() { ShowRadioPage(); },
        [this]() { ShowMusicPage(); }
    };
    for (int i = 0; i < 4; ++i) {
        lv_obj_t* box = CreateEinkCard(page_home_, 152, 122, 16);
        lv_obj_set_pos(box, 352 + (i % 2) * 160, 12 + (i / 2) * 136);
        BindClick(box, cbs[i]);
        lv_obj_t* ic = lv_label_create(box);
        lv_label_set_text(ic, icons[i]);
        lv_obj_align(ic, LV_ALIGN_TOP_MID, 0, 18);
        lv_obj_t* lbl = lv_label_create(box);
        lv_label_set_text(lbl, titles[i]);
        lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -14);
    }

    // 中間閱讀進度卡片
    lv_obj_t* r_card = CreateEinkCard(page_home_, 648, 284, 18);
    lv_obj_set_pos(r_card, 16, 286);
    lv_obj_t* r_hdr = lv_label_create(r_card);
    lv_label_set_text(r_hdr, LV_SYMBOL_EDIT " 目前閱讀進度");
    lv_obj_set_style_text_font(r_hdr, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_pos(r_hdr, 18, 16);
    lv_obj_t* btn_cont = CreatePillButton(r_card, "繼續閱讀>", callbacks_.on_continue_reading);
    lv_obj_align(btn_cont, LV_ALIGN_TOP_RIGHT, -16, 12);

    lv_obj_t* cover = CreateEinkCard(r_card, 126, 176, 6);
    lv_obj_set_pos(cover, 18, 76);
    lv_obj_t* cover_txt = lv_label_create(cover);
    lv_label_set_text(cover_txt, "書封");
    lv_obj_center(cover_txt);

    label_book_title_ = lv_label_create(r_card);
    lv_label_set_text(label_book_title_, "神鵰俠侶_精校版_含封面");
    lv_obj_set_width(label_book_title_, 460);
    lv_obj_set_style_text_font(label_book_title_, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_pos(label_book_title_, 166, 76);

    label_chapter_ = lv_label_create(r_card);
    lv_label_set_text(label_chapter_, "金庸");
    lv_obj_set_pos(label_chapter_, 166, 134);

    bar_reading_ = lv_bar_create(r_card);
    lv_obj_set_size(bar_reading_, 360, 16);
    lv_obj_set_pos(bar_reading_, 166, 182);
    lv_obj_set_style_border_color(bar_reading_, UiColorForeground(), 0);
    lv_obj_set_style_border_width(bar_reading_, 2, 0);
    lv_obj_set_style_bg_color(bar_reading_, UiColorBackground(), LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar_reading_, UiColorForeground(), LV_PART_INDICATOR);

    label_percent_ = lv_label_create(r_card);
    lv_label_set_text(label_percent_, "0%");
    lv_obj_set_pos(label_percent_, 540, 175);

    label_reading_stats_ = lv_label_create(r_card);
    lv_label_set_text(label_reading_stats_, "已讀0%，累計閱讀2663分鐘");
    lv_obj_set_pos(label_reading_stats_, 166, 222);

    // 每日單字卡片
    lv_obj_t* v_card = CreateEinkCard(page_home_, 648, 396, 18);
    lv_obj_set_pos(v_card, 16, 588);
    lv_obj_t* v_hdr = lv_label_create(v_card);
    lv_label_set_text(v_hdr, "★ 每日單字");
    lv_obj_set_style_text_font(v_hdr, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_pos(v_hdr, 18, 18);

    lv_obj_t* b_say = CreatePillButton(v_card, "發音", callbacks_.on_vocab_pronounce);
    lv_obj_set_pos(b_say, 225, 12);
    lv_obj_t* b_prev = CreatePillButton(v_card, "上一個", [this]() { LoadVocabByIndex(vocab_index_ - 1); });
    lv_obj_set_pos(b_prev, 345, 12);
    lv_obj_t* b_next = CreatePillButton(v_card, "下一個", [this]() { LoadVocabByIndex(vocab_index_ + 1); });
    lv_obj_set_pos(b_next, 488, 12);

    label_vocab_word_ = lv_label_create(v_card);
    lv_obj_set_style_text_font(label_vocab_word_, UiFont(UiFontRole::LargeEmphasis), 0);
    lv_obj_set_pos(label_vocab_word_, 22, 92);

    label_vocab_def_ = lv_label_create(v_card);
    lv_obj_set_style_text_font(label_vocab_def_, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_pos(label_vocab_def_, 22, 160);

    const char* tag_titles[2] = {"英文", "中文"};
    lv_obj_t** ex_targets[2] = {&label_example_en_, &label_example_zh_};
    for (int i = 0; i < 2; ++i) {
        lv_obj_t* tag = lv_obj_create(v_card);
        lv_obj_remove_style_all(tag);
        lv_obj_set_size(tag, 68, 36);
        lv_obj_set_pos(tag, 22, 236 + i * 74);
        lv_obj_set_style_bg_color(tag, UiColorForeground(), 0);
        lv_obj_set_style_bg_opa(tag, LV_OPA_COVER, 0);
        lv_obj_set_style_radius(tag, 6, 0);
        lv_obj_t* tl = lv_label_create(tag);
        lv_label_set_text(tl, tag_titles[i]);
        lv_obj_set_style_text_color(tl, UiColorBackground(), 0);
        lv_obj_center(tl);

        *ex_targets[i] = lv_label_create(v_card);
        lv_obj_set_width(*ex_targets[i], 520);
        lv_obj_set_long_mode(*ex_targets[i], LV_LABEL_LONG_WRAP);
        lv_obj_set_pos(*ex_targets[i], 102, 238 + i * 74);
    }

    // 底部五格導航欄
    const char* nav_icons[5] = {LV_SYMBOL_SETTINGS, LV_SYMBOL_EYE_OPEN, LV_SYMBOL_FILE, LV_SYMBOL_IMAGE, LV_SYMBOL_UPLOAD};
    const char* nav_names[5] = {"設定", "小智AI", "閱讀", "壁紙", "傳檔"};
    std::function<void()> nav_cbs[5] = {
        callbacks_.on_nav_settings, callbacks_.on_nav_ai, callbacks_.on_nav_reader,
        callbacks_.on_nav_wallpaper, callbacks_.on_nav_transfer
    };
    for (int i = 0; i < 5; ++i) {
        lv_obj_t* btn = CreateEinkCard(page_home_, 120, 128, 16);
        lv_obj_align(btn, LV_ALIGN_BOTTOM_LEFT, 16 + i * 132, -16);
        BindClick(btn, nav_cbs[i]);
        lv_obj_t* ic = lv_label_create(btn);
        lv_label_set_text(ic, nav_icons[i]);
        lv_obj_align(ic, LV_ALIGN_TOP_MID, 0, 20);
        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, nav_names[i]);
        lv_obj_align(lbl, LV_ALIGN_BOTTOM_MID, 0, -14);
    }
}

void CustomHomeScreen::BuildRadioPage(lv_obj_t* parent) {
    page_radio_ = lv_obj_create(parent);
    lv_obj_remove_style_all(page_radio_);
    lv_obj_set_size(page_radio_, LV_PCT(100), LV_PCT(100));

    lv_obj_t* top_bar = CreateEinkCard(page_radio_, 460, 64, 12);
    lv_obj_set_pos(top_bar, 16, 12);
    lv_obj_set_style_bg_color(top_bar, UiColorForeground(), 0);
    lv_obj_t* top_lbl = lv_label_create(top_bar);
    lv_label_set_text(top_lbl, "網路廣播電台 (10)");
    lv_obj_set_style_text_color(top_lbl, UiColorBackground(), 0);
    lv_obj_center(top_lbl);

    lv_obj_t* reload_btn = CreateEinkCard(page_radio_, 172, 64, 12);
    lv_obj_set_pos(reload_btn, 492, 12);
    BindClick(reload_btn, [this]() { RefreshRadioUI(); });
    lv_obj_t* rl = lv_label_create(reload_btn);
    lv_label_set_text(rl, "重載清單");
    lv_obj_center(rl);

    lv_obj_t* ctrl_card = CreateEinkCard(page_radio_, 648, 300, 16);
    lv_obj_set_pos(ctrl_card, 16, 92);
    label_radio_now_ = lv_label_create(ctrl_card);
    lv_obj_set_style_text_font(label_radio_now_, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_pos(label_radio_now_, 20, 56);
    label_radio_status_ = lv_label_create(ctrl_card);
    lv_obj_set_pos(label_radio_status_, 20, 100);

    const char* r_btns[4] = {"上一台", "播放", "停止", "下一台"};
    std::function<void()> r_cbs[4] = {
        [this]() { radio_index_ = (radio_index_ + kRadioStations.size() - 1) % kRadioStations.size(); RefreshRadioUI(); },
        [this]() { radio_playing_ = true; RefreshRadioUI(); },
        [this]() { radio_playing_ = false; RefreshRadioUI(); },
        [this]() { radio_index_ = (radio_index_ + 1) % kRadioStations.size(); RefreshRadioUI(); }
    };
    for (int i = 0; i < 4; ++i) {
        lv_obj_t* b = CreateEinkCard(ctrl_card, 142, 58, 12);
        lv_obj_set_pos(b, 20 + i * 154, 152);
        BindClick(b, r_cbs[i]);
        lv_obj_t* l = lv_label_create(b);
        lv_label_set_text(l, r_btns[i]);
        lv_obj_center(l);
    }

    lv_obj_t* v_down = CreateEinkCard(ctrl_card, 142, 56, 12);
    lv_obj_set_pos(v_down, 20, 224);
    BindClick(v_down, [this]() { if (radio_vol_ >= 10) radio_vol_ -= 10; RefreshRadioUI(); });
    lv_obj_t* vdl = lv_label_create(v_down); lv_label_set_text(vdl, "音量 -"); lv_obj_center(vdl);

    label_radio_vol_ = lv_label_create(ctrl_card);
    lv_obj_set_pos(label_radio_vol_, 180, 236);

    lv_obj_t* v_up = CreateEinkCard(ctrl_card, 142, 56, 12);
    lv_obj_set_pos(v_up, 328, 224);
    BindClick(v_up, [this]() { if (radio_vol_ <= 90) radio_vol_ += 10; RefreshRadioUI(); });
    lv_obj_t* vul = lv_label_create(v_up); lv_label_set_text(vul, "音量 +"); lv_obj_center(vul);

    lv_obj_t* list_card = CreateEinkCard(page_radio_, 648, 460, 16);
    lv_obj_set_pos(list_card, 16, 408);
    for (int i = 0; i < 5; ++i) {
        lv_obj_t* row = CreateEinkCard(list_card, 616, 76, 12);
        lv_obj_set_pos(row, 16, 16 + i * 86);
        BindClick(row, [this, i]() {
            int idx = radio_page_idx_ * 5 + i;
            if (idx < (int)kRadioStations.size()) { radio_index_ = idx; radio_playing_ = true; RefreshRadioUI(); }
        });
        radio_list_items_[i] = lv_label_create(row);
        lv_obj_set_pos(radio_list_items_[i], 14, 20);
        radio_list_tags_[i] = lv_label_create(row);
        lv_obj_align(radio_list_tags_[i], LV_ALIGN_RIGHT_MID, -14, 0);
    }

    lv_obj_t* prev_p = CreateEinkCard(page_radio_, 190, 64, 12);
    lv_obj_set_pos(prev_p, 16, 886);
    BindClick(prev_p, [this]() { if (radio_page_idx_ > 0) { radio_page_idx_--; RefreshRadioUI(); } });
    lv_obj_t* ppl = lv_label_create(prev_p); lv_label_set_text(ppl, "< 上一頁"); lv_obj_center(ppl);

    label_radio_page_ = lv_label_create(page_radio_);
    lv_obj_set_pos(label_radio_page_, 286, 902);

    lv_obj_t* next_p = CreateEinkCard(page_radio_, 190, 64, 12);
    lv_obj_set_pos(next_p, 474, 886);
    BindClick(next_p, [this]() { if ((radio_page_idx_ + 1) * 5 < (int)kRadioStations.size()) { radio_page_idx_++; RefreshRadioUI(); } });
    lv_obj_t* npl = lv_label_create(next_p); lv_label_set_text(npl, "下一頁 >"); lv_obj_center(npl);

    lv_obj_t* back_btn = CreateEinkCard(page_radio_, 648, 72, 16);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_MID, 0, -16);
    BindClick(back_btn, [this]() { ShowHomePage(); });
    lv_obj_t* bl = lv_label_create(back_btn);
    lv_label_set_text(bl, "← 返回主畫面（按「停止」可徹底釋放資源）");
    lv_obj_center(bl);
}

void CustomHomeScreen::BuildMusicPage(lv_obj_t* parent) {
    page_music_ = lv_obj_create(parent);
    lv_obj_remove_style_all(page_music_);
    lv_obj_set_size(page_music_, LV_PCT(100), LV_PCT(100));

    lv_obj_t* top_bar = CreateEinkCard(page_music_, 460, 64, 12);
    lv_obj_set_pos(top_bar, 16, 12);
    lv_obj_set_style_bg_color(top_bar, UiColorForeground(), 0);
    lv_obj_t* top_lbl = lv_label_create(top_bar);
    lv_label_set_text(top_lbl, "本地音樂 (8)");
    lv_obj_set_style_text_color(top_lbl, UiColorBackground(), 0);
    lv_obj_center(top_lbl);

    lv_obj_t* reload_btn = CreateEinkCard(page_music_, 172, 64, 12);
    lv_obj_set_pos(reload_btn, 492, 12);
    BindClick(reload_btn, [this]() { RefreshMusicUI(); });
    lv_obj_t* rl = lv_label_create(reload_btn); lv_label_set_text(rl, "重整"); lv_obj_center(rl);

    lv_obj_t* ctrl_card = CreateEinkCard(page_music_, 648, 280, 16);
    lv_obj_set_pos(ctrl_card, 16, 92);
    label_music_now_ = lv_label_create(ctrl_card);
    lv_obj_set_style_text_font(label_music_now_, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_pos(label_music_now_, 20, 22);
    label_music_status_ = lv_label_create(ctrl_card);
    lv_obj_set_pos(label_music_status_, 20, 68);

    const char* m_btns[4] = {"上一首", "播放", "停止", "下一首"};
    std::function<void()> m_cbs[4] = {
        [this]() { music_index_ = (music_index_ + kMusicTracks.size() - 1) % kMusicTracks.size(); RefreshMusicUI(); },
        [this]() { music_playing_ = true; RefreshMusicUI(); },
        [this]() { music_playing_ = false; RefreshMusicUI(); },
        [this]() { music_index_ = (music_index_ + 1) % kMusicTracks.size(); RefreshMusicUI(); }
    };
    for (int i = 0; i < 4; ++i) {
        lv_obj_t* b = CreateEinkCard(ctrl_card, 142, 58, 12);
        lv_obj_set_pos(b, 20 + i * 154, 132);
        BindClick(b, m_cbs[i]);
        lv_obj_t* l = lv_label_create(b); lv_label_set_text(l, m_btns[i]); lv_obj_center(l);
    }

    lv_obj_t* v_down = CreateEinkCard(ctrl_card, 180, 56, 12);
    lv_obj_set_pos(v_down, 20, 206);
    BindClick(v_down, [this]() { if (music_vol_ >= 10) music_vol_ -= 10; RefreshMusicUI(); });
    lv_obj_t* vdl = lv_label_create(v_down); lv_label_set_text(vdl, "音量 -"); lv_obj_center(vdl);

    label_music_vol_ = lv_label_create(ctrl_card);
    lv_obj_set_pos(label_music_vol_, 260, 218);

    lv_obj_t* v_up = CreateEinkCard(ctrl_card, 180, 56, 12);
    lv_obj_set_pos(v_up, 448, 206);
    BindClick(v_up, [this]() { if (music_vol_ <= 90) music_vol_ += 10; RefreshMusicUI(); });
    lv_obj_t* vul = lv_label_create(v_up); lv_label_set_text(vul, "音量 +"); lv_obj_center(vul);

    lv_obj_t* list_card = CreateEinkCard(page_music_, 648, 480, 16);
    lv_obj_set_pos(list_card, 16, 388);
    for (int i = 0; i < 6; ++i) {
        music_list_boxes_[i] = CreateEinkCard(list_card, 616, 66, 12);
        lv_obj_set_pos(music_list_boxes_[i], 16, 14 + i * 76);
        BindClick(music_list_boxes_[i], [this, i]() {
            int idx = music_page_idx_ * 6 + i;
            if (idx < (int)kMusicTracks.size()) { music_index_ = idx; music_playing_ = true; RefreshMusicUI(); }
        });
        music_list_labels_[i] = lv_label_create(music_list_boxes_[i]);
        lv_obj_set_pos(music_list_labels_[i], 16, 16);
    }

    lv_obj_t* prev_p = CreateEinkCard(page_music_, 190, 64, 12);
    lv_obj_set_pos(prev_p, 16, 886);
    BindClick(prev_p, [this]() { if (music_page_idx_ > 0) { music_page_idx_--; RefreshMusicUI(); } });
    lv_obj_t* ppl = lv_label_create(prev_p); lv_label_set_text(ppl, "< 上一頁"); lv_obj_center(ppl);

    label_music_page_ = lv_label_create(page_music_);
    lv_obj_set_pos(label_music_page_, 286, 902);

    lv_obj_t* next_p = CreateEinkCard(page_music_, 190, 64, 12);
    lv_obj_set_pos(next_p, 474, 886);
    BindClick(next_p, [this]() { if ((music_page_idx_ + 1) * 6 < (int)kMusicTracks.size()) { music_page_idx_++; RefreshMusicUI(); } });
    lv_obj_t* npl = lv_label_create(next_p); lv_label_set_text(npl, "下一頁 >"); lv_obj_center(npl);

    lv_obj_t* back_btn = CreateEinkCard(page_music_, 648, 72, 16);
    lv_obj_align(back_btn, LV_ALIGN_BOTTOM_MID, 0, -16);
    BindClick(back_btn, [this]() { ShowHomePage(); });
    lv_obj_t* bl = lv_label_create(back_btn);
    lv_label_set_text(bl, "← 返回主畫面（音樂背景繼續播放）");
    lv_obj_center(bl);
}

void CustomHomeScreen::BuildMoreTagsPage(lv_obj_t* parent) {
    page_tags_ = lv_obj_create(parent);
    lv_obj_remove_style_all(page_tags_);
    lv_obj_set_size(page_tags_, LV_PCT(100), LV_PCT(100));

    lv_obj_t* title = lv_label_create(page_tags_);
    lv_label_set_text(title, "功能吊牌與擴充");
    lv_obj_set_style_text_font(title, UiFont(UiFontRole::TitleEmphasis), 0);
    lv_obj_set_pos(title, 20, 24);

    lv_obj_t* back = CreateEinkCard(page_tags_, 180, 64, 12);
    lv_obj_set_pos(back, 484, 12);
    BindClick(back, [this]() { ShowHomePage(); });
    lv_obj_t* bl = lv_label_create(back); lv_label_set_text(bl, "返回首頁"); lv_obj_center(bl);

    for (int i = 0; i < 8; ++i) {
        lv_obj_t* card = CreateEinkCard(page_tags_, 316, 176, 16);
        lv_obj_set_pos(card, 16 + (i % 2) * 332, 96 + (i / 2) * 192);
        if (kTagSlots[i].active) {
            lv_obj_set_style_bg_color(card, UiColorForeground(), 0);
        }
        if (i == 0) BindClick(card, callbacks_.on_nav_ai);
        if (i == 1) BindClick(card, callbacks_.on_continue_reading);

        lv_color_t fg = kTagSlots[i].active ? UiColorBackground() : UiColorForeground();
        lv_obj_t* no_lbl = lv_label_create(card);
        lv_label_set_text(no_lbl, kTagSlots[i].no);
        lv_obj_set_style_text_color(no_lbl, fg, 0);
        lv_obj_align(no_lbl, LV_ALIGN_TOP_RIGHT, -16, 14);

        lv_obj_t* t_lbl = lv_label_create(card);
        lv_label_set_text(t_lbl, kTagSlots[i].title);
        lv_obj_set_style_text_font(t_lbl, UiFont(UiFontRole::TitleEmphasis), 0);
        lv_obj_set_style_text_color(t_lbl, fg, 0);
        lv_obj_align(t_lbl, LV_ALIGN_CENTER, 0, 8);

        lv_obj_t* d_lbl = lv_label_create(card);
        lv_label_set_text(d_lbl, kTagSlots[i].desc);
        lv_obj_set_style_text_font(d_lbl, UiFont(UiFontRole::Caption), 0);
        lv_obj_set_style_text_color(d_lbl, fg, 0);
        lv_obj_align(d_lbl, LV_ALIGN_BOTTOM_MID, 0, -16);
    }

    lv_obj_t* foot = CreateEinkCard(page_tags_, 648, 108, 16);
    lv_obj_set_pos(foot, 16, 876);
    lv_obj_t* fl = lv_label_create(foot);
    lv_label_set_text(fl, "• 目前閱讀：《神鵰俠侶_精校版_含封面》\n• 記憶聽書：《十日終焉》· 第1章 空屋 第17頁");
    lv_obj_set_pos(fl, 20, 20);
}

void CustomHomeScreen::ShowHomePage() {
    lv_obj_clear_flag(page_home_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(page_radio_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(page_music_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(page_tags_, LV_OBJ_FLAG_HIDDEN);
}

void CustomHomeScreen::ShowRadioPage() {
    RefreshRadioUI();
    lv_obj_add_flag(page_home_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(page_radio_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(page_music_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(page_tags_, LV_OBJ_FLAG_HIDDEN);
}

void CustomHomeScreen::ShowMusicPage() {
    RefreshMusicUI();
    lv_obj_add_flag(page_home_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(page_radio_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(page_music_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(page_tags_, LV_OBJ_FLAG_HIDDEN);
}

void CustomHomeScreen::ShowMoreTagsPage() {
    lv_obj_add_flag(page_home_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(page_radio_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(page_music_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(page_tags_, LV_OBJ_FLAG_HIDDEN);
}

void CustomHomeScreen::LoadVocabByIndex(int index) {
    const int count = static_cast<int>(kVocabList.size());
    vocab_index_ = (index % count + count) % count;
    UpdateDailyVocab(kVocabList[vocab_index_]);
}

void CustomHomeScreen::RefreshRadioUI() {
    char buf[64];
    lv_label_set_text(label_radio_now_, kRadioStations[radio_index_].name);
    lv_label_set_text(label_radio_status_, radio_playing_ ? "■ 正在收聽網路串流" : "■ 已停止（資源已釋放）");
    snprintf(buf, sizeof(buf), "音量 %d%%", radio_vol_);
    lv_label_set_text(label_radio_vol_, buf);
    snprintf(buf, sizeof(buf), "第 %d / %d 頁", radio_page_idx_ + 1, (int)(kRadioStations.size() + 4) / 5);
    lv_label_set_text(label_radio_page_, buf);

    for (int i = 0; i < 5; ++i) {
        int idx = radio_page_idx_ * 5 + i;
        if (idx < (int)kRadioStations.size()) {
            lv_label_set_text(radio_list_items_[i], kRadioStations[idx].name);
            lv_label_set_text(radio_list_tags_[i], kRadioStations[idx].tag);
        } else {
            lv_label_set_text(radio_list_items_[i], "");
            lv_label_set_text(radio_list_tags_[i], "");
        }
    }
}

void CustomHomeScreen::RefreshMusicUI() {
    char buf[64];
    lv_label_set_text(label_music_now_, kMusicTracks[music_index_]);
    lv_label_set_text(label_music_status_, music_playing_ ? "正在播放 · 背景播放已啟用" : "已停止 · 背景播放已啟用");
    snprintf(buf, sizeof(buf), "音量 %d%%", music_vol_);
    lv_label_set_text(label_music_vol_, buf);
    snprintf(buf, sizeof(buf), "第 %d / %d 頁", music_page_idx_ + 1, (int)(kMusicTracks.size() + 5) / 6);
    lv_label_set_text(label_music_page_, buf);

    for (int i = 0; i < 6; ++i) {
        int idx = music_page_idx_ * 6 + i;
        bool active = (idx == music_index_);
        lv_obj_set_style_bg_color(music_list_boxes_[i], active ? UiColorForeground() : UiColorBackground(), 0);
        lv_obj_set_style_text_color(music_list_labels_[i], active ? UiColorBackground() : UiColorForeground(), 0);
        if (idx < (int)kMusicTracks.size()) {
            lv_label_set_text(music_list_labels_[i], kMusicTracks[idx]);
        } else {
            lv_label_set_text(music_list_labels_[i], "");
        }
    }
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
    snprintf(buf, sizeof(buf), "已讀%u%%，累計閱讀%lu分鐘", snapshot.progress_percent, (unsigned long)snapshot.total_minutes);
    if (label_reading_stats_) lv_label_set_text(label_reading_stats_, buf);
}

void CustomHomeScreen::UpdateDailyVocab(const DailyVocabSnapshot& snapshot) {
    std::string title = snapshot.word + "  " + snapshot.phonetic;
    if (label_vocab_word_) lv_label_set_text(label_vocab_word_, title.c_str());
    if (label_vocab_def_) lv_label_set_text(label_vocab_def_, snapshot.definition.c_str());
    if (label_example_en_) lv_label_set_text(label_example_en_, snapshot.example_en.c_str());
    if (label_example_zh_) lv_label_set_text(label_example_zh_, snapshot.example_zh.c_str());
}