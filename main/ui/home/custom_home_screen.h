cpp
#pragma once

#include <cstdint>
#include <functional>
#include <string>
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

    lv_obj_t* root() const { return root_; }

private:
    void BuildTopHeroSection(lv_obj_t* parent, int top_y);
    void BuildReadingSection(lv_obj_t* parent, int top_y);
    void BuildVocabSection(lv_obj_t* parent, int top_y);
    void BuildBottomNavBar(lv_obj_t* parent);

    lv_obj_t* CreateEinkCard(lv_obj_t* parent, int32_t w, int32_t h, int32_t radius = 16);
    lv_obj_t* CreatePillButton(lv_obj_t* parent, const char* text, std::function<void()>* cb_ptr);

    CustomHomeCallbacks callbacks_;
    lv_obj_t* root_ = nullptr;

    lv_obj_t* label_big_time_ = nullptr;
    lv_obj_t* label_date_week_ = nullptr;

    lv_obj_t* img_book_cover_ = nullptr;
    lv_obj_t* label_book_title_ = nullptr;
    lv_obj_t* label_chapter_ = nullptr;
    lv_obj_t* bar_reading_ = nullptr;
    lv_obj_t* label_percent_ = nullptr;
    lv_obj_t* label_reading_stats_ = nullptr;

    lv_obj_t* label_vocab_word_ = nullptr;
    lv_obj_t* label_vocab_def_ = nullptr;
    lv_obj_t* label_example_en_ = nullptr;
    lv_obj_t* label_example_zh_ = nullptr;

    // 內建預設單字庫，支援「上一個 / 下一個」即時切換練習
    int vocab_index_ = 0;
    void LoadVocabByIndex(int index);
};