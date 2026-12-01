# Plus Speaker Driver Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** The Metalio E-Ink4-Plus speaker plays a 16 kHz 16-bit WAV from the SD card, triggered by a serial test command.

**Architecture:** The SDK's existing Metalio module backend (`MetalioAudio.h`, used by `AudioManager` and `Microphone`) is made board-aware: UART port/pins, boot and amplifier calls dispatch to the E-Ink4 (S3) or Plus (S31) helper. The Plus profile gets the audio pins. The firmware links `AudioManager` in the Plus env and adds `CMD:PLAYWAV` / `CMD:STOPAUDIO` next to the existing `CMD:` handler.

**Tech Stack:** C++17, Arduino-ESP32 4.0 / ESP-IDF 6.1 `i2s_std`, FreeInk SDK, PlatformIO.

**Spec:** `docs/superpowers/specs/2026-12-01-plus-speaker-driver-design.md`

## Global Constraints

- Plus pins (vendor `config.h`): I2S BCLK 42, WS 43, DOUT 44, DIN 45, no MCLK; UART1 TX 39 / RX 38, 115200; amplifier = TCA9555 P0.4 (`metalioplus::PIN_AMP_ENABLE`), active high.
- E-Ink4 (S3) behavior must not change: UART2, RX 47 / TX 48, amp via `metalio::setAmplifier`.
- Start-up sequence unchanged: `AT+RX=2\r\n`, 700 ms, `AT+MODE=1\r\n`; ESP32 is I2S slave, 16 kHz, Philips, 32-bit stereo slots.
- `FREEINK_CAP_MIC` stays off for the Plus (microphone is a non-goal).
- No user-facing UI, no settings, no new heap allocation beyond what `AudioManager` already does.
- SDK work goes to fork `thaitop/freeink-sdk`, branch `thai-eink4plus` (submodule is detached at 8f27ca3; check out that branch first).
- Commits only with the owner's explicit approval (CLAUDE.md). Never push without an explicit push instruction.
- Plus build: `PLATFORMIO_CORE_DIR=~/.platformio-eink4plus ~/.platformio-eink4plus/penv/bin/pio run -e metalio_eink4_plus`.

## Review Focus

1. A WAV that is not 16 kHz (MakHam outputs 24 kHz) → `play()` returns false and the command logs a clear error; no hang, amp stays off. (Task 2 test step.)
2. `CMD:PLAYWAV` while a file is playing → old playback stopped before its file is closed/replaced (the source callbacks read that file). (Task 2.)
3. Missing path or missing SD file → error logged, nothing started. (Task 2.)
4. Sleep or power-off while playing → amplifier off before the rails drop (`PowerManager::powerDownRailsForSleep`, `metalioplus::powerOff` already clears P0.4). (Task 1.)
5. Module gives no I2S clock → I/O times out in the playback task; main loop keeps running (existing bounded timeouts; confirm on hardware). (Task 3.)

---

### Task 1: SDK — Metalio module backend on the Plus

**Files:**
- Modify: `freeink-sdk/libs/hardware/BoardConfig/include/BoardConfig.h` (`FREEINK_CAP_AUDIO` ~l.385; new `FREEINK_METALIO_AUDIO`; Plus profile comment ~l.1923, `NO_AUDIO` ~l.1949 and `NO_MIC` in the Plus profile)
- Modify: `freeink-sdk/libs/hardware/BoardConfig/include/MetalioEInk4Board.h` (UART constants)
- Modify: `freeink-sdk/libs/hardware/BoardConfig/include/MetalioEInk4PlusBoard.h` (UART constants, `setAmplifier`)
- Modify: `freeink-sdk/libs/hardware/BoardConfig/include/MetalioAudio.h` (board dispatch)
- Modify: `freeink-sdk/libs/hardware/AudioManager/src/AudioManager.cpp`, `freeink-sdk/libs/hardware/Microphone/src/Microphone.cpp` (guards and amp call)
- Modify: `freeink-sdk/libs/hardware/PowerManager/src/PowerManager.cpp:~116` (Plus amp off)
- Modify: `freeink-sdk/libs/hardware/AudioManager/test/host/stubs/HardwareSerial.h`, `test_metalio_audio.cpp`, `run_metalio.sh`
- Modify: `freeink-sdk/docs/metalio-eink4-plus-support.md`, `freeink-sdk/docs/metalio-audio.md`

**Interfaces:**
- Produces (namespace `freeink::metalio`, `MetalioAudio.h`):
  - `inline bool moduleBooted()` — `metalioplus::ensureBooted()` on the Plus, else `metalio::ensureBooted()`.
  - `inline bool moduleAmplifier(bool on)` — `metalioplus::setAmplifier(on)` on the Plus, else `metalio::setAmplifier(on)`.
  - `MODULE_UART_PORT`, `MODULE_UART_RX`, `MODULE_UART_TX` — Plus 1/38/39, E-Ink4 2/47/48.
