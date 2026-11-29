// Unit tests for the pure music logic: input handling, yt-dlp output, mpv
// messages and favorites. Same style as timer_test.cpp.

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

#include "core/music.hpp"

using namespace potter;

static int failures = 0;

#define CHECK(cond)                                                        \
  do {                                                                     \
    if (!(cond)) {                                                         \
      std::printf("%s:%d: CHECK failed: %s\n", __FILE__, __LINE__, #cond); \
      ++failures;                                                          \
    }                                                                      \
  } while (0)

static void classifies_input_like_play() {
  CHECK(classify_input("lofi hip hop") == InputKind::Search);
  CHECK(classify_input("  nujabes feather  ") == InputKind::Search);
  CHECK(classify_input("https://youtu.be/abc") == InputKind::Url);
  CHECK(classify_input("ytdl://ytsearch:lofi") == InputKind::Url);
  CHECK(classify_input("~/Music/song.mp3") == InputKind::File);
  CHECK(classify_input("/srv/music") == InputKind::File);
  CHECK(classify_input("./track.flac") == InputKind::File);
  CHECK(classify_input("ac/dc") == InputKind::Search);  // a band, not a path
}

static void expands_home() {
  setenv("HOME", "/home/test", 1);
  CHECK(expand_home("~/Music") == "/home/test/Music");
  CHECK(expand_home("~") == "/home/test");
  CHECK(expand_home("/etc/~x") == "/etc/~x");
}

static void builds_the_youtube_login_option() {
  setenv("HOME", "/home/test", 1);
  const std::string option = "--ytdl-raw-options-append=cookies-from-browser=";
  CHECK(youtube_login_option("").empty());
  CHECK(youtube_login_option("  ").empty());
  CHECK(youtube_login_option("firefox") == option + "firefox");
  CHECK(youtube_login_option(" Chrome ") == option + "Chrome");
  CHECK(youtube_login_option("chromium+gnomekeyring:Profile 1") ==
        option + "chromium+gnomekeyring:Profile 1");
  // A Zen profile: ~ expanded, the spaces kept (it's one argument).
  CHECK(youtube_login_option("firefox:~/.zen/ab12.Default (release)") ==
        option + "firefox:/home/test/.zen/ab12.Default (release)");
  CHECK(youtube_login_option("firefox:/abs/path") == option + "firefox:/abs/path");
  CHECK(youtube_login_option("zen").empty());  // yt-dlp would fail every track

  CHECK(youtube_login_problem("").empty());
  CHECK(youtube_login_problem("firefox").empty());
  CHECK(youtube_login_problem("Firefox:~/.zen/x").empty());
  CHECK(youtube_login_problem("brave+kwallet").empty());
  CHECK(youtube_login_problem("zen").find("\"zen\"") != std::string::npos);
  CHECK(!youtube_login_problem("~/.zen/x").empty());
}

static void parses_yt_dlp_lines() {
  const std::string sep(1, kSearchFieldSep);
  // Real lines from `yt-dlp --flat-playlist --print <template> ytsearch5:...`.
  auto r = parse_search_line("rFZHOHl-L8A" + sep + "lofi hip hop radio 📚 beats to relax/study to" +
                             sep + "Lofi Girl" + sep + "NA");
  CHECK(r.has_value());
  CHECK(r->id == "rFZHOHl-L8A");
  CHECK(r->title == "lofi hip hop radio 📚 beats to relax/study to");
  CHECK(r->channel == "Lofi Girl");
  CHECK(!r->duration_seconds);  // live stream
  CHECK(r->url() == "https://youtu.be/rFZHOHl-L8A");

  auto song = parse_search_line("x1" + sep + "Nujabes - Feather" + sep + "NA" + sep + "176");
  CHECK(song && song->duration_seconds == 176);
  CHECK(song->channel.empty());  // "NA" means unknown

  CHECK(!parse_search_line(""));
  CHECK(!parse_search_line("only one field"));
  CHECK(!parse_search_line(sep + "no id" + sep + "x" + sep + "1"));
}

static void formats_clock() {
  CHECK(format_clock(0) == "0:00");
  CHECK(format_clock(65.9) == "1:05");
  CHECK(format_clock(3723) == "1:02:03");
  CHECK(format_clock(-5) == "0:00");
}

static void follows_mpv_messages() {
  PlayerState s;
  // Lines captured from a real mpv session, in order.
  const char* lines[] = {
      R"({"request_id":0,"error":"success"})",
      R"({"event":"property-change","id":2,"name":"pause","data":false})",
      R"({"event":"property-change","id":3,"name":"volume","data":70.000000})",
      R"({"event":"start-file","playlist_entry_id":1})",
      R"({"event":"property-change","id":1,"name":"media-title","data":"silence.wav"})",
      R"({"event":"property-change","id":6,"name":"idle-active","data":false})",
      R"({"event":"property-change","id":7,"name":"path","data":"/tmp/silence.wav"})",
      R"({"event":"file-loaded"})",
      R"({"event":"property-change","id":4,"name":"time-pos","data":0.5})",
      R"({"event":"property-change","id":5,"name":"duration","data":3.000000})",
  };
  s.connected = true;
  for (const char* line : lines) apply_mpv_message(s, line);
  CHECK(s.title == "silence.wav");
  CHECK(s.path == "/tmp/silence.wav");
  CHECK(!s.idle);
  CHECK(s.playing());
  CHECK(s.volume == 70);
  CHECK(s.time_pos == 0.5);
  CHECK(s.duration == 3.0);
  CHECK(s.files_loaded == 1);

  apply_mpv_message(s, R"({"event":"property-change","id":2,"name":"pause","data":true})");
  CHECK(s.paused);
  CHECK(!s.playing());
  CHECK(s.has_media());

  // A file that fails to load.
  apply_mpv_message(s, R"({"event":"property-change","id":4,"name":"time-pos"})");
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":2})");
  apply_mpv_message(s, R"({"event":"end-file","reason":"error","playlist_entry_id":2,"file_error":"loading failed"})");
  apply_mpv_message(s, R"({"event":"property-change","id":6,"name":"idle-active","data":true})");
  CHECK(!s.time_pos);
  CHECK(s.idle);
  CHECK(s.error == "couldn't play this: loading failed");
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":3})");
  CHECK(s.error.empty());  // a new file clears the old error

  // A new file forgets the old one's position and length.
  apply_mpv_message(s, R"({"event":"property-change","id":4,"name":"time-pos","data":42.0})");
  apply_mpv_message(s, R"({"event":"property-change","id":5,"name":"duration","data":300.0})");
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":4})");
  CHECK(!s.time_pos);
  CHECK(!s.duration);

  // Garbage and unrelated events are ignored.
  apply_mpv_message(s, "not json at all");
  apply_mpv_message(s, R"({"event":"audio-reconfig"})");
  CHECK(s.idle);
}

