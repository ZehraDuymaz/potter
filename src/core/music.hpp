#pragma once

#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace potter {

// What the text typed into the music box means, like `play` in a shell:
// a link plays directly, a path plays a local file or folder, anything else
// searches YouTube.
enum class InputKind { Search, Url, File };
InputKind classify_input(std::string_view text);

// "~/Music" -> "/home/me/Music".
std::string expand_home(std::string path);

// The youtube_login setting lets yt-dlp use a browser's YouTube login (its
// cookies): a browser like "firefox", or "firefox:~/.zen/<profile folder>"
// for one built on Firefox. Same as yt-dlp's --cookies-from-browser.
//
// The mpv option for it, or "" when the setting is empty or has a problem.
std::string youtube_login_option(std::string_view browser);
// What's wrong with the setting, or "" when it's fine or empty.
std::string youtube_login_problem(std::string_view browser);

// One YouTube search result, as printed by yt-dlp.
struct SearchResult {
  std::string id;
  std::string title;
  std::string channel;
  std::optional<int> duration_seconds;  // missing for live streams

  std::string url() const { return "https://youtu.be/" + id; }
};

// Separator between fields in yt-dlp's --print output (ASCII "unit
// separator", which never appears in titles).
inline constexpr char kSearchFieldSep = '\x1f';
// The --print template that parse_search_line() understands.
std::string search_print_template();
std::optional<SearchResult> parse_search_line(std::string_view line);

// 65 -> "1:05", 3723 -> "1:02:03".
std::string format_clock(double seconds);

// One entry of mpv's playlist, which is potter's queue.
struct QueueEntry {
  std::string target;  // URL or file, as mpv knows it
  std::string title;   // empty until known (e.g. from a YouTube playlist)
  std::int64_t id = 0;  // mpv's id for the entry, unique while mpv runs
};

// What repeats when a track ends.
enum class LoopMode { Off, Track, Queue };

// After this many tracks fail in a row, potter stops the queue instead of
// trying the rest: one bad track (a deleted video) is skipped, but when
// YouTube is blocking yt-dlp or the internet is down, every try fails the
// same way, and on YouTube each one makes the block last longer.
inline constexpr int kMaxFailuresInARow = 2;

// A short reason, for the screen, from one of yt-dlp's error lines
// ("ERROR: [youtube] abc: Sign in to confirm you're not a bot. ...").
std::string describe_ytdl_error(std::string_view message);
// The reason describe_ytdl_error() gives when YouTube is blocking yt-dlp
// (its "not a bot" check, or HTTP 429). It can pass on its own after a
// while; a YouTube login (youtube_login) gets past it.
inline constexpr const char* kYouTubeBlocking =
    "YouTube is blocking yt-dlp for now (\"not a bot\" check)";

// What mpv is doing, built from the messages on its control socket.
struct PlayerState {
  bool connected = false;  // mpv is running and potter is talking to it
  bool idle = true;        // nothing loaded
  bool paused = false;
  double volume = 0;
  std::optional<double> time_pos;
  std::optional<double> duration;
  std::string title;  // mpv's media-title
  std::string path;   // what was loaded (URL or file)
  std::string error;  // why the last file failed to play, if it did
  // yt-dlp's error for the file loading now, if it gave one. It says more
  // than mpv's "loading failed", e.g. that YouTube wants a sign-in.
  std::string ytdl_error;
  int files_loaded = 0;  // counts mpv's file-loaded events
  int failures_in_a_row = 0;  // files that failed since one last loaded
  // Why they failed: the latest reason, but YouTube's block (kYouTubeBlocking)
  // wins once it's among them, since it's likely why the others failed too.
  std::string failing_because;
  // Set when kMaxFailuresInARow files failed in a row: failing_because at that
  // point. The player then stops the queue (keeping it). Cleared when a file
  // loads, or when you pick something to play.
  std::string gave_up;
  // Queue entries that couldn't play, by id: why. Kept until they're tried
  // again, so the queue can show it.
  std::map<std::int64_t, std::string> failed;
  // The last entry that couldn't play, until the track after it ends, so
  // the screen can say what was skipped and why.
  std::optional<std::int64_t> skipped;
  // mpv's playlist: tracks before the current one were played, tracks after
  // it are up next.
  std::vector<QueueEntry> queue;
  int queue_pos = -1;  // index of the current track, -1 if none
  bool loop_file = false;
  bool loop_playlist = false;

  LoopMode loop() const {
    return loop_file ? LoopMode::Track : loop_playlist ? LoopMode::Queue : LoopMode::Off;
  }

  bool playing() const { return connected && !idle && !paused; }
  bool has_media() const { return connected && !idle; }
};

// Applies one JSON line from mpv's IPC socket to `state`. Lines that aren't
// events potter cares about are ignored.
void apply_mpv_message(PlayerState& state, std::string_view line);

struct Favorite {
  std::string title;
  std::string target;  // URL or file path
};

// Saved tracks and streams. Pure logic, no UI.
class Favorites {
 public:
  // Returns false if the target is already a favorite.
  bool add(std::string title, std::string target);
  bool remove(std::size_t index);
  bool remove_target(const std::string& target);
  bool contains(const std::string& target) const;
  const std::vector<Favorite>& list() const { return items_; }

  bool dirty() const { return dirty_; }
  // A missing file is an empty list, not an error.
  bool load(const std::filesystem::path& path, std::string* error = nullptr);
  bool save(const std::filesystem::path& path, std::string* error = nullptr);

 private:
  std::vector<Favorite> items_;
  bool dirty_ = false;
};

// $XDG_DATA_HOME/potter/favorites.toml, or ~/.local/share/potter/favorites.toml.
std::filesystem::path favorites_path();

// The same track under one name: YouTube links by video id (so youtu.be/x and
// youtube.com/watch?v=x match), anything else as given.
std::string track_key(std::string_view target);

// Where you left off in each track, so it can be resumed later. Pure logic,
// no UI. Newest first, at most kMaxEntries.
class ResumePoints {
 public:
  static constexpr std::size_t kMaxEntries = 200;
  // The start and end of a track don't count as "left off".
  static constexpr double kMargin = 15;

  // Notes the position of a playing track. Positions near the start or end
  // forget the track; live streams (no duration) and short tracks are ignored.
  void record(const std::string& target, double position, std::optional<double> duration);
  // Whole seconds into the track, if there's a position worth resuming.
  std::optional<int> get(const std::string& target) const;

  bool dirty() const { return dirty_; }
  // A missing file is an empty list, not an error.
  bool load(const std::filesystem::path& path, std::string* error = nullptr);
  bool save(const std::filesystem::path& path, std::string* error = nullptr);

 private:
  struct Entry {
    std::string key;
    int seconds;
  };
  std::vector<Entry> entries_;
  bool dirty_ = false;
};

// $XDG_DATA_HOME/potter/positions.toml, or ~/.local/share/potter/positions.toml.
std::filesystem::path resume_points_path();

// The config folder potter's mpv uses instead of ~/.config/mpv:
// $XDG_CONFIG_HOME/potter/mpv, or ~/.config/potter/mpv.
std::filesystem::path mpv_config_dir();

}  // namespace potter
