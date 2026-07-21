# pebble-index-note

Minimal Pebble watchapp that proves out the full voice round trip: watch mic
-> Pebble dictation -> phone (PebbleKit JS) -> back to the watch.

Press **SELECT** to start dictation. Once you finish speaking, the transcribed
text is shown on the watch and sent to the phone. The phone-side JS computes a
trivial "result" (a word count) and sends it back, which replaces the text on
screen. No external services or API keys are involved - this only exercises
Rebble/Core's built-in dictation pipeline and AppMessage.

## Requirements

- A Pebble with a microphone. Platform codenames with mic support:
  `basalt` (Time/Time Steel), `chalk` (Time Round), `flint` (Pebble 2 Duo),
  and Core Devices' `emery` (Pebble Time 2) / `gabbro` (Pebble Round 2).
  `aplite` and `diorite` have no mic; the app still installs there but SELECT
  just shows "No mic on this watch".
- On Core Devices hardware, dictation runs through Core's own on-device model
  with cloud fallback and does not require a Rebble Web Services subscription.

## Build

```sh
uv tool install pebble-tool --python 3.13   # one-time
pebble sdk install latest                    # one-time
pebble build
```

Output bundle: `build/pebble-index-note.pbw`

## Install on a real watch

1. Install the rePebble phone app.
2. In the phone app: Settings/Devices > menu > **Enable Dev Connect**, sign in
   with GitHub.
3. On this machine:

```sh
pebble login
pebble install --cloudpebble
```

## Install on the emulator (UI only, no mic)

The emulator has no audio device, so dictation cannot be tested this way -
only useful for checking layout/build sanity.

```sh
pebble install --emulator emery
```

## Watching logs

```sh
pebble logs --phone
```

Shows both watch-side `APP_LOG` output and PebbleKit JS `console.log` output
(the JS side is proxied through the phone connection).