static void explains_yt_dlp_errors() {
  // Captured from mpv's log while YouTube was blocking yt-dlp.
  const std::string bot = describe_ytdl_error(
      "ERROR: [youtube] P_tAU3GM9XI: Sign in to confirm you’re not a bot. Use "
      "--cookies-from-browser or --cookies for the authentication.");
  CHECK(bot == kYouTubeBlocking);
  CHECK(describe_ytdl_error("ERROR: [youtube] abc: HTTP Error 429: Too Many Requests") == bot);
  CHECK(describe_ytdl_error("ERROR: [youtube] abc: Sign in to confirm your age. This video may be "
                            "inappropriate for some users.") ==
        "age-restricted video, YouTube wants a sign-in");
  CHECK(describe_ytdl_error("ERROR: [youtube] abc: Private video. Sign in if you've been granted "
                            "access to this video") == "private video");
  CHECK(describe_ytdl_error("ERROR: [youtube] abc: Video unavailable. This video has been removed "
                            "by the uploader") == "video unavailable");
  // "lakes" in a real playlist: it exists, but YouTube won't play it anywhere.
  CHECK(describe_ytdl_error("ERROR: [youtube] eHpeNuue8I8: This video is not available") ==
        "video unavailable");
  // "429" in the video id isn't YouTube blocking.
  CHECK(describe_ytdl_error("ERROR: [youtube] ab429cdEfGh: Video unavailable") ==
        "video unavailable");
  CHECK(
      describe_ytdl_error(
          "ERROR: [generic] a: Unable to download webpage: HTTPSConnection(host='nothing.invalid', "
          "port=443): Failed to resolve 'nothing.invalid' ([Errno -2] Name or service not "
          "known)") == "can't reach the site - check your internet");
  // Not "video unavailable": the video is fine, the format isn't.
  CHECK(describe_ytdl_error("ERROR: [youtube] abc: Requested format is not available. Use "
                            "--list-formats for a list of available formats") ==
        "Requested format is not available");
  CHECK(describe_ytdl_error("ERROR:") == "yt-dlp failed");
  // Long messages are cut, never inside a UTF-8 character.
  const std::string long_reason =
      describe_ytdl_error("ERROR: " + std::string(99, 'a') + "é and more");
  CHECK(long_reason == std::string(99, 'a'));
}

