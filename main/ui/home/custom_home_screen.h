cpp
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>
#include "lvgl.h"

struct ReadingProgressSnapshot {
    std::string book_title;
    std::string chapter_name;
    uint8_t progress_percent = 0;
    uint32_t total_minutes = 0;
    const void* cover_img_src = nullptr;
};

struct DailyVocabSnapshot {
    std::string word;
    std::string phonetic;
    std::string definition;
    std::string example_en;
    std::string example_zh;
};

struct CustomHomeCallbacks {
    std::function<void()> on_open_radio;
    std::function<void()> on_open_music;
    std::function<void()> on_continue_reading;
    std::function<void()> on_vocab_pronounce;
    std::function<void()> on_vocab_prev;
    std::function<void()> on_vocab_next;
    std::function<void()> on_nav_settings;
    std::function<void()> on_nav_ai;
    std::function<void()> on_nav_reader;
    std::function<void()> on_nav_wallpaper;
    std::function<void()> on_nav_transfer;
};

class CustomHomeScreen {
public:
    CustomHomeScreen();
    ~CustomHomeScreen();

    lv_obj_t* Create(lv_obj_t* parent, int status_bar_h, const CustomHomeCallbacks& callbacks);

    void UpdateClock(const std::string& time_str, const std::string& date_weekday_str);
    void UpdateReadingProgress(const ReadingProgressSnapshot& snapshot);
    void UpdateDailyVocab(const DailyVocabSnapshot& snapshot);

    void ShowHomePage();
    void ShowRadioPage();
    void ShowMusicPage();
    void ShowMoreTagsPage();

    lv_obj_t* root() const { return root_; }

private:
    void BuildHomePage(lv_obj_t* parent);
    void BuildRadioPage(lv_obj_t* parent);
    void BuildMusicPage(lv_obj_t* parent);
    void BuildMoreTagsPage(lv_obj_t* parent);

    lv_obj_t* CreateEinkCard(lv_obj_t* parent, int32_t w, int32_t h, int32_t radius = 16);
    lv_obj_t* CreatePillButton(lv_obj_t* parent, const char* text, std::function<void()> on_click);

    CustomHomeCallbacks callbacks_;
    lv_obj_t* root_ = nullptr;

    // 四個切換頁面容器
    lv_obj_t* page_home_ = nullptr;
    lv_obj_t* page_radio_ = nullptr;
    lv_obj_t* page_music_ = nullptr;
    lv_obj_t* page_tags_ = nullptr;

    // 首頁元件
    lv_obj_t* label_big_time_ = nullptr;
    lv_obj_t* label_date_week_ = nullptr;
    lv_obj_t* label_book_title_ = nullptr;
    lv_obj_t* label_chapter_ = nullptr;
    lv_obj_t* bar_reading_ = nullptr;
    lv_obj_t* label_percent_ = nullptr;
    lv_obj_t* label_reading_stats_ = nullptr;
    lv_obj_t* label_vocab_word_ = nullptr;
    lv_obj_t* label_vocab_def_ = nullptr;
    lv_obj_t* label_example_en_ = nullptr;
    lv_obj_t* label_example_zh_ = nullptr;
    int vocab_index_ = 0;

    // 電台頁面元件
    lv_obj_t* label_radio_now_ = nullptr;
    lv_obj_t* label_radio_status_ = nullptr;
    lv_obj_t* label_radio_vol_ = nullptr;
    lv_obj_t* label_radio_page_ = nullptr;
    lv_obj_t* radio_list_items_[5] = {nullptr};
    lv_obj_t* radio_list_tags_[5] = {nullptr};
    int radio_index_ = 0;
    int radio_page_idx_ = 0;
    int radio_vol_ = 70;
    bool radio_playing_ = false;

    // 音樂頁面元件
    lv_obj_t* label_music_now_ = nullptr;
    lv_obj_t* label_music_status_ = nullptr;
    lv_obj_t* label_music_vol_ = nullptr;
    lv_obj_t* label_music_page_ = nullptr;
    lv_obj_t* music_list_boxes_[6] = {nullptr};
    lv_obj_t* music_list_labels_[6] = {nullptr};
    int music_index_ = 0;
    int music_page_idx_ = 0;
    int music_vol_ = 70;
    bool music_playing_ = false;

    void LoadVocabByIndex(int index);
    void RefreshRadioUI();
    void RefreshMusicUI();
};