- Produces `freeink::metalioplus::setAmplifier(bool on)` → `ensureBooted() && setOutput(PIN_AMP_ENABLE, on)`, plus `AUDIO_UART_PORT = 1`, `AUDIO_UART_RX = 38`, `AUDIO_UART_TX = 39`. `metalio` gains the same three constants (2/47/48).
- Produces macro `FREEINK_METALIO_AUDIO` = `(FREEINK_DEVICE_METALIO_EINK4 || FREEINK_DEVICE_METALIO_EINK4_PLUS)`. Every `#if FREEINK_DEVICE_METALIO_EINK4` in `AudioManager.cpp` and `Microphone.cpp` becomes `#if FREEINK_METALIO_AUDIO`; runtime branches keep checking `output == AudioOutput::MetalioModule`. Dispatch inside the helpers uses `BoardConfig::isMetalioEInk4Plus()` under `#if FREEINK_DEVICE_METALIO_EINK4_PLUS`, so a build with only one of the two devices compiles only that helper.
- `AudioBus::uart` is constructed with `moduleUartPort()` (the bus is a function-local static created on first use, after `BoardConfig` selects the device).

- [ ] **Step 0:** In `freeink-sdk`, `git fetch` the fork and `git checkout thai-eink4plus`; confirm `git log -1` is 8f27ca3 or a descendant.

- [ ] **Step 1: Write the failing test.** Change the `HardwareSerial` stub to record instead of abort: globals `uartPort`, `uartRx`, `uartTx`, `uartBaud` set by the constructor and `begin(baud, cfg, rx, tx)`. In `test_metalio_audio.cpp`, after the first successful `acquireAudio`:

```cpp
#if FREEINK_DEVICE_METALIO_EINK4_PLUS
  assert(uartPort == 1 && uartRx == 38 && uartTx == 39 && uartBaud == 115200);
  assert(BoardConfig::ACTIVE.audio.bclk == 42 && BoardConfig::ACTIVE.audio.lrclk == 43 &&
         BoardConfig::ACTIVE.audio.dout == 44 && BoardConfig::ACTIVE.mic.data == 45);
#else
  assert(uartPort == 2 && uartRx == 47 && uartTx == 48 && uartBaud == 115200);
#endif
```
Change the `static_assert` to `FREEINK_CAP_AUDIO` (and keep `FREEINK_CAP_MIC && FREEINK_CAP_IMU` only for the E-Ink4 build). If the Plus build needs an expander-write check, assert via the `Wire` stub that P0.4 is set by `moduleAmplifier(true)` and cleared by `moduleAmplifier(false)` (use whatever the `metalio_stubs/Wire.h` records; read it first). Add to `run_metalio.sh` a third build of `test_metalio_audio.cpp` and of the managers test with `-DFREEINK_DEVICE_METALIO_EINK4_PLUS=1` (same include dirs; `run_metalioplus_touch.sh` shows Plus headers build with `metalio_stubs`).

- [ ] **Step 2:** Run `sh freeink-sdk/libs/hardware/AudioManager/test/host/run_metalio.sh`. Expected: the Plus build fails (no audio caps/pins for the Plus yet). The E-Ink4 builds still pass.

- [ ] **Step 3: Implement.** Add the constants and `metalioplus::setAmplifier`; add the board helpers, chosen at compile time (one MCU family per build; ledger ruling), and use them in `acquireAudio` (`moduleBooted()`, `moduleAmplifier(false)`, `uart.begin(115200, SERIAL_8N1, MODULE_UART_RX, MODULE_UART_TX)`); switch guards and the two `metalio::setAmplifier` calls in `AudioManager.cpp` (l.174, l.444) to `moduleAmplifier`. `FREEINK_CAP_AUDIO` adds `FREEINK_DEVICE_METALIO_EINK4_PLUS`. Plus profile: audio `{AudioOutput::MetalioModule, 42, 43, 44, PIN_UNASSIGNED, PIN_UNASSIGNED, true, PIN_UNASSIGNED, PIN_UNASSIGNED, PIN_UNASSIGNED, 0, PIN_UNASSIGNED}`; mic `{MicInput::MetalioModule, 42, 45, PIN_UNASSIGNED, true}` (the shared bus reads DIN from `mic.data`; capture stays compiled out because `FREEINK_CAP_MIC` is off). Replace the "Audio (BH1098G module) is not wired yet." comment with the pin source. `PowerManager::powerDownRailsForSleep`: under `FREEINK_DEVICE_METALIO_EINK4_PLUS`, `if (BoardConfig::isMetalioEInk4Plus()) metalioplus::setAmplifier(false);`. Docs: Plus doc moves the speaker from "Not supported yet" to the peripherals table (microphone, 4G, camera stay unsupported) and adds the audio pins row; `metalio-audio.md` says it covers both boards.