static void gives_up_after_failures_in_a_row() {
  PlayerState s;
  s.connected = true;
  // yt-dlp's reason arrives as a log line before mpv's end-file.
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":2})");
  apply_mpv_message(
      s,
      R"({"event":"log-message","prefix":"ytdl_hook","level":"error","text":"ERROR: [youtube] P_tAU3GM9XI: Sign in to confirm you’re not a bot. Use --cookies-from-browser\n"})");
  apply_mpv_message(
      s,
      R"({"event":"log-message","prefix":"ytdl_hook","level":"error","text":"youtube-dl failed: unexpected error occurred\n"})");
  apply_mpv_message(
      s,
      R"({"event":"log-message","prefix":"stream","level":"error","text":"Failed to open https://www.youtube.com/watch?v=P_tAU3GM9XI.\n"})");
  apply_mpv_message(
      s,
      R"({"event":"end-file","reason":"error","playlist_entry_id":2,"file_error":"loading failed"})");
  CHECK(s.error == std::string("couldn't play this: ") + kYouTubeBlocking);
  CHECK(s.failures_in_a_row == 1);
  CHECK(s.gave_up.empty());  // one bad track is just skipped

  // The next track: its own yt-dlp error, or none.
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":3})");
  CHECK(s.ytdl_error.empty());
  apply_mpv_message(
      s,
      R"({"event":"end-file","reason":"error","playlist_entry_id":3,"file_error":"loading failed"})");
  CHECK(s.error == "couldn't play this: loading failed");
  // YouTube's block is the reason given, not the last track's: it's why
  // the queue stopped, and it's the one that passes if you wait.
  CHECK(s.gave_up == kYouTubeBlocking);
  // The track mpv starts meanwhile doesn't hide why it stopped.
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":4})");
  apply_mpv_message(s, R"({"event":"end-file","reason":"stop","playlist_entry_id":4})");
  CHECK(s.error.empty());
  CHECK(s.gave_up == kYouTubeBlocking);

  // Without a block, the latest reason.
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":7})");
  apply_mpv_message(
      s,
      R"({"event":"end-file","reason":"error","playlist_entry_id":7,"file_error":"unrecognized file format"})");
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":8})");
  apply_mpv_message(
      s,
      R"({"event":"end-file","reason":"error","playlist_entry_id":8,"file_error":"loading failed"})");
  CHECK(s.gave_up == "loading failed");

  // A track that plays resets it all.
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":5})");
  apply_mpv_message(
      s,
      R"({"event":"end-file","reason":"error","playlist_entry_id":5,"file_error":"loading failed"})");
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":6})");
  apply_mpv_message(s, R"({"event":"file-loaded"})");
  CHECK(s.gave_up.empty());
  CHECK(s.failures_in_a_row == 0);
}

static void remembers_tracks_that_failed() {
  PlayerState s;
  s.connected = true;
  // Track 1 plays to the end, track 2 ("lakes") can't play, track 3 plays.
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":1})");
  apply_mpv_message(s, R"({"event":"file-loaded"})");
  apply_mpv_message(s, R"({"event":"end-file","reason":"eof","playlist_entry_id":1})");
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":2})");
  apply_mpv_message(
      s,
      R"({"event":"log-message","prefix":"ytdl_hook","level":"error","text":"ERROR: [youtube] eHpeNuue8I8: This video is not available\n"})");
  apply_mpv_message(
      s,
      R"({"event":"end-file","reason":"error","playlist_entry_id":2,"file_error":"loading failed"})");
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":3})");
  apply_mpv_message(s, R"({"event":"file-loaded"})");
  // While track 3 plays, the screen can still say what was skipped.
  CHECK(s.error.empty());
  CHECK(s.skipped == 2);
  CHECK(s.failed.size() == 1);
  CHECK(s.failed.at(2) == "video unavailable");
  CHECK(s.gave_up.empty());

  // Once track 3 is over, only the queue still marks track 2.
  apply_mpv_message(s, R"({"event":"end-file","reason":"eof","playlist_entry_id":3})");
  CHECK(!s.skipped);
  CHECK(s.failed.contains(2));
  // Trying it again clears the mark (it comes back if it fails again).
  apply_mpv_message(s, R"({"event":"start-file","playlist_entry_id":2})");
  CHECK(!s.failed.contains(2));

  // Without ids (mpv older than 0.33) nothing is marked, rather than everything.
  apply_mpv_message(s, R"({"event":"end-file","reason":"error","file_error":"loading failed"})");
  CHECK(s.failed.empty());
  CHECK(!s.skipped);
}

