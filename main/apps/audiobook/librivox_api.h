#pragma once

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "en_http_fetch.h"

namespace librivox {

inline constexpr const char *kBaseUrl = "https://librivox.org/api/feed/audiobooks";

struct Book {
    uint32_t id = 0;
    uint32_t num_sections = 0;
    uint32_t total_time_sec = 0;
    char title[96] = {};
    char author[64] = {};
    char rss_url[192] = {};
};

struct Section {
    uint32_t section_number = 0;
    uint32_t playtime_sec = 0;
    char title[96] = {};
    char listen_url[256] = {};
};

inline bool url_encode(const char *src, char *dst, std::size_t cap) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    if (!src || !dst || cap == 0) return false;
    std::size_t out = 0;
    for (const auto *p = reinterpret_cast<const unsigned char *>(src); *p; ++p) {
        if (std::isalnum(*p) || *p == '-' || *p == '_' || *p == '.' || *p == '~') {
            if (out + 2 > cap) return false;
            dst[out++] = static_cast<char>(*p);
        } else {
            if (out + 4 > cap) return false;
            dst[out++] = '%';
            dst[out++] = kHex[*p >> 4];
            dst[out++] = kHex[*p & 0x0F];
        }
    }
    dst[out] = '\0';
    return true;
}

inline bool build_browse_url(char *out, std::size_t cap, unsigned limit = 10, unsigned offset = 0) {
    const int n = std::snprintf(
        out, cap, "%s/?format=json&limit=%u&offset=%u", kBaseUrl, limit, offset);
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

inline bool build_search_url(char *out, std::size_t cap, const char *title_query,
                             unsigned limit = 10, unsigned offset = 0) {
    if (!title_query || !title_query[0]) return false;
    char enc[128] = {};
    if (!url_encode(title_query, enc, sizeof(enc))) return false;
    const int n = std::snprintf(
        out, cap, "%s/?format=json&title=^%s&limit=%u&offset=%u", kBaseUrl, enc, limit, offset);
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

inline bool build_book_detail_url(char *out, std::size_t cap, uint32_t book_id) {
    if (book_id == 0) return false;
    const int n = std::snprintf(
        out, cap, "%s/?format=json&id=%u&extended=1", kBaseUrl, static_cast<unsigned>(book_id));
    return n > 0 && static_cast<std::size_t>(n) < cap;
}

inline bool json_string_field(const char *obj, const char *key, char *out, std::size_t cap) {
    if (!obj || !key || !out || cap == 0) return false;
    out[0] = '\0';
    char pat[48] = {};
    const int pn = std::snprintf(pat, sizeof(pat), "\"%s\"", key);
    if (pn <= 0 || static_cast<std::size_t>(pn) >= sizeof(pat)) return false;
    const char *p = obj;
    while ((p = std::strstr(p, pat)) != nullptr) {
        p += static_cast<std::size_t>(pn);
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
        if (*p != ':') continue;
        ++p;
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') ++p;
        if (*p != '"') return false;
        ++p;
        std::size_t i = 0;
        while (*p && *p != '"') {
            char c = *p++;
            if (c == '\\' && *p) {
                const char esc = *p++;
                switch (esc) {
                    case '"': c = '"'; break;
                    case '\\': c = '\\'; break;
                    case '/': c = '/'; break;
                    case 'n': c = ' '; break;
                    case 'r': c = ' '; break;
                    case 't': c = ' '; break;
                    default: c = esc; break;
                }
            }
            if (i + 1 < cap) out[i++] = c;
        }
        out[i] = '\0';
        return i > 0;
    }
    return false;
}

inline uint32_t json_uint_field(const char *obj, const char *key) {
    char buf[24] = {};
    if (json_string_field(obj, key, buf, sizeof(buf))) {
        return static_cast<uint32_t>(std::strtoul(buf, nullptr, 10));
    }
    char pat[48] = {};
    const int pn = std::snprintf(pat, sizeof(pat), "\"%s\"", key);
    if (pn <= 0 || static_cast<std::size_t>(pn) >= sizeof(pat)) return 0;
    const char *p = std::strstr(obj, pat);
    if (!p) return 0;
    p += static_cast<std::size_t>(pn);
    while (*p == ' ' || *p == '\t' || *p == ':') ++p;
    if (!std::isdigit(static_cast<unsigned char>(*p))) return 0;
    return static_cast<uint32_t>(std::strtoul(p, nullptr, 10));
}

inline bool parse_book(const char *json_object, Book &out) {
    out = {};
    out.id = json_uint_field(json_object, "id");
    if (out.id == 0 || !json_string_field(json_object, "title", out.title, sizeof(out.title))) {
        return false;
    }
    out.num_sections = json_uint_field(json_object, "num_sections");
    out.total_time_sec = json_uint_field(json_object, "totaltimesecs");
    json_string_field(json_object, "url_rss", out.rss_url, sizeof(out.rss_url));
    const char *authors = std::strstr(json_object, "\"authors\"");
    if (authors) {
        char first[32] = {};
        char last[32] = {};
        json_string_field(authors, "first_name", first, sizeof(first));
        json_string_field(authors, "last_name", last, sizeof(last));
        if (first[0] && last[0]) {
            std::snprintf(out.author, sizeof(out.author), "%s %s", first, last);
        } else if (last[0]) {
            std::snprintf(out.author, sizeof(out.author), "%s", last);
        } else if (first[0]) {
            std::snprintf(out.author, sizeof(out.author), "%s", first);
        }
    }
    return true;
}

inline bool parse_section(const char *json_object, Section &out) {
    out = {};
    if (!json_string_field(json_object, "listen_url", out.listen_url, sizeof(out.listen_url))) {
        return false;
    }
    if (std::strncmp(out.listen_url, "http://", 7) != 0 &&
        std::strncmp(out.listen_url, "https://", 8) != 0) {
        return false;
    }
    out.section_number = json_uint_field(json_object, "section_number");
    out.playtime_sec = json_uint_field(json_object, "playtime");
    json_string_field(json_object, "title", out.title, sizeof(out.title));
    return true;
}

template <typename GetFn>
inline std::size_t fetch_books_with(const char *url, Book *out, std::size_t max_out, GetFn &&http_get) {
    if (!url || !out || max_out == 0) return 0;
    struct State {
        Book *out;
        std::size_t max_out;
        std::size_t count = 0;
        en_http::JsonObjectStream<2048> stream;
    } state{out, max_out, 0, {}};
    state.stream.target_depth = 2;  // {"books":[{...}, ...]}

    auto on_chunk = [](const char *data, std::size_t len, void *ctx) -> bool {
        auto *st = static_cast<State *>(ctx);
        st->stream.feed(data, len, [&](const char *obj) {
            if (st->count >= st->max_out) return;
            Book item;
            if (parse_book(obj, item)) st->out[st->count++] = item;
        });
        return st->count < st->max_out;
    };
    http_get(url, on_chunk, &state);
    return state.count;
}

template <typename GetFn>
inline std::size_t fetch_sections_with(const char *url, Section *out, std::size_t max_out, GetFn &&http_get) {
    if (!url || !out || max_out == 0) return 0;
    struct State {
        Section *out;
        std::size_t max_out;
        std::size_t count = 0;
        en_http::JsonObjectStream<1536> stream;
    } state{out, max_out, 0, {}};
    state.stream.target_depth = 3;  // {"books":[{"sections":[{...}]}]}

    auto on_chunk = [](const char *data, std::size_t len, void *ctx) -> bool {
        auto *st = static_cast<State *>(ctx);
        st->stream.feed(data, len, [&](const char *obj) {
            if (st->count >= st->max_out) return;
            Section item;
            if (parse_section(obj, item)) st->out[st->count++] = item;
        });
        return st->count < st->max_out;
    };
    http_get(url, on_chunk, &state);
    return state.count;
}

#ifdef ESP_PLATFORM
inline std::size_t fetch_books(const char *url, Book *out, std::size_t max_out,
                               const en_http::FetchOptions &opts = {}) {
    return fetch_books_with(url, out, max_out,
                            [&](const char *u, en_http::ChunkFn cb, void *ctx) {
                                return en_http::stream_get(u, cb, ctx, opts);
                            });
}

inline std::size_t fetch_sections(const char *url, Section *out, std::size_t max_out,
                                  const en_http::FetchOptions &opts = {}) {
    return fetch_sections_with(url, out, max_out,
                               [&](const char *u, en_http::ChunkFn cb, void *ctx) {
                                   return en_http::stream_get(u, cb, ctx, opts);
                               });
}
#endif

}  // namespace librivox
