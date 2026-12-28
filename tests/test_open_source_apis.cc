#include <cassert>
#include <cstdio>
#include <cstring>

#include "apps/aihot/en_news_sources.h"
#include "apps/audiobook/librivox_api.h"
#include "apps/netease/subsonic_api.h"
#include "apps/podcast/itunes_rss.h"
#include "apps/radio/radio_browser.h"

int main() {
    char url[384] = {};

    // 1. Radio Browser API
    assert(radio_browser::build_top_url(url, sizeof(url), 12, 0));
    assert(std::strstr(url, "de1.api.radio-browser.info/json/stations/search?") != nullptr);
    assert(std::strstr(url, "limit=12&offset=0") != nullptr);

    assert(radio_browser::build_country_url(url, sizeof(url), "CH", 10, 5));
    assert(std::strstr(url, "/bycountrycodeexact/CH?") != nullptr);

    assert(radio_browser::build_tag_url(url, sizeof(url), "jazz rock", 8, 0));
    assert(std::strstr(url, "/bytag/jazz%20rock?") != nullptr);

    assert(radio_browser::build_name_url(url, sizeof(url), "BBC Radio", 8, 0));
    assert(std::strstr(url, "/byname/BBC%20Radio?") != nullptr);

    radio_browser::Station st;
    const char *rb_json =
        R"({"name":"SRF 3","url":"http://example.com/old","url_resolved":"http://stream.srg-ssr.ch/m/drs3/mp3_128","country":"Switzerland","state":"Zurich","tags":"pop,rock"})";
    assert(radio_browser::parse_station(rb_json, st));
    assert(std::strcmp(st.name, "SRF 3") == 0);
    assert(std::strcmp(st.url, "http://stream.srg-ssr.ch/m/drs3/mp3_128") == 0);
    assert(std::strcmp(st.country, "Switzerland") == 0);
    assert(std::strcmp(st.state, "Zurich") == 0);
    assert(std::strcmp(st.tags, "pop,rock") == 0);
    assert(!radio_browser::parse_station(R"({"name":"Bad","url":"ftp://invalid"})", st));

    // 2. LibriVox API
    assert(librivox::build_browse_url(url, sizeof(url), 10, 20));
    assert(std::strcmp(url, "https://librivox.org/api/feed/audiobooks/?format=json&limit=10&offset=20") == 0);

    assert(librivox::build_search_url(url, sizeof(url), "Pride and Prejudice", 5, 0));
    assert(std::strstr(url, "title=^Pride%20and%20Prejudice&limit=5&offset=0") != nullptr);

    assert(librivox::build_book_detail_url(url, sizeof(url), 52));
    assert(std::strstr(url, "id=52&extended=1") != nullptr);

    librivox::Book book;
    const char *lv_book =
        R"({"id":"52","title":"Moby Dick","num_sections":"135","totaltimesecs":84000,"url_rss":"https://librivox.org/rss/52","authors":[{"first_name":"Herman","last_name":"Melville"}]})";
    assert(librivox::parse_book(lv_book, book));
    assert(book.id == 52);
    assert(book.num_sections == 135);
    assert(book.total_time_sec == 84000);
    assert(std::strcmp(book.title, "Moby Dick") == 0);
    assert(std::strcmp(book.author, "Herman Melville") == 0);

    librivox::Section sec;
    const char *lv_sec =
        R"({"section_number":"1","title":"Loomings","listen_url":"https://www.archive.org/download/moby_dick/01.mp3","playtime":"980"})";
    assert(librivox::parse_section(lv_sec, sec));
    assert(sec.section_number == 1);
    assert(sec.playtime_sec == 980);
    assert(std::strcmp(sec.title, "Loomings") == 0);
    assert(std::strcmp(sec.listen_url, "https://www.archive.org/download/moby_dick/01.mp3") == 0);

    // 3. iTunes Search + RSS
    assert(itunes_rss::build_search_url(url, sizeof(url), "99% Invisible", 8));
    assert(std::strstr(url, "https://itunes.apple.com/search?media=podcast&entity=podcast&limit=8&term=99%25%20Invisible") != nullptr);

    itunes_rss::PodcastShow show;
    const char *it_json =
        R"({"collectionName":"99% Invisible","artistName":"Roman Mars","feedUrl":"https://feeds.simplecast.com/BqbsxVfO","trackCount":600})";
    assert(itunes_rss::parse_show(it_json, show));
    assert(std::strcmp(show.title, "99% Invisible") == 0);
    assert(std::strcmp(show.author, "Roman Mars") == 0);
    assert(show.track_count == 600);

    itunes_rss::RssEpisode ep;
    const char *rss_xml =
        R"(<item><title><![CDATA[Episode 1: Intro]]></title><enclosure url="https://cdn.example.com/ep1.mp3" length="1234567" type="audio/mpeg"/></item>)";
    assert(itunes_rss::parse_rss_item(rss_xml, ep));
    assert(std::strcmp(ep.title, "Episode 1: Intro") == 0);
    assert(std::strcmp(ep.audio_url, "https://cdn.example.com/ep1.mp3") == 0);
    assert(ep.length_bytes == 1234567);

    // 4. English AI News (HN Firebase + Hugging Face Daily Papers)
    assert(en_news::build_hn_item_url(url, sizeof(url), 42001234ULL));
    assert(std::strcmp(url, "https://hacker-news.firebaseio.com/v0/item/42001234.json") == 0);
    assert(en_news::build_hf_daily_papers_url(url, sizeof(url), 5));
    assert(std::strcmp(url, "https://huggingface.co/api/daily_papers?limit=5") == 0);

    uint64_t ids[4] = {};
    assert(en_news::parse_hn_id_list("[42001, 42002, 42003, 42004, 42005]", ids, 4) == 4);
    assert(ids[0] == 42001 && ids[3] == 42004);

    en_news::Story story;
    assert(en_news::parse_hn_story(R"({"id":42001,"score":350,"title":"Open weights release","url":"https://example.org/post"})", story));
    assert(story.id == 42001 && story.score == 350);
    assert(std::strcmp(story.title, "Open weights release") == 0);

    assert(en_news::parse_hf_paper(R"({"id":"2612.01234","upvotes":88,"title":"Tiny Voice LLM"})", story));
    assert(story.score == 88);
    assert(std::strcmp(story.title, "Tiny Voice LLM") == 0);

    // 5. OpenSubsonic / Navidrome
    subsonic::Config cfg;
    std::strcpy(cfg.base_url, "http://navidrome.local:4533/");
    std::strcpy(cfg.user, "alice");
    std::strcpy(cfg.token, "0123456789abcdef");
    std::strcpy(cfg.salt, "s1");

    assert(subsonic::build_ping_url(cfg, url, sizeof(url)));
    assert(std::strstr(url, "http://navidrome.local:4533/rest/ping.view?u=alice&t=0123456789abcdef&s=s1&v=1.16.1&c=passport-os&f=json") != nullptr);

    assert(subsonic::build_search_url(cfg, "Kind of Blue", 10, url, sizeof(url)));
    assert(std::strstr(url, "/rest/search3.view?") != nullptr);
    assert(std::strstr(url, "query=Kind%20of%20Blue&songCount=10") != nullptr);

    assert(subsonic::build_stream_url(cfg, "track-42", url, sizeof(url)));
    assert(std::strstr(url, "/rest/stream.view?") != nullptr);
    assert(std::strstr(url, "id=track-42") != nullptr);

    subsonic::Song song;
    assert(subsonic::parse_song(R"({"id":"t1","title":"So What","artist":"Miles Davis","duration":562})", song));
    assert(std::strcmp(song.id, "t1") == 0 && std::strcmp(song.artist, "Miles Davis") == 0 && song.duration_sec == 562);

    subsonic::Playlist pl;
    assert(subsonic::parse_playlist(R"({"id":"p1","name":"Favorites","songCount":24})", pl));
    assert(std::strcmp(pl.name, "Favorites") == 0 && pl.song_count == 24);

    std::puts("Open-source English API modules (Radio Browser, LibriVox, iTunes/RSS, HN/HF, OpenSubsonic): PASS");
    return 0;
}
