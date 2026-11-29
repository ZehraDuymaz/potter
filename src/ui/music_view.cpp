#include <algorithm>
#include <filesystem>
#include <string>

#include <ftxui/component/component.hpp>
#include <ftxui/screen/string.hpp>

#include "system/player.hpp"
#include "system/search.hpp"
#include "ui/views.hpp"

using namespace ftxui;

namespace potter::ui {

namespace {

// The screen grows with the window, within these limits.
constexpr int kMinWidth = 60;
constexpr int kMaxWidth = 120;
// Columns of a search result row.
constexpr int kChannelWidth = 24;
constexpr int kLengthWidth = 8;
constexpr int kGap = 3;

std::string trim(const std::string& s) {
  const auto start = s.find_first_not_of(" \t");
  if (start == std::string::npos) return "";
  return s.substr(start, s.find_last_not_of(" \t") - start + 1);
}

}  // namespace

MusicScreen::MusicScreen(MpvPlayer& player, YouTubeSearch& search, Favorites& favorites,
                         const ResumePoints& resume_points, const Config& config)
    : player_(player),
      search_(search),
      favorites_(favorites),
      resume_points_(resume_points),
      config_(config) {
  InputOption option;
  option.multiline = false;
  option.cursor_position = &cursor_;
  option.transform = [](InputState state) { return state.element; };
  input_ = Input(&buffer_, option);
  // Same trick as the task panel: a visible cursor even when the box is
  // empty, rendered through a component so it wins over the list focus.
  field_ = Renderer([this] {
    if (!buffer_.empty()) return input_->Render();
    return hbox({text(" ") | focusCursorBarBlinking, filler()});
  });
}

void MusicScreen::open() {
  done_ = false;
  pending_delete_.reset();
  message_.clear();
  // Nothing to browse yet? Go straight to typing.
  typing_ = favorites_.list().empty() && search_.status().results.empty();
  if (typing_) {
    buffer_.clear();
    cursor_ = 0;
  }
}

std::vector<MusicScreen::Item> MusicScreen::items() const {
  std::vector<Item> list;
  const auto status = search_.status();
  for (std::size_t i = 0; i < status.results.size(); ++i) list.push_back({Kind::Result, i});
  // A queue of one is just what's playing.
  const auto queue = player_.state().queue;
  if (queue.size() > 1) {
    for (std::size_t i = 0; i < queue.size(); ++i) list.push_back({Kind::Queue, i});
  }
  for (std::size_t i = 0; i < favorites_.list().size(); ++i) list.push_back({Kind::Favorite, i});
  return list;
}

std::pair<std::string, std::string> MusicScreen::item_track(const Item& item) const {
  switch (item.kind) {
    case Kind::Result: {
      const auto results = search_.status().results;
      if (item.index < results.size()) return {results[item.index].url(), results[item.index].title};
      break;
    }
    case Kind::Queue: {
      const auto queue = player_.state().queue;
      if (item.index < queue.size()) {
        return {queue[item.index].target, player_.entry_title(queue[item.index])};
      }
      break;
    }
    case Kind::Favorite:
      if (item.index < favorites_.list().size()) {
        const Favorite& f = favorites_.list()[item.index];
        return {f.target, f.title};
      }
      break;
  }
  return {};
}

void MusicScreen::play_item(const Item& item) {
  const auto [target, title] = item_track(item);
  if (target.empty()) return;
  if (item.kind == Kind::Queue) {
    player_.play_index(static_cast<int>(item.index));
    offer_resume(target);
  } else {
    play(target, title);
  }
}

void MusicScreen::enqueue_item(const Item& item) {
  const auto [target, title] = item_track(item);
  if (target.empty()) return;
  if (item.kind == Kind::Queue) {
    message_ = "already in the queue - enter plays it";
  } else {
    enqueue(target, title);
  }
}

void MusicScreen::enqueue(const std::string& target, const std::string& title) {
  if (!player_.state().has_media() && !player_.loading()) {
    play(target, title);  // nothing playing: no need to wait in line
  } else {
    player_.enqueue(target, title);
    message_ = "added to queue: " + title;
  }
}

void MusicScreen::remove_item(const Item& item) {
  if (item.kind == Kind::Queue) {
    player_.remove_index(static_cast<int>(item.index));
  } else if (item.kind == Kind::Favorite) {
    favorites_.remove(item.index);
  }
}

void MusicScreen::play(const std::string& target, const std::string& title) {
  player_.play(target, title);
  offer_resume(target);
}

void MusicScreen::offer_resume(const std::string& target) {
  const std::optional<int> resume = resume_points_.get(target);
  offer_target_ = resume ? target : "";
  offer_seconds_ = resume.value_or(0);
}

std::optional<int> MusicScreen::resume_offer() const {
  if (offer_target_.empty()) return std::nullopt;
  // Only while that track is the one loading or playing.
  if (!player_.loading()) {
    const PlayerState state = player_.state();
    if (!state.has_media() || track_key(state.path) != track_key(offer_target_)) {
      return std::nullopt;
    }
  }
  return offer_seconds_;
}

void MusicScreen::submit(bool queue) {
  const std::string input = trim(buffer_);
  typing_ = false;
  if (input.empty()) return;

  switch (classify_input(input)) {
    case InputKind::Search:
      if (!YouTubeSearch::available()) {
        message_ = "searching YouTube needs yt-dlp — install it to search";
        return;
      }
      search_.start(input, config_.music_search_results);
      selected_ = 0;
      break;
    case InputKind::Url:
      queue ? enqueue(input, input) : play(input, input);
      break;
    case InputKind::File: {
      const std::string path = expand_home(input);
      std::error_code ec;
      if (!std::filesystem::exists(path, ec)) {
        message_ = "not found: " + path;
        return;
      }
      const std::string name = std::filesystem::path(path).filename().string();
      queue ? enqueue(path, name) : play(path, name);
      break;
    }
  }
  buffer_.clear();
  cursor_ = 0;
}

void MusicScreen::toggle_favorite() {
  const PlayerState state = player_.state();
  if (!state.has_media() || state.path.empty()) {
    message_ = "play something first, then press f to save it";
    return;
  }
  if (favorites_.remove_target(state.path)) {
    message_ = "removed from favorites";
  } else {
    favorites_.add(player_.display_title(), state.path);
    message_ = "★ added to favorites";
  }
}

bool MusicScreen::handle(const Event& event) {
  if (typing_) {
    if (event == Event::Return) {
      submit();
    } else if (event == Event::Tab) {
      submit(/*queue=*/true);
    } else if (event == Event::Escape) {
      typing_ = false;
    } else {
      input_->OnEvent(event);
    }
    return true;
  }

  const std::optional<Item> confirm_delete = pending_delete_;
  pending_delete_.reset();
  message_.clear();

  const auto list = items();
  if (!list.empty()) selected_ = std::clamp(selected_, 0, static_cast<int>(list.size()) - 1);

  if (event == Event::Character('/') || event == Event::Character('i') ||
      event == Event::Character('a')) {
    typing_ = true;
    buffer_.clear();
    cursor_ = 0;
  } else if (event == Event::Character('j') || event == Event::ArrowDown) {
    if (!list.empty()) selected_ = std::min(selected_ + 1, static_cast<int>(list.size()) - 1);
  } else if (event == Event::Character('k') || event == Event::ArrowUp) {
    selected_ = std::max(selected_ - 1, 0);
  } else if (event == Event::Tab) {
    // To the first row of the next section, round to the top.
    if (!list.empty()) {
      int row = selected_;
      while (row < static_cast<int>(list.size()) && list[row].kind == list[selected_].kind) ++row;
      selected_ = row < static_cast<int>(list.size()) ? row : 0;
    }
  } else if (event == Event::Return) {
    if (!list.empty()) play_item(list[selected_]);
  } else if (event == Event::Character('e')) {
    if (!list.empty()) enqueue_item(list[selected_]);
  } else if (event == Event::Character('>')) {
    player_.next();
  } else if (event == Event::Character('<')) {
    player_.previous();
  } else if (event == Event::Character('l')) {
    switch (player_.cycle_loop()) {
      case LoopMode::Off: message_ = "loop off"; break;
      case LoopMode::Track: message_ = "looping this track"; break;
      case LoopMode::Queue: message_ = "looping the queue"; break;
    }
  } else if (event == Event::Character('c')) {
    if (player_.state().queue.size() > 1) {
      player_.clear_queue();
      message_ = "queue cleared";
    }
  } else if (event == Event::Character('p') || event == Event::Character(' ')) {
    player_.toggle_pause();
  } else if (event == Event::ArrowLeft) {
    player_.seek_by(-10);
  } else if (event == Event::ArrowRight) {
    player_.seek_by(10);
  } else if (event.is_character() && event.character().size() == 1 &&
             event.character()[0] >= '0' && event.character()[0] <= '9') {
    player_.seek_percent((event.character()[0] - '0') * 10);
  } else if (event == Event::Character('r')) {
    if (const auto at = resume_offer()) {
      player_.seek_to(*at);
      message_ = "resumed at " + format_clock(*at);
    }
    offer_target_.clear();
  } else if (event == Event::Character('+') || event == Event::Character('=')) {
    player_.change_volume(+5);
  } else if (event == Event::Character('-')) {
    player_.change_volume(-5);
  } else if (event == Event::Character('f')) {
    toggle_favorite();
  } else if (event == Event::Character('x')) {
    player_.stop();
  } else if (event == Event::Character('d')) {
    if (!list.empty() && list[selected_].kind != Kind::Result) {
      if (confirm_delete == list[selected_]) {
        remove_item(list[selected_]);
      } else {
        pending_delete_ = list[selected_];
      }
    }
  } else if (event == Event::Escape || event == Event::Character('m') ||
             event == Event::Character('q')) {
    done_ = true;
  }
  return true;
}

Element MusicScreen::render(Color accent) const {
  const int width = screen_width(kMinWidth, kMaxWidth);
  // Width available for text: minus the border and the padding.
  const int inner = width - 2 - 2 * kPadX;

  if (!MpvPlayer::available()) {
    return vbox({
               text("Music") | bold,
               separator(),
               paragraph("potter plays music with mpv, which isn't installed. Install it "
                         "(and yt-dlp for YouTube), e.g.:"),
               text(""),
               text("  sudo pacman -S mpv yt-dlp      # Arch / CachyOS") | color(accent),
               text("  sudo apt install mpv yt-dlp    # Debian / Ubuntu") | color(accent),
               text("  brew install mpv yt-dlp        # macOS") | color(accent),
               separator(),
               text("press esc to close") | dim | hcenter,
           }) |
           [&](Element e) { return padded_box(std::move(e), width); };
  }

  const PlayerState state = player_.state();
  const auto status = search_.status();

  // Now playing.
  Elements now;
  if (state.has_media()) {
    const bool favorite = favorites_.contains(state.path);
    now.push_back(hbox({
        // Like a play button: what pressing p would do.
        text(state.paused ? "▶  " : "⏸  ") | color(accent),
        paragraph(player_.display_title()) | bold | flex,
        text(favorite ? " ★" : "") | color(accent),
    }));
    const double pos = state.time_pos.value_or(0);
    std::string time = format_clock(pos);
    const std::string place =
        state.queue.size() > 1 && state.queue_pos >= 0
            ? " - " + std::to_string(state.queue_pos + 1) + "/" + std::to_string(state.queue.size())
            : "";
    Element bar = text("");
    if (state.duration && *state.duration > 0) {
      time += " / " + format_clock(*state.duration) + place;
      bar = gauge(static_cast<float>(pos / *state.duration)) | color(accent) | flex;
    } else {
      time += " - live" + place;
    }
    now.push_back(hbox({text("   " + time + "  ") | dim, bar}));
  } else if (player_.loading()) {
    now.push_back(text("…  loading " + player_.display_title()) | dim);
    now.push_back(text("   YouTube links take a few seconds") | dim);
  } else {
    now.push_back(text("   nothing playing") | dim);
    now.push_back(text(""));
  }
  // Which track was skipped and why, while the one after it plays.
  const auto skipped =
      std::find_if(state.queue.begin(), state.queue.end(), [&](const QueueEntry& e) {
        return state.skipped && e.id == *state.skipped && state.failed.contains(e.id);
      });
  if (!state.gave_up.empty() && !state.has_media() && !player_.loading()) {
    now.push_back(
        hbox({text("   "), paragraph("stopped: " + std::to_string(kMaxFailuresInARow) +
                                     " tracks in a row couldn't play - " + state.gave_up)}) |
        color(Color::Red));
    if (state.gave_up == kYouTubeBlocking) {
      now.push_back(text(config_.youtube_login.empty()
                             ? "   youtube_login in the config usually fixes this - see the README"
                             : "   is your youtube_login browser signed in to YouTube?") |
                    dim);
    }
    now.push_back(text("   enter on a track tries again - x stops and clears the queue") | dim);
  } else if (skipped != state.queue.end()) {
    now.push_back(hbox({text("   "), paragraph("couldn't play \"" + player_.entry_title(*skipped) +
                                               "\": " + state.failed.at(skipped->id))}) |
                  color(Color::Red));
  } else if (!state.error.empty()) {
    now.push_back(hbox({text("   "), paragraph(state.error)}) | color(Color::Red));
  }
  if (const auto at = resume_offer()) {
    now.push_back(text("   you left off at " + format_clock(*at) + " - press r to resume") |
                  color(accent));
  }

  // The search / link box.
  Element box = typing_ ? hbox({text("search or paste a link: ") | bold, field_->Render() | flex})
                        : text("press / to search YouTube, paste a link or a file path") | dim;

  // Results and favorites share one selectable list.
  const auto list = items();
  const int selected = list.empty() ? -1 : std::clamp(selected_, 0, static_cast<int>(list.size()) - 1);
  Elements rows;
  auto add_row = [&](Element row, int index) {
    if (index == selected && !typing_) row = row | inverted | focus;
    rows.push_back(row);
  };

  if (status.searching) {
    rows.push_back(text("searching “" + status.query + "”…") | dim);
  } else if (!status.query.empty()) {
    rows.push_back(text("Results for “" + status.query + "”") | bold);
    if (!status.error.empty()) rows.push_back(text("  " + status.error) | dim);
  }
  // Results in columns: title - channel - length, with gaps between them.
  const int title_width = std::max(10, inner - 2 - kGap - kChannelWidth - kGap - kLengthWidth);
  int index = 0;
  for (const SearchResult& r : status.results) {
    const std::string length = r.duration_seconds ? format_clock(*r.duration_seconds) : "live";
    add_row(hbox({
                text("  "),
                text(fit(r.title, title_width)) | size(WIDTH, EQUAL, title_width),
                text(std::string(kGap, ' ')),
                text(fit(r.channel, kChannelWidth)) | dim | size(WIDTH, EQUAL, kChannelWidth),
                text(std::string(kGap, ' ')),
                text(pad_left(length, kLengthWidth)) | dim,
            }),
            index++);
  }

  if (state.queue.size() > 1) {
    if (!rows.empty()) rows.push_back(text(""));
    const int up_next = state.queue_pos >= 0
                            ? static_cast<int>(state.queue.size()) - state.queue_pos - 1
                            : static_cast<int>(state.queue.size());
    rows.push_back(hbox({text("Queue") | bold,
                         text("  " + std::to_string(up_next) + " up next") | dim}));
    const int number_width = static_cast<int>(std::to_string(state.queue.size()).size());
    for (std::size_t i = 0; i < state.queue.size(); ++i) {
      const bool current = static_cast<int>(i) == state.queue_pos;
      const bool played = static_cast<int>(i) < state.queue_pos;
      Element mark = text(current ? "  ▶ " : "    ") | color(accent);
      // Tracks that couldn't play say why, until they're tried again.
      const auto failed = state.failed.find(state.queue[i].id);
      const std::string why =
          failed != state.failed.end() ? fit("  ✕ " + failed->second, (inner - 6) / 2) : "";
      Element row = hbox({
          mark,
          text(pad_left(std::to_string(i + 1), number_width) + ". ") | dim,
          text(fit(player_.entry_title(state.queue[i]),
                   inner - 6 - number_width - string_width(why))) |
              flex,
          text(why) | color(Color::Red),
      });
      if (played) row = row | dim;
      if (current) row = row | bold;
      add_row(row, index++);
    }
  }

  if (!rows.empty()) rows.push_back(text(""));
  rows.push_back(text("Favorites") | bold);
  if (favorites_.list().empty()) {
    rows.push_back(text("  press f while something plays to save it here") | dim);
  }
  for (const Favorite& f : favorites_.list()) {
    add_row(hbox({text("  ★ ") | color(accent), text(fit(f.title, inner - 4)) | flex}), index++);
  }

  // Footer: a message, a delete prompt, or the key hints.
  Element footer;
  const auto [delete_target, delete_title] =
      pending_delete_ ? item_track(*pending_delete_) : std::pair<std::string, std::string>{};
  if (!delete_target.empty()) {
    const bool queue = pending_delete_->kind == Kind::Queue;
    footer = vbox({
        text("remove \"" + delete_title + "\" from " + (queue ? "the queue?" : "favorites?")) |
            color(Color::Red),
        text("press d again - any other key cancels") | dim,
    });
  } else if (typing_) {
    footer = vbox({
        text("enter search / play - tab queue a link - esc cancel") | dim,
        text("tip: links (https://…) and paths (~/Music/…) play directly") | dim,
    });
  } else {
    const auto lines = wrap_hints(
        {"/ search", "enter play", "e add to queue", "f favorite", "↑↓ jk move", "tab next section",
         "dd remove", "x stop + clear queue", "p pause", "+/- volume", "← → seek 10s", "0-9 jump",
         "< > previous/next", "l loop", "c clear queue", "esc close"},
        inner);
    Elements hint_rows;
    for (const std::string& line : lines) hint_rows.push_back(text(line) | dim);
    // A message takes the first line's place, so the screen doesn't jump.
    if (!message_.empty()) hint_rows.front() = text(fit(message_, inner)) | color(accent);
    footer = vbox(std::move(hint_rows));
  }
  // Always visible, so nobody gives up on a song that's still starting.
  footer = vbox({footer, text("note: YouTube songs can take up to 6 seconds to start") | dim});

  const int volume = static_cast<int>(state.connected ? state.volume : player_.volume());
  Element content = vbox({
      hbox({text("Music") | bold, filler(),
            text(state.loop() == LoopMode::Track   ? "loop track - "
                 : state.loop() == LoopMode::Queue ? "loop queue - "
                                                   : "") |
                color(accent),
            text("vol " + std::to_string(volume) + "%") | dim}),
      separator(),
      text(""),
      vbox(std::move(now)),
      text(""),
      separator(),
      text(""),
      box,
      text(""),
      separator(),
      text(""),
      vbox(std::move(rows)) | vscroll_indicator | yframe | flex,
      text(""),
      separator(),
      footer,
  });
  return padded_box(std::move(content), width);
}

}  // namespace potter::ui
