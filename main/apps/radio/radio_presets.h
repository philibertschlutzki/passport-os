#pragma once
#include "radio_player.h"
#include "app_locale.h"

inline constexpr RadioStation kChinaVoice{"中国之声", PASSPORT_TR("CNR · News", "CNR · News"), "http://satellitepull.cnr.cn/live/wxzgzs/playlist.m3u8", 0};

// Shared presets: one catalog failure must not leave the radio with one station.
inline constexpr RadioStation kRadioPresets[] = {
#ifdef PASSPORT_RADIO_HLS_TEST
    {"经济之声", PASSPORT_TR("HLS · TS/AAC", "HLS · TS/AAC"), "http://ngcdn002.cnr.cn/live/jjzs/index.m3u8", 0},
    {"华语金曲", PASSPORT_TR("HLS · AAC", "HLS · AAC"), "http://ls.qingting.fm/live/3412131.m3u8?bitrate=64", 0},
    {"凤凰资讯", PASSPORT_TR("HLS · TS/AAC", "HLS · TS/AAC"), "http://playtv-live.ifeng.com/live/06OLEEWQKN4_audio.m3u8", 0},
    {"SomaFM", PASSPORT_TR("US · MP3 test", "US · MP3 test"), "https://ice6.somafm.com/groovesalad-128-mp3", 0},
    {"MANGORADIO", PASSPORT_TR("DE · MP3 test", "DE · MP3 test"), "https://mangoradio.stream.laut.fm/mangoradio", 0},
    kChinaVoice,
#else
    kChinaVoice,
    {"怀旧音乐", PASSPORT_TR("Preset · Classics", "Preset · Classics"), "http://lhttp.qingting.fm/live/4804/64k.mp3", 0},
    {"清晨音乐", PASSPORT_TR("Preset · Easy", "Preset · Easy"), "http://lhttp.qingting.fm/live/4915/64k.mp3", 0},
    {"两广之声", PASSPORT_TR("Preset · Cantopop", "Preset · Cantopop"), "http://lhttp.qingting.fm/live/20500149/64k.mp3", 0},
    {"羊城交通", PASSPORT_TR("Preset · City", "Preset · City"), "http://lhttp.qingting.fm/live/1262/64k.mp3", 0},
    {"第一财经", PASSPORT_TR("Preset · Finance", "Preset · Finance"), "http://lhttp.qingting.fm/live/276/64k.mp3", 0},
#endif
};
