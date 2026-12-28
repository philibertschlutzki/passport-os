#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace en_news {

inline constexpr const char *kHnTopStoriesUrl = "https://hacker-news.firebaseio.com/v0/topstories.json";
inline constexpr const char *kHfDailyPapersUrl = "https://huggingface.co/api/daily_papers";

struct Story {
    uint64_t id = 0;
    int score = 0;
    char title[128] = {};
    char url[192] = {};
};

inline bool build_hn_item_url(char *out, std::size_t cap, uint64_t item_id) {
    if (item_id == 0) return false;
    const int n = std::snprintf(
        out, cap, "https://hacker-news.firebaseio.com/v0/item/%llu.json",
        static_cast<unsigned long long>(item_id));
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

inline bool build_hf_daily_papers_url(char *out, std::size_t cap, unsigned limit = 10) {
    const int n = std::snprintf(out, cap, "%s?limit=%u", kHfDailyPapersUrl, limit);
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

inline bool json_string_field(const char *obj, const char *key, char *out, std::size_t cap) {
    if (!obj || !key || !out || cap == 0) return false;
    out[0] = '\0';
    char pat[48] = {};
    const int pn = std::snprintf(pat, sizeof(pat), "\"%s\"", key);
    if (pn <= 0 || static_cast<std::size_t>(pn) >= sizeof(pat)) return false;
    const char *p = std::strstr(obj, pat);
    if (!p) return false;
    p += static_cast<std::size_t>(pn);
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
    if (*p != ':') return false;
    ++p;
    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
    if (*p != '"') return false;
    ++p;
    std::size_t i = 0;
    while (*p && *p != '"') {
        char c = *p++;
        if (c == '\\' && *p) {
            const char esc = *p++;
            c = (esc == 'n' || esc == 'r' || esc == 't') ? ' ' : esc;
        }
        if (i + 1 < cap) out[i++] = c;
    }
    out[i] = '\0';
    return i > 0;
}

inline int json_int_field(const char *obj, const char *key) {
    char pat[48] = {};
    const int pn = std::snprintf(pat, sizeof(pat), "\"%s\"", key);
    if (pn <= 0 || static_cast<std::size_t>(pn) >= sizeof(pat)) return 0;
    const char *p = std::strstr(obj, pat);
    if (!p) return 0;
    p += static_cast<std::size_t>(pn);
    while (*p == ' ' || *p == '\t' || *p == ':') ++p;
    return static_cast<int>(std::strtol(p, nullptr, 10));
}

inline bool parse_hn_story(const char *json_object, Story &out) {
    out = {};
    if (!json_string_field(json_object, "title", out.title, sizeof(out.title))) return false;
    out.id = static_cast<uint64_t>(json_int_field(json_object, "id"));
    out.score = json_int_field(json_object, "score");
    json_string_field(json_object, "url", out.url, sizeof(out.url));
    return true;
}

inline bool parse_hf_paper(const char *json_object, Story &out) {
    out = {};
    if (!json_string_field(json_object, "title", out.title, sizeof(out.title))) return false;
    out.score = json_int_field(json_object, "upvotes");
    json_string_field(json_object, "id", out.url, sizeof(out.url));
    return true;
}

inline std::size_t parse_hn_id_list(const char *json_array, uint64_t *ids, std::size_t max_ids) {
    if (!json_array || !ids || max_ids == 0) return 0;
    std::size_t count = 0;
    const char *p = json_array;
    while (*p && count < max_ids) {
        if (*p >= '0' && *p <= '9') {
            char *end = nullptr;
            const unsigned long long val = std::strtoull(p, &end, 10);
            if (end && end > p) {
                ids[count++] = static_cast<uint64_t>(val);
                p = end;
                continue;
            }
        }
        ++p;
    }
    return count;
}

}  // namespace en_news
