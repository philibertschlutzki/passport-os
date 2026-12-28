#pragma once

#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "en_http_fetch.h"

namespace itunes_rss {

inline constexpr const char *kSearchBaseUrl = "https://itunes.apple.com/search";

struct PodcastShow {
    char title[96] = {};
    char author[64] = {};
    char feed_url[256] = {};
    uint32_t track_count = 0;
};

struct RssEpisode {
    char title[96] = {};
    char audio_url[256] = {};
    uint32_t length_bytes = 0;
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

inline bool build_search_url(char *out, std::size_t cap, const char *term, unsigned limit = 10) {
    if (!term || !term[0]) return false;
    char enc[128] = {};
    if (!url_encode(term, enc, sizeof(enc))) return false;
    const int n = std::snprintf(
        out, cap, "%s?media=podcast&entity=podcast&limit=%u&term=%s", kSearchBaseUrl, limit, enc);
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

inline bool parse_show(const char *json_object, PodcastShow &out) {
    out = {};
    if (!json_string_field(json_object, "collectionName", out.title, sizeof(out.title))) {
        return false;
    }
    if (!json_string_field(json_object, "feedUrl", out.feed_url, sizeof(out.feed_url))) {
        return false;
    }
    json_string_field(json_object, "artistName", out.author, sizeof(out.author));
    const char *tc = std::strstr(json_object, "\"trackCount\"");
    if (tc) {
        tc += 12;
        while (*tc == ' ' || *tc == '\t' || *tc == ':') ++tc;
        out.track_count = static_cast<uint32_t>(std::strtoul(tc, nullptr, 10));
    }
    return true;
}

inline bool extract_xml_attr(const char *tag, const char *attr, char *out, std::size_t cap) {
    if (!tag || !attr || !out || cap == 0) return false;
    out[0] = '\0';
    char pat[32] = {};
    const int pn = std::snprintf(pat, sizeof(pat), "%s=\"", attr);
    if (pn <= 0 || static_cast<std::size_t>(pn) >= sizeof(pat)) return false;
    const char *p = std::strstr(tag, pat);
    if (!p) return false;
    p += static_cast<std::size_t>(pn);
    std::size_t i = 0;
    while (*p && *p != '"') {
        if (i + 1 < cap) out[i++] = *p;
        ++p;
    }
    out[i] = '\0';
    return i > 0;
}

// Parses a single <item>...</item> RSS fragment for its <title> and audio <enclosure>.
inline bool parse_rss_item(const char *item_xml, RssEpisode &out) {
    out = {};
    if (!item_xml) return false;
    const char *enc = std::strstr(item_xml, "<enclosure");
    if (!enc) return false;
    const char *enc_end = std::strchr(enc, '>');
    if (!enc_end) return false;
    if (!extract_xml_attr(enc, "url", out.audio_url, sizeof(out.audio_url))) return false;
    char len_buf[24] = {};
    if (extract_xml_attr(enc, "length", len_buf, sizeof(len_buf))) {
        out.length_bytes = static_cast<uint32_t>(std::strtoul(len_buf, nullptr, 10));
    }
    const char *t0 = std::strstr(item_xml, "<title>");
    const char *t1 = t0 ? std::strstr(t0 + 7, "</title>") : nullptr;
    if (t0 && t1 && t1 > t0 + 7) {
        const char *s = t0 + 7;
        std::size_t len = static_cast<std::size_t>(t1 - s);
        if (len >= 12 && std::strncmp(s, "<![CDATA[", 9) == 0 &&
            std::strncmp(t1 - 3, "]]>", 3) == 0) {
            s += 9;
            len -= 12;
        }
        if (len >= sizeof(out.title)) len = sizeof(out.title) - 1;
        std::memcpy(out.title, s, len);
        out.title[len] = '\0';
    }
    return true;
}

template <typename GetFn>
inline std::size_t search_podcasts_with(const char *url, PodcastShow *out, std::size_t max_out, GetFn &&http_get) {
    if (!url || !out || max_out == 0) return 0;
    struct State {
        PodcastShow *out;
        std::size_t max_out;
        std::size_t count = 0;
        en_http::JsonObjectStream<2048> stream;
    } state{out, max_out, 0, {}};
    state.stream.target_depth = 2;  // {"resultCount":N,"results":[{...}]}

    auto on_chunk = [](const char *data, std::size_t len, void *ctx) -> bool {
        auto *st = static_cast<State *>(ctx);
        st->stream.feed(data, len, [&](const char *obj) {
            if (st->count >= st->max_out) return;
            PodcastShow item;
            if (parse_show(obj, item)) st->out[st->count++] = item;
        });
        return st->count < st->max_out;
    };
    http_get(url, on_chunk, &state);
    return state.count;
}

template <typename GetFn>
inline std::size_t fetch_rss_episodes_with(const char *feed_url, RssEpisode *out, std::size_t max_out, GetFn &&http_get) {
    if (!feed_url || !out || max_out == 0) return 0;
    struct State {
        RssEpisode *out;
        std::size_t max_out;
        std::size_t count = 0;
        en_http::XmlItemStream<4096> stream;
    } state{out, max_out, 0, {}};

    auto on_chunk = [](const char *data, std::size_t len, void *ctx) -> bool {
        auto *st = static_cast<State *>(ctx);
        st->stream.feed(data, len, [&](const char *item_xml) {
            if (st->count >= st->max_out) return;
            RssEpisode ep;
            if (parse_rss_item(item_xml, ep)) st->out[st->count++] = ep;
        });
        return st->count < st->max_out;
    };
    http_get(feed_url, on_chunk, &state);
    return state.count;
}

#ifdef ESP_PLATFORM
inline std::size_t search_podcasts(const char *url, PodcastShow *out, std::size_t max_out,
                                   const en_http::FetchOptions &opts = {}) {
    return search_podcasts_with(url, out, max_out,
                                [&](const char *u, en_http::ChunkFn cb, void *ctx) {
                                    return en_http::stream_get(u, cb, ctx, opts);
                                });
}

inline std::size_t fetch_rss_episodes(const char *feed_url, RssEpisode *out, std::size_t max_out,
                                      const en_http::FetchOptions &opts = {}) {
    return fetch_rss_episodes_with(feed_url, out, max_out,
                                   [&](const char *u, en_http::ChunkFn cb, void *ctx) {
                                       return en_http::stream_get(u, cb, ctx, opts);
                                   });
}
#endif

}  // namespace itunes_rss