- [ ] **Step 4:** Run `sh freeink-sdk/libs/hardware/AudioManager/test/host/run_metalio.sh` and `sh freeink-sdk/libs/hardware/InputManager/test/host/run_metalioplus_touch.sh`. Expected: all builds print their pass lines, exit 0.

- [ ] **Step 5:** Show the owner the SDK diff; commit on the fork branch only after approval: `feat(metalio-plus): speaker through the Bluetooth audio module`.

### Task 2: Firmware — link AudioManager and the serial test command

**Files:**
- Modify: `platformio.ini` (`[env:metalio_eink4_plus]` `lib_deps`, ~l.541)
- Create: `src/util/SerialAudioTest.h`, `src/util/SerialAudioTest.cpp`
- Modify: `src/main.cpp:~1117` (`CMD:` handling)

**Interfaces:**
- Consumes: `freeink::AudioManager` (`begin`, `setVolume`, `play(WavSource, false)`, `stop`, `isPlaying`), `Storage.openFileForRead`, `HalFile::read/seek/close`.
- Produces: `bool handleSerialAudioCommand(const String& cmd)` — true when `cmd` was `PLAYWAV <path>` or `STOPAUDIO` — and `void stopSerialAudioTest()`, called before the SD card shuts down (deep sleep, USB drive). Compiled only when `CROSSPOINT_SERIAL_AUDIO_TEST` (set in the Plus env); see the ledger ruling.

- [ ] **Step 1:** Add `AudioManager=symlink://freeink-sdk/libs/hardware/AudioManager` to the Plus env `lib_deps`.

- [ ] **Step 2: Implement** `SerialAudioTest.cpp`: one file-static `AudioManager` and one file-static `HalFile` (no heap beyond the existing `AudioManager` task). `PLAYWAV <path>`: call `stop()` first, then close the old file (Review Focus 2); open the file (Review Focus 3: log `AUDIO` error and return true on failure); `begin()` once (log on false); `setVolume(60)`; `play()` with `read` = `file.read(dst, len)` and `seek` = `file.seek(pos)`; on false log "need 16 kHz 16-bit PCM WAV" and close the file (Review Focus 1). `STOPAUDIO`: `stop()`, close file. Log lines use `LOG_INF("AUDIO", ...)`/`LOG_ERR`. `HalStorage` serializes file access internally, so the playback task's reads are safe.

- [ ] **Step 3:** In `main.cpp`, after the `SCREENSHOT` branch: `#if CROSSPOINT_SERIAL_AUDIO_TEST else if (handleSerialAudioCommand(cmd)) {} #endif`, keeping the existing Gray16 `else` last.

- [ ] **Step 4:** Build the Plus env (command in Global Constraints). Expected: SUCCESS; report flash use (was 96.6%) and RAM. Also build `pio run -e default` (or the X4 Pro env used by `thai-2.0.0` merges, if present on this branch) to prove non-audio boards still compile.

- [ ] **Step 5:** Run `clang-format` on the touched C++ files per `.agents/rules/coding-standards.md`, then show the diff; commit only after approval: `feat(plus): serial command to test the speaker`.

### Task 3: Hardware verification and handoff

- [ ] **Step 1:** Prepare test files: `afconvert -f WAVE -d LEI16@16000 -c 1 <scratchpad>/model/greeting_int8.wav greeting16k.wav`; keep the original 24 kHz file as `greeting24k.wav` for Review Focus 1. Owner copies both to the SD root.
- [ ] **Step 2:** Flash: `pio run -e metalio_eink4_plus -t upload --upload-port /dev/cu.usbmodem*` (same core-dir prefix).
- [ ] **Step 3:** Over serial at 115200 send `CMD:PLAYWAV /greeting16k.wav`. Expected: speech from the speaker at usable volume. Send it twice in a row, and once mid-playback. Send `CMD:PLAYWAV /greeting24k.wav` → error log, silence. `CMD:PLAYWAV /missing.wav` → error log. Then sleep and wake the device; it behaves as before.
- [ ] **Step 4:** If silent: capture the serial log; check that `AT+MODE=1` was sent and whether the playback task logs I2S write timeouts (no module clock) — report rather than guess.
- [ ] **Step 5:** Run the `firmware-handoff` skill (required checks, four reviews, owner acceptance) before declaring done.
