#pragma once
#include "radio_catalog.h"
#include "radio_national.h"

// The page a pause shows: carry on, or pick something else. Pure state over the
// station lists; app_radio.cc owns the keys, the directory worker and the lock.
namespace radio_library {

enum class Screen { Player, Root, Recent, Categories, Featured, Regions, Local, Results };
enum class Action { Render, Load, Play, Resume, Phone };
enum RootRow : std::size_t { kResume, kRecent, kCategory, kRegion, kLocal, kPhone, kRootRows };
struct View {
    static constexpr std::size_t kRows = 6;
    char title[64];
    const char *hint;
    char counter[24];
    char rows[kRows][sizeof(RadioStation::name)];
    std::size_t focus;
};

struct Menu {
    static constexpr std::size_t kMaxPages = 40;
    Screen screen = Screen::Player;
    Screen parent = Screen::Root;  // where Results returns to
    std::size_t root = 0, category = 0, cursor = 0, parent_cursor = 0;
    std::size_t local_count = 0;
    std::size_t home_region = SIZE_MAX;  // listed first; none until the city search has run
    RadioQuery query{};
    bool loading = false, phone_on = false;
    const char *notice = nullptr;  // replaces the hint until the next key
    std::unique_ptr<RadioDirectoryPage> result;
    uint16_t starts[kMaxPages]{};  // directory offset of each page seen so far

    bool visible() const { return screen != Screen::Player; }

    void open(std::size_t locals) {
        local_count = locals;
        screen = Screen::Root;
        cursor = root = 0;
        loading = false;
        notice = nullptr;
        result.reset();
    }

    // The groups use the same flash descriptors as normal tuning.
    std::size_t featured(std::size_t ordinal) const {
        for (std::size_t i = 0; i < radio_national::kCount; ++i)
            if (radio_national::kChannels[i].description == radio_national::kCategories[category].group) {
                if (!ordinal) return i;
                --ordinal;
            }
        return radio_national::kCount;
    }

    static std::size_t featured_count(std::size_t category) {
        std::size_t n = 0;
        for (const auto &c : radio_national::kChannels)
            n += c.description == radio_national::kCategories[category].group;
        return n;
    }

    // The listener's own province comes first, the others keep their order.
    std::size_t region(std::size_t row) const {
        if (home_region >= radio_filter_count(RadioFilter::Region)) return row;
        return !row ? home_region : row <= home_region ? row - 1 : row;
    }

    std::size_t count() const {
        switch (screen) {
            case Screen::Root: return kRootRows;
            case Screen::Recent: return result ? result->count : 1;
            case Screen::Categories: return radio_national::kCategoryCount;
            case Screen::Featured:
                return featured_count(category) + (radio_national::kCategories[category].keyword ? 1 : 0);
            case Screen::Regions: return radio_filter_count(RadioFilter::Region);
            case Screen::Local: return local_count;
            case Screen::Results:
                if (loading) return 1;
                return (result && result->count ? result->count : 1) +
                       (result && result->more ? 1 : 0) + (query.page ? 1 : 0);
            default: return 0;
        }
    }

    void move(int delta) {
        const int n = static_cast<int>(count());
        notice = nullptr;
        if (!n || loading) return;
        if (delta > 1 && cursor + delta >= static_cast<std::size_t>(n)) cursor = n - 1;
        else if (delta < -1 && static_cast<int>(cursor) + delta < 0) cursor = 0;
        else cursor = (static_cast<int>(cursor) + n + delta) % n;
    }

    void back() {
        loading = false;
        notice = nullptr;
        result.reset();
        if (screen == Screen::Root) screen = Screen::Player;
        else if (screen == Screen::Featured) { screen = Screen::Categories; cursor = category; }
        else if (screen == Screen::Results) { screen = parent; cursor = parent_cursor; }
        else { screen = Screen::Root; cursor = root; }
    }

    Action load(std::size_t page) {
        query.page = page;
        query.offset = starts[page];
        result.reset();
        loading = true;
        cursor = 0;
        return Action::Load;
    }

    Action browse(RadioFilter filter, std::size_t option) {
        parent = screen;
        parent_cursor = cursor;
        screen = Screen::Results;
        query = {filter, option, 0, 0};
        starts[0] = 0;
        return load(0);
    }

    // The worker's answer; null after a failure.
    void finish(std::unique_ptr<RadioDirectoryPage> page) {
        loading = false;
        result = std::move(page);
        if (!result || !result->more) return;
        if (query.page + 1 < kMaxPages && result->next <= UINT16_MAX)
            starts[query.page + 1] = static_cast<uint16_t>(result->next);
        else result->more = false;
    }

    Action select() {
        notice = nullptr;
        if (loading || cursor >= count()) return Action::Render;
        switch (screen) {
            case Screen::Root:
                root = cursor;
                if (root == kResume) return Action::Resume;
                if (root == kPhone) return Action::Phone;
                cursor = 0;
                if (root == kCategory) { screen = Screen::Categories; cursor = category; }
                else if (root == kRegion) screen = Screen::Regions;
                else if (root == kLocal) screen = Screen::Local;
                else {
                    screen = Screen::Recent;
                    result = radio_player_recent();
                    // The paused station heads its own history: offer the one before it.
                    if (result && result->count > 1 &&
                        !std::strcmp(result->rows[0].name, radio_player_station(radio_player_station_index()).name))
                        cursor = 1;
                }
                break;
            case Screen::Categories:
                category = cursor;
                if (!radio_national::kCategories[category].group) return browse(RadioFilter::Genre, category);
                cursor = 0;
                screen = Screen::Featured;
                break;
            case Screen::Featured:
                return cursor < featured_count(category) ? Action::Play : browse(RadioFilter::Genre, category);
            case Screen::Regions: return browse(RadioFilter::Region, region(cursor));
            case Screen::Results:
                if (result && cursor < result->count) return Action::Play;
                if (cursor == 0) return load(query.page);  // retry an empty or failed page
                if (result && result->more && cursor == (result->count ? result->count : 1)) return load(query.page + 1);
                return load(query.page ? query.page - 1 : 0);
            case Screen::Recent: return result ? Action::Play : Action::Render;
            case Screen::Local: return Action::Play;
            default: break;
        }
        return Action::Render;
    }

