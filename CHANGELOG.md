# Changelog

All notable changes to potter are listed here.
Versions follow [Semantic Versioning](https://semver.org): `MAJOR.MINOR.PATCH`.

## [Unreleased]

## [0.9.1] - 2026-11-29

### Fixed
- A YouTube queue no longer burns through every track when YouTube blocks yt-dlp (#13, #14, thanks @catrobe). One track that can't play, like a deleted video in a playlist, is still skipped, but after 2 tracks in a row fail potter stops and keeps the queue. `enter` on a track tries again.
- When a track can't play, potter now says why instead of mpv's "loading failed": YouTube blocking yt-dlp ("not a bot" check or HTTP 429), a private, age-restricted or unavailable video, or no internet. Tracks that couldn't play are marked with the reason in the queue until they're tried again.

### Added
- A `youtube_login` setting under `[music]` (#14): `youtube_login = "firefox"`, or `"firefox:<profile folder>"` for a Firefox-based browser like Zen, lets yt-dlp use that browser's YouTube login when YouTube keeps blocking it. Profile folders with spaces work, and `~` is expanded. The README has a troubleshooting entry for it.

### Changed
- The music screen's `x` hint now says it also clears the queue.

## [0.9.0] - 2026-11-27

### Added
- Task priorities (#6): none, low, medium or high. `i` steps the selected task's priority up and `I` steps it down. A colored `●` before the title shows it: red for high, yellow for medium, blue for low, from the terminal's palette. Priorities are saved in `tasks.toml` as `priority = "high"`. Older files load fine, with no priorities set.
- `o` in the task panel sorts the list by priority (higher first, subtasks within their parent, your own order within a level) and back. The choice is saved as `sort_by_priority` in `config.toml`. While sorted, `J`/`K` move a task among the tasks with the same priority.
- A priority board (`E`, #6): open tasks in four boxes, high, medium, low and no priority. `j`/`k` move, `tab` jumps to the next box, `i`/`I` change the priority, `x` marks done and `enter` makes a task active.
- A "Task priorities" setting (on by default, `priorities` under `[tasks]`). Off hides the dots, keys and board, and keeps the priorities saved.

### Changed
- Key hints and status lines separate items with ` - ` instead of ` · `.

## [0.8.1] - 2026-11-13

### Fixed
- Closing the terminal window no longer loses the last changes (#11, thanks @tuna4ll). potter now saves and cleans up on SIGHUP the same way it does when you quit: the volume, the last seconds of focus time, the sound mix and resume points are kept, and mpv's socket files are removed.

## [0.8.0] - 2026-11-06

### Added
- A queue (#10): `e` in the music screen adds the selected search result or favorite to the queue, and `tab` in the search box queues a typed link or path. The queue is listed in the music screen; `enter` plays an entry, `dd` removes it and `c` clears what's up next.
- `<` / `>` go to the previous / next track, in the music screen and on the timer screen.
- Looping (#10): `l` in the music screen cycles loop off → this track → the whole queue. The header shows the loop mode.
- YouTube playlist links (#10): a playlist link fills the queue with its tracks, and a link to a video in a playlist (`watch?v=…&list=…`) plays the playlist starting at that video.
- The music screen shows the track's place in the queue next to the time (`1:02 / 3:00 · 3/12`).

### Changed
- Playing a track while a queue exists replaces only the current track; the tracks up next stay queued.
- The music screen's key hints fill each line before wrapping, so they take fewer lines in a wide window, and they now list `↑↓`/`jk` to move through the list.

## [0.7.3] - 2026-10-31

### Changed
- YouTube songs start sooner: always about 6 seconds instead of 5 to 8. potter now checks every quarter second whether YouTube accepts the new audio link, instead of mpv's retry, which waits 1 second and then 3 more. Needs `curl`; without it the old retry still works.
- The note on the music screen now says YouTube songs can take up to 6 seconds to start (was 7).

## [0.7.2] - 2026-10-26

### Fixed
- YouTube failing with "couldn't play this: no audio or video data played". YouTube now refuses (HTTP 403) an audio link used the moment yt-dlp creates it, and accepts it a few seconds later; potter's mpv now retries, so starting a YouTube track takes a few seconds longer. Also retries when the connection drops.
- A note at the bottom of the music screen: YouTube songs can take up to 7 seconds to start.

## [0.7.1] - 2026-10-26

### Added
- `B` on the timer screen pauses and resumes the background sounds, without touching the music ([#4](https://github.com/ZehraDuymaz/potter/issues/4)). `p` does the same inside the sounds screen.

## [0.7.0] - 2026-10-21

### Added
- Sounds screen (`b`): background sounds like in Blanket — rain, storm, wind, waves, stream, birds, summer night, fireplace, coffee shop, city, train, boat, and white, pink and brown noise. Mix several, each with its own volume; they play alongside music.
- Recordings are downloaded on first use into `~/.local/share/potter/sounds` (credits in `SOUNDS.md`); noises are generated by mpv and need no download.
- Your own audio files in `~/.local/share/potter/sounds` show up as sounds too.
- Each sound's volume and the last mix are remembered in `~/.local/share/potter/sounds.toml`; `r` in the sounds screen brings the mix back.
- The timer screen shows which sounds are on.

### Changed
- The "Pause music during breaks" setting is now "Pause audio during breaks" and pauses sounds too.
- Tighter spacing on the timer screen: one blank line between the progress bar, the dots, the task, the music, the sounds and the key hints.

## [0.6.0] - 2026-10-20

### Added
- Seeking in music: `←`/`→` jump 10 seconds back/forward, `0`–`9` jump to 0%–90% of the track, on the timer screen and in the music screen ([#3](https://github.com/ZehraDuymaz/potter/issues/3)).
- potter remembers where you left off in each track (saved to `~/.local/share/potter/positions.toml`). Playing it again offers `press r to resume` in the music screen. YouTube links count as the same track whatever their form (`youtu.be/…`, `youtube.com/watch?v=…`).
- A progress bar and the track length under the music line on the timer screen.

### Changed
- YouTube loads faster (about 2 s instead of 4) and jumping in long videos is near-instant (it took 1-5 s): mpv now downloads in 1 MiB pieces, which YouTube doesn't slow down. Needs ffmpeg 7.1 or newer; older versions keep the old speed.
- mpv's buffer is capped at 8 MiB ahead and 4 MiB behind (mpv's default is 150 MiB), so the faster downloads don't cost RAM.
- A jump pressed while a link is still loading is made once it has loaded, instead of being ignored.
- The music play/pause icon now works like a button: ⏸ while playing, ▶ while paused.

### Fixed
- macOS: a broken config or data file could crash potter when it was built against Homebrew's toml++. potter now always compiles toml++ in on macOS.

## [0.5.4] - 2026-10-16

### Added
- Homebrew formula (macOS and Linux) in the tap `zehraduymaz/tap`: `brew install zehraduymaz/tap/potter`.
- AUR packages, ready to submit: `packaging/aur/potter` (builds from source) and `packaging/aur/potter-bin` (static release binary).
- Desktop notifications on macOS (through `osascript`, since there's no `notify-send`).
- CI builds and tests on macOS too.
- `RELEASING.md` (release checklist) and `packaging/update-packages.sh`, which points the AUR and Homebrew packages at a new release.

## [0.5.3] - 2026-10-15

### Fixed
- Music failing with "couldn't play this: no audio or video data played" when your mpv config turns audio off (e.g. `no-audio` for a video wallpaper).

### Changed
- potter's mpv no longer reads `~/.config/mpv`; it uses `~/.config/potter/mpv` instead. To keep using your mpv settings in potter, put `include=~/.config/mpv/mpv.conf` in `~/.config/potter/mpv/mpv.conf`. `mpv_args` in config.toml works as before.
- README: the music troubleshooting section now describes potter's own mpv config folder.

## [0.5.2] - 2026-10-15

### Changed
- Release binaries are now fully static (built with musl in Alpine Linux), so they run on any 64-bit Linux distro, old or new — before, they needed a recent glibc.
- Releases now include an ARM64 (aarch64) build next to x86_64.
- Release files have fixed names (`potter-linux-x86_64.tar.gz`, `potter-linux-aarch64.tar.gz`), so `releases/latest/download/...` always points at the newest version; the README has a one-line install.
- CI also builds the static binary on x86_64 and ARM64 on every push.

### Added
- `packaging/build-static.sh`: the static build, runnable locally with Docker.
- README: troubleshooting for mpv configs and outdated yt-dlp.

## [0.5.1] - 2026-10-14

### Added
- Remove a task's time from the history: select it in the history's Tasks tab and press `dd` (asks first). Its time also comes off those days' totals, and days left empty are dropped — handy for cleaning up test runs.

### Changed
- The selected row in the history's Tasks tab is now highlighted.

## [0.5.0] - 2026-10-14

### Added
- History remembers which task each focus minute went to, with the task's title, so time stays visible after a task is finished, renamed or deleted. Focus without an active task is listed as "no task".
- History screen: `←`/`→` selects a day in the chart and shows its per-task breakdown.
- History screen: a "Tasks" tab (`tab`) with focus totals per task for the last 7 days, 30 days or all time (`r`).

### Changed
- The history screen closes with `esc` or `q` (other keys now navigate it).
- History screen layout matches the music screen (wider, padded).

## [0.4.0] - 2026-10-13

### Added
- Music screen (`m`): search YouTube (top results, pick one), paste a link, or play a local file/folder — all from one box.
- Playback through mpv in the background, controlled over its IPC socket; YouTube via yt-dlp.
- Now-playing line under the timer; `p` play/pause and `+`/`-` volume from anywhere (volume is remembered).
- Favorites (`f`), saved to `~/.local/share/potter/favorites.toml`.
- "Pause music during breaks" setting (on by default); music resumes when focus starts.
- Clear instructions when mpv or yt-dlp isn't installed.
- New dependency: nlohmann/json (system package, or downloaded by CMake).

### Changed
- Music stops when potter quits; Ctrl-C quits cleanly as before.
- Key hints under the timer now mention music; "s settings" moved to the first line.
- Source code reorganized into `src/core` (pure logic), `src/system` (OS and other programs) and `src/ui`.

## [0.3.0] - 2026-10-13

### Added
- Daily focus goal in minutes (default 1h 40m), set in the settings screen.
- Today's progress and streak under the timer, and a notification when the goal is reached.
- Streaks: consecutive days that met their goal; today doesn't break a streak while in progress.
- "New day starts at" setting (default 04:00), so late-night focus counts for the day before.
- History view (`h`): vertical bar chart of the last 14 days with goal line, current/best streak and totals.
- Focus history saved to `~/.local/share/potter/history.toml`.

### Changed
- The "N today" session count under the timer is replaced by today's focus time toward the goal.

## [0.2.1] - 2026-10-12

### Fixed
- The typing cursor jumped up to the task list when the text field was empty.
- The typing cursor appeared at the far end of an empty text field instead of the start.
- Long task titles were cut off; they now wrap onto more lines (also under the timer).

## [0.2.0] - 2026-10-12

### Added
- Task panel next to the timer (`t` to show/hide): add, rename, complete, reorder and delete tasks.
- One level of subtasks.
- Active task (`enter`): focus time is credited to it as it happens; subtask time rolls up into the parent.
- Tasks saved to `~/.local/share/potter/tasks.toml`.

### Changed
- Ctrl-C now quits cleanly and saves, like `q`.
- The key hints under the timer are split over two lines.

## [0.1.0] - 2026-10-11

### Added
- `potter --version` and `potter --help`.
- GitHub Actions: CI builds and tests every push; tagged versions are released automatically.
- Pomodoro timer with focus, short break and long break phases.
- Big countdown, progress bar and session dots.
- In-app settings screen, saved to `~/.config/potter/config.toml`.
- Desktop notifications (`notify-send`) and terminal bell.
- Terminal-palette or custom hex colors; transparent background.