static void follows_the_queue() {
  PlayerState s;
  CHECK(s.queue.empty());
  CHECK(s.queue_pos == -1);
  CHECK(s.loop() == LoopMode::Off);

  // A YouTube playlist link, as mpv's ytdl hook expands it.
  apply_mpv_message(s, R"({"event":"property-change","id":8,"name":"playlist","data":[)"
                       R"({"filename":"https://www.youtube.com/watch?v=Ivpu1bDkZyU","current":true,"playing":true,"title":"Iowa","id":2},)"
                       R"({"filename":"https://www.youtube.com/watch?v=fa9CzCWp1fE","title":"Life’s Short","id":3},)"
                       R"({"filename":"/home/me/Music/song.mp3","id":4}]})");
  apply_mpv_message(s, R"({"event":"property-change","id":9,"name":"playlist-pos","data":1})");
  CHECK(s.queue.size() == 3);
  CHECK(s.queue[0].title == "Iowa");
  CHECK(s.queue[1].target == "https://www.youtube.com/watch?v=fa9CzCWp1fE");
  CHECK(s.queue[2].title.empty());  // no title: the UI falls back to the path
  CHECK(s.queue[0].id == 2);
  CHECK(s.queue[2].id == 4);
  CHECK(s.queue_pos == 1);

  apply_mpv_message(s, R"({"event":"property-change","id":9,"name":"playlist-pos","data":-1})");
  CHECK(s.queue_pos == -1);
  apply_mpv_message(s, R"({"event":"property-change","id":8,"name":"playlist","data":[]})");
  CHECK(s.queue.empty());

  // Loop properties are "inf", a count, or false.
  apply_mpv_message(s, R"({"event":"property-change","id":10,"name":"loop-file","data":"inf"})");
  CHECK(s.loop() == LoopMode::Track);
  apply_mpv_message(s, R"({"event":"property-change","id":10,"name":"loop-file","data":false})");
  apply_mpv_message(s, R"({"event":"property-change","id":11,"name":"loop-playlist","data":"inf"})");
  CHECK(s.loop() == LoopMode::Queue);
  apply_mpv_message(s, R"({"event":"property-change","id":11,"name":"loop-playlist","data":3})");
  CHECK(s.loop() == LoopMode::Queue);
  apply_mpv_message(s, R"({"event":"property-change","id":11,"name":"loop-playlist","data":false})");
  CHECK(s.loop() == LoopMode::Off);
}

static void manages_favorites() {
  const auto dir = std::filesystem::temp_directory_path() / "potter-music-test";
  std::filesystem::remove_all(dir);
  const auto path = dir / "favorites.toml";

  Favorites f;
  CHECK(f.load(path));  // missing file = empty
  CHECK(f.add("Lofi Girl radio", "https://youtu.be/jfKfPfyJRdk"));
  CHECK(!f.add("again", "https://youtu.be/jfKfPfyJRdk"));  // no duplicates
  CHECK(f.add("", "/home/test/Music/song.mp3"));             // title falls back to target
  CHECK(f.list()[1].title == "/home/test/Music/song.mp3");
  CHECK(f.contains("https://youtu.be/jfKfPfyJRdk"));
  CHECK(f.dirty());
  CHECK(f.save(path));
  CHECK(!f.dirty());

  Favorites loaded;
  CHECK(loaded.load(path));
  CHECK(loaded.list().size() == 2);
  CHECK(loaded.list()[0].title == "Lofi Girl radio");
  CHECK(loaded.remove_target("https://youtu.be/jfKfPfyJRdk"));
  CHECK(!loaded.remove_target("nope"));
  CHECK(loaded.remove(0));
  CHECK(!loaded.remove(0));
  CHECK(loaded.list().empty());

  std::ofstream(path) << "favorite = [";
  std::string error;
  CHECK(!loaded.load(path, &error));
  CHECK(!error.empty());
  std::filesystem::remove_all(dir);
}

