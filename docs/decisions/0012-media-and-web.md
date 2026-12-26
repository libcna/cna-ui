# 12. Media and web

Status: accepted; `AudioClip`, `Media` and `MediaPlayer` for sound are implemented, the rest is an evaluation

## Context

JavaFX has `javafx.scene.media` (sound clips, a media player, a view for video) and `javafx.scene.web` (WebKit). CNAUI draws with
CNA and may use only its public API.

## What CNA offers

| JavaFX | CNA | Gap |
|---|---|---|
| `AudioClip` | `SoundEffect::FromStream`, `SoundEffectInstance` with volume, pan, pitch | `rate` changes the pitch in both, but only from 0.5 to 2; no gapless repetition with a count |
| `Media`, `MediaPlayer` with sound | `Song`, `MediaPlayer` | one static player for the process, which the game uses for its music; no seeking, no rate |
| `Media`, `MediaPlayer`, `MediaView` with video | `Video`, `VideoPlayer::GetTexture()` | needs a CNA built with FFmpeg; no seeking except back to the start, no rate, no markers |
| `AudioSpectrumListener`, `AudioEqualizer` | `GetVisualizationData` for the static player: the last 256 samples of the mix | no equalizer; `AudioSpectrumListener` is made from the samples (2026-12) |
| `WebView`, `WebEngine` | nothing | everything |

A video frame is a texture of CNA, whereas the draw list takes pixels that CNAUI owns. A `MediaView` needs a new kind of batch in the
list that refers to a texture of the adapter.

## Web engines

- **CEF** is complete and can draw into memory. It adds some hundred megabytes, several processes and its own message loop.
- **WebKitGTK, WPE** exist only on Linux and bring GLib. They are LGPL.
- **litehtml** is small and permissively licensed, but has no JavaScript and no networking. `WebEngine.executeScript` and most pages
  would not work, so it could not be called `WebView`.

## Decision

- `cnaui::media` is a module of its own, with `AudioClip` first and `MediaView` after it. It plays through `detail::loadSound()`,
  which `cnaui::cna_media` defines, in the same way as decision 4 does it for windows. As both are static libraries, a program
  without sound contains nothing of them.
- `MediaPlayer` plays sound through CNA's `Song` and static `MediaPlayer` (`detail::MusicOutput`, defined by `cnaui::cna_media` like
  `loadSound()`). As that is one player for the process, only one `MediaPlayer` sounds at a time. It does not pretend to seek:
  `seek()` only goes back to the beginning, and `rate`, `balance`, start and stop times stay missing until CNA can do them; the
  compatibility table says so.
- CNA does not tell the length of a song that was made from a file. `detail::readSoundFile()` therefore reads it from the head and
  the tail of WAV, Ogg (Vorbis, Opus), FLAC and MP3 files, written from the public descriptions of these formats; nothing is decoded.
- `WebView` is unsupported. An optional module on top of CEF is possible without changes to the core: it needs pixels in a node and
  input events, both of which exist. A small formatted text is better made with `TextFlow`.

## Consequences

Applications with `WebView` cannot be ported as they are. Pages that only have to be shown belong in the browser of the system.
