# potter 🤓

A lightweight Pomodoro timer for the terminal.

potter takes the good parts of browser Pomodoro apps (focus cycles, tasks, streaks, ambient music) and puts them in a single terminal app that's much lighter than a browser tab.

> Status: **v0.9**: timer, settings, tasks with priorities, daily goal, streaks, music and per-task history work.

---

<img width="1080" height="608" alt="pdemo" src="https://github.com/user-attachments/assets/4ab57e1b-470b-4d72-ae1f-28b340d274c1" />

---

## Install

### macOS (or Linux) with Homebrew

```sh
brew install zehraduymaz/tap/potter
brew install mpv yt-dlp   # optional, for music
```

Update with `brew upgrade potter`. On macOS, notifications use the system's own (no `notify-send` needed).

### Arch Linux (AUR)

Coming soon as `potter` (builds from source) and `potter-bin` (the static release binary) — AUR sign-ups are closed for now.

### Any Linux: download a release

The release binaries are **fully static**: one file that runs on any 64-bit Linux distro — Arch, Debian, Ubuntu, Fedora, openSUSE, old or new — for both **x86_64** and **ARM64** (e.g. Raspberry Pi), with nothing else to install.

```sh
# downloads the newest release for your CPU (x86_64 or aarch64)
curl -L "https://github.com/ZehraDuymaz/potter/releases/latest/download/potter-linux-$(uname -m).tar.gz" | tar -xz
install -Dm755 "potter-linux-$(uname -m)/potter" ~/.local/bin/potter
potter --version
```

Make sure `~/.local/bin` is on your `PATH`. To update, run the same commands again. Music still needs `mpv` (and `yt-dlp` for YouTube) from your distro's packages.