static void makes_track_keys() {
  const std::string id = "youtube:jfKfPfyJRdk";
  CHECK(track_key("https://youtu.be/jfKfPfyJRdk") == id);
  CHECK(track_key("https://www.youtube.com/watch?v=jfKfPfyJRdk") == id);
  CHECK(track_key("https://youtube.com/watch?list=PL1&v=jfKfPfyJRdk&t=30") == id);
  CHECK(track_key("http://m.youtube.com/watch?v=jfKfPfyJRdk") == id);
  CHECK(track_key("https://music.youtube.com/watch?v=jfKfPfyJRdk") == id);
  CHECK(track_key("https://www.youtube.com/shorts/jfKfPfyJRdk") == id);
  CHECK(track_key("https://youtu.be/jfKfPfyJRdk?si=abc") == id);
  // Not a video id, or not YouTube: kept as is.
  CHECK(track_key("https://youtu.be/short") == "https://youtu.be/short");
  CHECK(track_key("https://www.youtube.com/playlist?list=PL1") ==
        "https://www.youtube.com/playlist?list=PL1");
  CHECK(track_key("https://soundcloud.com/a/b") == "https://soundcloud.com/a/b");
  CHECK(track_key("/home/test/Music/song.mp3") == "/home/test/Music/song.mp3");
}

static void remembers_positions() {
  const auto dir = std::filesystem::temp_directory_path() / "potter-resume-test";
  std::filesystem::remove_all(dir);
  const auto path = dir / "positions.toml";

  ResumePoints r;
  CHECK(r.load(path));  // missing file = empty
  r.record("https://youtu.be/jfKfPfyJRdk", 151.7, 600);
  CHECK(r.get("https://youtu.be/jfKfPfyJRdk") == 151);
  // The same video under another link.
  CHECK(r.get("https://www.youtube.com/watch?v=jfKfPfyJRdk") == 151);
  CHECK(r.dirty());

  // Near the start or the end: nothing worth resuming, and it's forgotten.
  r.record("https://youtu.be/jfKfPfyJRdk", 590, 600);
  CHECK(!r.get("https://youtu.be/jfKfPfyJRdk"));
  r.record("/music/a.mp3", 10, 600);
  CHECK(!r.get("/music/a.mp3"));
  // Live streams and short tracks aren't remembered.
  r.record("https://youtu.be/AAAAAAAAAAA", 120, std::nullopt);
  CHECK(!r.get("https://youtu.be/AAAAAAAAAAA"));
  r.record("/music/short.mp3", 20, 40);
  CHECK(!r.get("/music/short.mp3"));

  r.record("/music/a.mp3", 100, 600);
  r.record("/music/b.mp3", 200, 600);
  CHECK(r.save(path));
  CHECK(!r.dirty());
  r.record("/music/b.mp3", 200.9, 600);  // same second: nothing new
  CHECK(!r.dirty());

  ResumePoints loaded;
  CHECK(loaded.load(path));
  CHECK(loaded.get("/music/a.mp3") == 100);
  CHECK(loaded.get("/music/b.mp3") == 200);

  // Only the newest entries are kept.
  for (std::size_t i = 0; i < ResumePoints::kMaxEntries + 5; ++i) {
    loaded.record("/music/" + std::to_string(i) + ".mp3", 100, 600);
  }
  CHECK(!loaded.get("/music/a.mp3"));
  CHECK(loaded.get("/music/0.mp3") == std::nullopt);
  CHECK(loaded.get("/music/204.mp3") == 100);

  std::ofstream(path) << "track = [";
  std::string error;
  CHECK(!loaded.load(path, &error));
  CHECK(!error.empty());
  std::filesystem::remove_all(dir);
}

int main() {
  classifies_input_like_play();
  expands_home();
  builds_the_youtube_login_option();
  parses_yt_dlp_lines();
  formats_clock();
  follows_mpv_messages();
  explains_yt_dlp_errors();
  gives_up_after_failures_in_a_row();
  remembers_tracks_that_failed();
  follows_the_queue();
  manages_favorites();
  makes_track_keys();
  remembers_positions();

  if (failures == 0) std::printf("all music tests passed\n");
  return failures == 0 ? 0 : 1;
}