    void label(std::size_t index, char *out, std::size_t capacity) const {
        const auto text = [&](const char *value) { std::snprintf(out, capacity, "%s", value); };
        switch (screen) {
            case Screen::Root:
                if (index == kResume)
                    std::snprintf(out, capacity, PASSPORT_TR("Resume · %s", "Resume · %s"),
                                  radio_player_station(radio_player_station_index()).name);
                else if (index == kRecent) text(PASSPORT_TR("Recent", "Recent"));
                else if (index == kCategory) text(PASSPORT_TR("Categories", "Categories"));
                else if (index == kRegion) text(PASSPORT_TR("Regions", "Regions"));
                else if (index == kLocal)
                    std::snprintf(out, capacity, PASSPORT_TR("Local · %u", "Local · %u"), unsigned(local_count));
                else text(phone_on ? PASSPORT_TR("Phone Audio · On", "Phone Audio · On")
                                   : PASSPORT_TR("Phone Audio", "Phone Audio"));
                break;
            case Screen::Recent:
                text(result ? result->rows[index].name : PASSPORT_TR("No recent stations", "No recent stations"));
                break;
            case Screen::Categories: {
                const auto stations = featured_count(index);
                if (stations)
                    std::snprintf(out, capacity, PASSPORT_TR("%s · %u picks", "%s · %u picks"),
                                  radio_national::kCategories[index].name, unsigned(stations));
                else text(radio_national::kCategories[index].name);
                break;
            }
            case Screen::Featured: {
                const auto channel = featured(index);
                text(channel < radio_national::kCount ? radio_national::kChannels[channel].name
                                                      : PASSPORT_TR("More online stations", "More online stations"));
                break;
            }
            case Screen::Regions:
                std::snprintf(out, capacity, !index && region(0) == home_region ? PASSPORT_TR("%s · Local", "%s · Local") : "%s",
                              radio_filter_name(RadioFilter::Region, region(index)));
                break;
            case Screen::Local: text(radio_player_local_station(index).name); break;
            case Screen::Results:
                if (loading) text(PASSPORT_TR("Loading catalog", "Loading catalog"));
                else if (result && index < result->count) text(result->rows[index].name);
                else if (!index) text(result ? PASSPORT_TR("Empty · Retry", "Empty · Retry")
                                             : PASSPORT_TR("Failed · Retry", "Failed · Retry"));
                else text(result && result->more && index == (result->count ? result->count : 1)
                              ? PASSPORT_TR("Next page", "Next page") : PASSPORT_TR("Prev page", "Prev page"));
                break;
            default: text("");
        }
    }

    const char *hint() const {
        if (notice) return notice;
        const char *const pick = PASSPORT_TR("UP/DN Select · OK Play", "UP/DN Select · OK Play");
        const char *const enter = PASSPORT_TR("UP/DN Select · OK Open", "UP/DN Select · OK Open");
        switch (screen) {
            case Screen::Root: return cursor == kResume ? pick : enter;
            case Screen::Recent: return result ? pick : PASSPORT_TR("Saved after 5 s play", "Saved after 5 s play");
            case Screen::Local: return pick;
            case Screen::Featured: return cursor < featured_count(category) ? pick : enter;
            case Screen::Results:
                return loading ? PASSPORT_TR("Connecting catalog", "Connecting catalog") :
                       result && cursor < result->count ? pick : PASSPORT_TR("Press OK to continue", "Press OK to continue");
            default: return enter;
        }
    }

    void render(View &view) const {
        const std::size_t n = count();
        const char *title = "";
        switch (screen) {
            case Screen::Root: title = PASSPORT_TR("Paused · Stations", "Paused · Stations"); break;
            case Screen::Recent: title = PASSPORT_TR("Recent", "Recent"); break;
            case Screen::Categories: title = PASSPORT_TR("Categories", "Categories"); break;
            case Screen::Featured: title = radio_national::kCategories[category].name; break;
            case Screen::Regions: title = PASSPORT_TR("Regions", "Regions"); break;
            case Screen::Local: title = PASSPORT_TR("Local", "Local"); break;
            case Screen::Results: title = radio_filter_name(query.filter, query.option); break;
            default: break;
        }
        if (screen == Screen::Results)
            std::snprintf(view.title, sizeof(view.title), PASSPORT_TR("%s · P.%u", "%s · P.%u"), title, unsigned(query.page + 1));
        else std::snprintf(view.title, sizeof(view.title), "%s", title);
        if (!loading && n)
            std::snprintf(view.counter, sizeof(view.counter), "%02u/%02u", unsigned(cursor + 1), unsigned(n));
        const std::size_t first = cursor / View::kRows * View::kRows;
        view.focus = cursor - first;
        for (std::size_t i = first; i < n && i < first + View::kRows; ++i)
            label(i, view.rows[i - first], sizeof(view.rows[0]));
        view.hint = hint();
    }
};
}  // namespace radio_library