You can also download the files by hand from the [Releases page](https://github.com/ZehraDuymaz/potter/releases); each one comes with a `.sha256` checksum.

### Windows (WSL)

potter doesn't run natively on Windows yet, but it works in [WSL](https://learn.microsoft.com/windows/wsl/install) (Windows Subsystem for Linux). Open your WSL terminal (e.g. Ubuntu) and run the "Any Linux" install commands above. For music, install `mpv` and `yt-dlp` inside WSL; sound works out of the box on Windows 11.

### From source

See [Build from source](#build-from-source) below.

## Features

### Timer

- Focus, short break and long break phases. The defaults are 25, 5 and 15 minutes, with a long break after every 4 focus sessions.
- A big centered countdown, a phase label, a session counter (e.g. `● ● ○ ○`) and a progress bar.
- Start, pause, reset and skip-phase controls.
- Desktop notifications (`notify-send`, or the system's own on macOS) and a terminal bell when a phase ends.

### Tasks

- A to-do list beside the timer that you can add to, rename, complete, reorder and delete.
- One level of subtasks.
- Marking one task as the **active** task (`▶`), so focus time is credited to it as it happens. Pauses, resets, skips and breaks don't count.
- Per-task time tracking, with subtasks' time rolled up into their parent.
- **Priorities:** `i` steps a task up through none → low → medium → high (`I` goes down), shown as a colored `●` before the title: red for high, yellow for medium, blue for low. The colors come from your terminal's palette, so they follow its theme.
- `o` sorts the list by priority (higher first, subtasks within their parent) and back to your own order. While sorted, `J`/`K` move a task within its priority.
- A **priority board** (`E`): your open tasks in four boxes, high, medium, low and no priority. Change priorities, finish tasks or pick the active one right there.
- Don't want priorities? Turn them off in settings: the dots, keys and board go away, and your priorities stay saved for when you turn them back on.
- Tasks are saved to `~/.local/share/potter/tasks.toml`, at least every 30 seconds while the timer runs and whenever you change something.

### Goals, streaks and history

- A daily focus goal in minutes (default 1h 40m, i.e. 4 × 25 min). Every focused minute counts, with or without an active task.
- Today's progress and your streak under the timer: `45m / 1h 40m today - 🔥 5`, plus a notification when you reach the goal.
- A streak counts consecutive days that met their goal. Today doesn't break it while it's still in progress.
- A new day starts at 4 AM by default (adjustable), so late-night focus counts for the day before.
- A history screen (`h`): a vertical bar chart of the last 14 days with the goal line, current and best streak, and totals.
- Your history remembers **which task** your focus went to, even after you finish, rename or delete the task. `←`/`→` picks a day in the chart and shows where that day's focus went, task by task (plus "no task" time).
- A second tab (`tab`) shows focus totals per task for the last 7 days, 30 days or all time (`r` to switch), with each task's status: active, open, done or deleted. Select a task and press `dd` to remove its time from your history, which is handy for test runs.
- History is saved to `~/.local/share/potter/history.toml`.

### Music

- A music screen (`m`) with one box for everything: type words to **search YouTube** (top 5 results, pick one with enter), paste a **link** to play it, or type a **file or folder path** (`~/Music/...`) to play local music.
- Playback runs through `mpv` in the background (audio only), controlled by potter. YouTube needs `yt-dlp`.
- Now playing under the timer: the title, `⏸ 1:23 / 4:05` and a progress bar.
- Play/pause with `p` and volume with `+`/`-` from anywhere; the volume is remembered.
- `←`/`→` jump back/forward 10 seconds, and `0`–`9` jump to 0%–90% of the track, like on YouTube. Works on the timer screen and in the music screen.
- **Resume:** potter remembers where you left off in each track (YouTube, links, files and favorites). Play it again and the music screen offers `you left off at 2:31 - press r to resume`. The first and last 15 seconds don't count, and live streams aren't remembered. Positions are saved to `~/.local/share/potter/positions.toml` (the newest 200 tracks).
- **Favorites:** press `f` while something plays to save it; replay it from the music screen. Saved to `~/.local/share/potter/favorites.toml`.
- **Queue:** press `e` on a search result or favorite to play it after the current track (or `tab` instead of `enter` to queue a link or path you typed). The queue shows in the music screen: `enter` plays an entry, `dd` removes it, `c` clears what's up next. Playing something with `enter` while a queue exists replaces just the current track; the rest of the queue stays.
- `<` / `>` go to the previous / next track, in the music screen and on the timer screen.
- **Loop:** `l` cycles through loop off → loop this track → loop the queue. Kept until you quit potter.
- **YouTube playlists:** paste a playlist link and all of its tracks go into the queue. A link to a video inside a playlist (`watch?v=…&list=…`) plays the whole playlist, starting at that video.
- Music pauses during breaks and resumes when focus starts (a setting, on by default). Pausing or playing by hand always wins.
- Music stops when you quit potter.
- potter's mpv doesn't read your own mpv config (`~/.config/mpv`), so settings meant for videos can't break music. To configure it, write an `mpv.conf` in `~/.config/potter/mpv/` (same format as mpv's). Add `include=~/.config/mpv/mpv.conf` there to reuse your own config.

### Sounds

- A sounds screen (`b`) with background sounds like in [Blanket](https://github.com/rafaelmardojai/blanket): rain, storm, wind, waves, stream, birds, summer night, fireplace, coffee shop, city, train and boat, plus white, pink and brown noise.
- Mix as many as you like, each with its own volume (`←`/`→`). They play next to your music.
- Recordings are downloaded the first time you turn them on (0.1–4.8 MB each, into `~/.local/share/potter/sounds`); after that they work offline. The noises are generated live, so they need no download.
- Your own sounds: put audio files (`.ogg`, `.mp3`, `.flac`, …) in `~/.local/share/potter/sounds` and they show up under "Your sounds".
- potter remembers each sound's volume and your last mix: `r` in the sounds screen brings it back. Sounds start silent when potter opens.
- Sounds pause during breaks along with the music (the "Pause audio during breaks" setting).
- `B` pauses and resumes just the sounds from the timer screen; the music keeps playing (and `p` still pauses only the music).
- Credits for the recordings: [SOUNDS.md](SOUNDS.md).

### Settings and look

- A settings screen (`s`) inside the app for:
  - focus, short break and long break lengths
  - how many sessions come before a long break
  - the daily focus goal and the hour a new day starts
  - auto-starting breaks and focus sessions
  - desktop notifications and the terminal bell
  - pausing music and sounds during breaks
  - task priorities on/off
  - the color scheme: terminal palette (default) or custom hex colors
- Settings are saved to `~/.config/potter/config.toml`, and you can edit that file by hand too.
- The background is transparent: potter never paints one.

## Keybindings

| Key | Action |
| --- | --- |
| `space` | Start / pause |
| `r` | Reset current phase |
| `n` | Skip to next phase |
| `s` | Open settings |
| `t` | Show / hide the task panel |
| `h` | History: days, task totals, streaks |
| `E` | Priority board |
| `m` | Music screen |
| `p` | Play / pause music |
| `<` / `>` | Music: previous / next track in the queue |
| `+` / `-` | Music volume |
| `←` / `→` | Music: back / forward 10 seconds |
| `0`–`9` | Music: jump to 0%–90% |
| `b` | Sounds screen: rain, waves, brown noise… |
| `B` | Pause / resume sounds (music keeps playing) |
| `?` | Help |
| `q` | Quit |

In the task panel: `↑↓`/`jk` move, `a` add, `A` add subtask, `e` rename, `x` done, `enter` make active, `dd` delete, `J`/`K` move down/up, `i`/`I` priority up/down, `o` sort by priority or your own order.

In the priority board: `↑↓`/`jk` move, `tab` next box, `i`/`I` priority up/down, `x` done, `enter` make active, `esc` close.

In the history screen: `←`/`→` pick a day, `tab` switch between days and task totals, `r` change the totals' range, `j`/`k` move, `dd` remove a task's time from the history, `esc` close.

In the music screen: `/` search or paste a link/path (`enter` plays it, `tab` queues it), `↑↓`/`jk` move, `tab` next section, `enter` play, `e` add to queue, `<`/`>` previous/next, `l` loop off/track/queue, `c` clear the queue, `p` pause, `+`/`-` volume, `←`/`→` seek 10s, `0`–`9` jump, `r` resume where you left off, `f` add/remove favorite, `x` stop, `dd` remove a queue entry or favorite, `esc` close.

In the sounds screen: `↑↓`/`jk` move, `enter` turn a sound on/off, `←`/`→` volume, `p` pause/resume all sounds, `r` bring back your last mix, `x` all off, `esc` close.

In settings: `↑↓`/`jk` move, `←→`/`hl` change (`H`/`L` ±5), `enter` toggle or edit a color, `esc` save and close.

## Why Potter 
I use CachyOS + Hyprland + Noctalia Setup and I have a nice ytplay command where I can basically search in YouTube and play things using yt-dlp and mpv. And I think it is one of the most amazing things in my computer. Definitely not exaggerating. Moreover, I split my terminal and open cava and it is an amazing pleasure. And I also love using blanket and termdown and also a nice todos thingy. So, I thought what if we can combine these all to a single terminal app. 

## Goals

- **Light.** potter is a small native program that barely touches your CPU and uses only a few MB of memory. Music plays through mpv, which needs more while it's playing, but the whole thing still stays far lighter than a browser tab.
- **Fits into a riced environment.** The background stays transparent, so your terminal's opacity and blur show through. Colors come from the terminal palette by default, so pywal or matugen themes (Noctalia, for example) apply automatically.
- **Keyboard-first.** Every action has a key, and the mouse is optional.
- **Local only.** No accounts and no network, except for music you choose to play and each sound recording, which is downloaded once the first time you turn it on.
- **Accurate time.** The countdown is based on end times measured with `CLOCK_BOOTTIME`, not on counting ticks, so it doesn't drift and keeps counting while the laptop sleeps.

## Troubleshooting

### Music doesn't play (or plays silently)

potter's mpv doesn't read your own mpv config (`~/.config/mpv`), only `~/.config/potter/mpv/`, so your video settings can't get in the way. If you added `include=~/.config/mpv/mpv.conf` there, try removing it first.

**Common culprits in an mpv.conf:**

| Setting | What happens in potter |
| --- | --- |
| `mute=yes` | everything plays, but silently |
| `ytdl=no` | YouTube links and search results don't play |
| `script-opts=ytdl_hook-ytdl_path=youtube-dl` | YouTube fails if it points to the old `youtube-dl` — point it to `yt-dlp` or remove it |
| `audio-device=...` | no sound if that device isn't connected |

`no-audio` can't break it: potter always turns audio back on.

**Check mpv itself.** If this doesn't play in a normal terminal either, the problem is mpv or yt-dlp, not potter:

```sh
mpv --no-config --no-video "https://www.youtube.com/watch?v=JCKBaJDRMw4"
```

Extra mpv options go in `~/.config/potter/config.toml`, e.g. `mpv_args = "--audio-device=auto"` under `[music]`. Run `mpv --audio-device=help` to list your devices.

### YouTube says "couldn't play this: no audio or video data played"

YouTube sometimes refuses the audio link yt-dlp hands to mpv (HTTP error 403). potter retries for a few seconds, which fixes the usual case. If it still fails, update yt-dlp (below): YouTube changes often and yt-dlp catches up quickly. To see mpv's real error, run it yourself:

```sh
mpv --no-video "https://www.youtube.com/watch?v=dQw4w9WgXcQ"
```

### Music stops with "YouTube is blocking yt-dlp for now"

Sometimes YouTube answers yt-dlp with "Sign in to confirm you're not a bot" (or HTTP 429) instead of the video. YouTube decides this for your whole connection (IP address), and it can last anywhere from a few minutes to hours; asking for a lot in a short time makes it more likely. Every track then fails to load, so potter stops the queue after 2 tracks in a row fail (the queue stays): trying the rest would fail the same way and make the block worse. A single bad track, like a deleted video in a playlist, is just skipped.

- **Wait a while**, then press `enter` on a track in the queue. Sometimes the block passes on its own, but not always soon.
- **If it doesn't pass**, do what yt-dlp itself suggests: let it use the YouTube login of a browser you're signed in with (yt-dlp has no YouTube sign-in of its own). Add this under `[music]` in `~/.config/potter/config.toml` with your browser (`firefox`, `chrome`, `chromium`, `brave`, `edge`, `opera`, `vivaldi`), then restart potter:

  ```toml
  youtube_login = "firefox"
  ```

  For a browser built on Firefox that yt-dlp doesn't know by name, like Zen, give `firefox` and the browser's profile folder (the one with `cookies.sqlite` in it):

  ```toml
  youtube_login = "firefox:~/.zen/abcd1234.Default (release)"
  ```

  If tracks then fail with "Requested format is not available", update yt-dlp (below): with a login it needs a newer one.

  If your `mpv_args` has `--ytdl-raw-options=...`, change it to `--ytdl-raw-options-append=...` (one per option): the plain one replaces all of yt-dlp's options, the login included.

  yt-dlp then makes its requests as your account, so keep it for music, not for downloading in bulk. YouTube can flag accounts that ask for a lot, so a second account is the safe choice. See yt-dlp's [FAQ on cookies](https://github.com/yt-dlp/yt-dlp/wiki/FAQ#how-do-i-pass-cookies-to-yt-dlp).

`x` in the music screen stops the music and clears the whole queue; `c` clears just what's up next.

### YouTube search shows "search failed"

YouTube changes often, and an old `yt-dlp` stops working. Update it (`sudo pacman -Syu yt-dlp`, `brew upgrade yt-dlp`, or `yt-dlp -U` if you installed it yourself).

## Build from source

### Requirements

- Linux or macOS
- A C++20 compiler (GCC 11+ or Clang 14+) and CMake 3.20+
- Internet access for the first build (CMake downloads FTXUI, and toml++ / nlohmann-json if they aren't installed)
- Optional: `notify-send` (libnotify) for desktop notifications
- Optional: `mpv` for music and sounds, plus `yt-dlp` for YouTube and `curl` to download sounds

On Arch / CachyOS:

```sh
sudo pacman -S --needed base-devel cmake libnotify tomlplusplus nlohmann-json mpv yt-dlp
```

On Debian / Ubuntu:

```sh
sudo apt install build-essential cmake libnotify-bin mpv yt-dlp
```

### Build and run

```sh
git clone https://github.com/ZehraDuymaz/potter.git
cd potter
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/potter

# run the tests
ctest --test-dir build

# install to ~/.local/bin
cmake --install build --prefix ~/.local
```

The first configure downloads FTXUI (and toml++ if it isn't installed), so it needs internet once.

Built with the help of Claude Code. I designed the features, tested and released it, and I'm learning C++ through it.

## Tech choices

- **Language: C++20**, with [FTXUI](https://github.com/ArthurSonzogni/FTXUI) for the UI (components, layouts, mouse support).
  - CMake downloads FTXUI automatically at build time (`FetchContent`), so nothing needs to be installed by hand.
- **Build:** CMake (3.20+) with GCC or Clang.
- **Config:** TOML at `~/.config/potter/config.toml`, read with [toml++](https://github.com/marzer/tomlplusplus) (in the Arch `extra` repo, or fetched by CMake).
- **Data:** tasks, focus history and favorites in `~/.local/share/potter/` (following XDG).
- **Notifications:** `notify-send`. **Music and sounds:** `mpv` (controlled over its JSON IPC socket, parsed with [nlohmann/json](https://github.com/nlohmann/json)) + `yt-dlp`; sounds are downloaded with `curl`. All optional at runtime: potter tells you what to install.
- **Style:** modern C++ with RAII, no raw `new`/`delete`, and `std::chrono` for all time math.

## Project layout

```
potter/
├── CMakeLists.txt
├── README.md
├── CHANGELOG.md
├── src/
│   ├── main.cpp               # start-up, screen + main loop
│   ├── app.hpp/.cpp           # glue: app state, key handling, connects everything
│   ├── core/                  # pure logic, no UI, unit-tested
│   │   ├── timer.hpp/.cpp     # Pomodoro phases + focus meter
│   │   ├── clock.hpp          # a clock that keeps counting during sleep
│   │   ├── tasks.hpp/.cpp     # task list + tasks.toml
│   │   ├── history.hpp/.cpp   # focus per day, daily goal, streaks
│   │   ├── music.hpp/.cpp     # input types, yt-dlp + mpv parsing, favorites
│   │   ├── sounds.hpp/.cpp    # the sound list, volumes and last mix
│   │   ├── config.hpp/.cpp    # load/save config.toml
│   │   └── storage.hpp/.cpp   # XDG paths + safe file writes
│   ├── system/                # talks to the OS and other programs
│   │   ├── process.hpp/.cpp   # starting programs without a shell
│   │   ├── notify.hpp/.cpp    # desktop notifications (notify-send)
│   │   ├── player.hpp/.cpp    # mpv in the background, over its IPC socket
│   │   ├── search.hpp/.cpp    # YouTube search with yt-dlp, in the background
│   │   └── sounds.hpp/.cpp    # background sounds: downloads + one looping mpv each
│   └── ui/                    # everything drawn on screen (FTXUI)
│       ├── views.hpp
│       ├── timer_view.cpp     # timer + help screens
│       ├── task_view.cpp      # task panel
│       ├── priority_view.cpp  # priority board
│       ├── history_view.cpp   # history bar chart
│       ├── music_view.cpp     # music screen
│       ├── sounds_view.cpp    # sounds screen
│       └── settings_view.cpp  # settings screen
├── tests/                     # one test program per core module
│   ├── timer_test.cpp
│   ├── tasks_test.cpp
│   ├── history_test.cpp
│   ├── music_test.cpp
│   ├── sounds_test.cpp
│   ├── config_test.cpp
│   └── storage_test.cpp
├── sounds/                    # the sound recordings, downloaded by potter on first use
├── packaging/
│   ├── build-static.sh        # fully static Linux build (Alpine/musl, run via Docker)
│   ├── update-packages.sh     # points the AUR files at a new release
│   ├── update-formula.sh      # points the Homebrew formula at a release
│   └── aur/                   # PKGBUILDs: potter (from source), potter-bin
├── CONTRIBUTING.md            # how to build, test and send a pull request
├── RELEASING.md               # release checklist
└── SOUNDS.md                  # credits and licenses for the sounds
```

Everything in `core/` is free of UI and system code, so the logic can be tested on its own. Includes are written from `src/`, e.g. `#include "core/timer.hpp"`.

## Roadmap

- Waybar or Noctalia bar integration, via a `potter status` command that prints the remaining time as JSON.
- Control from scripts or keybinds (`potter toggle`, `potter skip`) through a small local socket.
- A compact mode for a tiny floating terminal window (Hyprland float rule), which works like picture-in-picture.

## Contributing

Bug reports, ideas and pull requests are welcome. See [CONTRIBUTING.md](CONTRIBUTING.md) for how to build, test and send a pull request.

## License

potter is free software, licensed under the [GNU General Public License v3.0 or later](LICENSE).
