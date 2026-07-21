# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

A minimal Pebble watchapp that demonstrates the full voice pipeline round trip: watch mic -> on-device dictation -> phone (PebbleKit JS companion) -> back to the watch. Press SELECT, speak, watch shows the transcription, phone echoes back a word count, watch displays the reply. No external APIs or accounts are involved beyond the watch's own dictation service.

This app's UUID (`049e694d-7d8f-4615-92aa-b77163a174c8`, in `package.json` under `pebble.uuid`) doubles as the target-watchapp constant (`PebbleWatchappDictationSink.TARGET_WATCHAPP_UUID`) for the `mobileapp` repo's dictation-audio-to-Index-feed intercept feature (see `mobileapp/specs/pebble-dictation-audio-index-feed-intercept.md`). The phone matches this UUID (sent automatically by firmware on `SessionSetupCommand`, no watch-side code needed for that) to divert this app's dictation sessions into the Index ring feed pipeline instead of normal ASR. No code change was needed on this side to support that - only the existing, already-unique UUID mattered. If this app's UUID ever changes (e.g. a rebuild with a new `package.json`, or a separate debug-build UUID), update the phone-side constant to match, or dictation from this watchapp will silently fall back to normal ASR instead of feeding the ring.

## Commands

```sh
# one-time toolchain setup
uv tool install pebble-tool --python 3.13   # pebble-tool does not yet support Python 3.14
pebble sdk install latest

# build (all 7 target platforms defined in package.json)
pebble build                                 # -> build/pebble-index-note.pbw

# install on a real watch (requires Dev Connect enabled + GitHub sign-in in the rePebble phone app)
pebble login
pebble install --cloudpebble

# install directly over LAN via WebSocket to the phone's Dev Connect listener (faster, skips cloud/login)
pebble install --phone 10.0.0.30

# install on the emulator (UI/build sanity only - no audio device, mic can't be tested this way)
pebble install --emulator emery              # emery = Pebble Time 2; also: basalt, chalk, flint, gabbro, aplite, diorite

# logs (shows both watch-side APP_LOG and PebbleKit JS console.log, proxied through the phone)
pebble logs --phone
```

There is no test suite, linter, or CI in this repo. `pebble build` is the only correctness check (it compiles the C app for every target platform and bundles the JS).

## Architecture

Two independent runtimes that only talk to each other through AppMessage dictionaries:

- **`src/c/pebble-index-note.c`** - the watch app (C, PebbleOS). Owns the window/UI, starts a `DictationSession` on SELECT, and sends the transcription to the phone via `app_message_outbox_*`. All microphone-related code (`DictationSession`, the dictation callback, `prv_send_transcription`) is wrapped in `#if defined(PBL_MICROPHONE)` so the same source builds cleanly for mic-less platforms (`aplite`, `diorite`) too - on those, SELECT just shows "No mic on this watch" instead of crashing on a null session.
- **`src/pkjs/index.js`** - PebbleKit JS companion, runs inside the phone's Pebble/rePebble app, not on the watch. Listens for the `Transcription` key, computes a trivial result, replies with the `Result` key via `Pebble.sendAppMessage`.
- **`package.json`** `pebble` block is the actual app manifest (not just npm metadata): UUID, `targetPlatforms`, and `messageKeys` (`Transcription`, `Result`) which get compiled into both the C side (as `MESSAGE_KEY_*` constants) and the JS side. Adding a new AppMessage key means adding it here first, or the build will fail to resolve the constant.
- **`wscript`** - waf build script, standard Pebble SDK boilerplate (compiles `src/c/**/*.c` per platform, bundles `src/pkjs/**` as the JS app). Not normally something you need to touch for this project.

## Key constraint: there is no raw-audio API

Pebble's public SDK never exposed raw microphone bytes to third-party apps, on any era of the platform. The only mic-facing API is `dictation_session_create/start/destroy` (see `developer.rebble.io` / `developer.repebble.com` under Foundation > Dictation), and it only ever hands the app back a **text transcription** via callback - the mic capture and speech-to-text step happen below the app layer. This is why the "round trip" in this app is transcription text, not audio bytes: there is no supported way to get audio bytes to the phone and back on real hardware. Don't try to add a "send raw audio" feature; it isn't possible against public APIs.

## Ecosystem: Pebble vs. Rebble vs. Core Devices

Three distinct names show up across docs and matter for which backend/subscription applies:

- **Pebble** - the original company (2012-2016), defunct. Some hardware/branding has since been revived by Core Devices.
- **Rebble** (`rebble.io`, `developer.rebble.io`) - the nonprofit community that has kept legacy Pebble watches alive since 2017/2018. Runs the legacy appstore and Rebble Web Services, including its own cloud speech-to-text (`asr.rebble.io`). Dictation on legacy hardware (Pebble Time, Time Steel, Time Round, Pebble 2, original Pebble/Steel) goes through this and requires a paid ($3/mo) Rebble Web Services subscription.
- **Core Devices** (`developer.repebble.com`, `apps.repebble.com`, `forum.repebble.com`, "rePebble") - a new company (2025-) building new physical watches: Pebble Time 2 (`emery`), Pebble 2 Duo (`flint`), Pebble Round 2 (`gabbro`). Their dictation runs on-device (local model `parakeet-tdt-0.6b-v3` with cloud fallback via Wispr Flow), built into firmware/the rePebble phone app, and does **not** require a Rebble subscription.

As of late 2025, Rebble and Core Devices are in an active public dispute over shared backend infrastructure (their docs/appstores are forks of each other, not necessarily staying in sync). This repo's toolchain and docs currently point at Core Devices' side (`developer.repebble.com`), since the target hardware is a Core Devices watch. If working from Rebble's docs instead, double check subscription/backend assumptions still apply - they may not, depending on which company's hardware/services are in play.

## Platform/mic reference

| Platform | Watch | Mic |
|---|---|---|
| aplite | Pebble / Pebble Steel | No |
| basalt | Pebble Time / Time Steel | Yes |
| chalk | Pebble Time Round | Yes |
| diorite | Pebble 2 | No |
| flint | Pebble 2 Duo | Yes (dual mic, for ENC) |
| emery | Pebble Time 2 | Yes |
| gabbro | Pebble Round 2 | Yes |
