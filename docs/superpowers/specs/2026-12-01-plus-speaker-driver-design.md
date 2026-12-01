# Metalio E-Ink4-Plus speaker driver (step 1 of offline Thai read-aloud)

## Intent

The owner wants to listen to Thai books on the Plus with no network and no computer:
press play and hear speech at once, like DuoReader. The chosen voice is MakHam Paradee
(pythainlp/MakHamTTS `paradee_thai`, 7.88M params, Apache-2.0), synthesized on the device.

The work is split into separate steps, each designed and approved on its own:

1. Speaker driver for the Plus (this document).
2. Throwaway spike: run Paradee on the Plus and measure speed. If it is far slower than
   real time, revisit training a Thai voice for the vtts runtime instead.
3. Production Paradee runtime plus Thai text-to-phoneme front-end.
4. Read-aloud UI: play from the current page, sentence highlight, automatic page turns,
   playback with the screen locked.

## Goal

The Plus speaker plays a 16 kHz 16-bit PCM WAV file from the SD card. This is the base for
steps 2-4.

## Non-goals

Bluetooth headphones, microphone, settings, any user-facing screen, audio formats other
than 16 kHz WAV.

## Evidence

- SDK doc `freeink-sdk/docs/metalio-eink4-plus-support.md` lists the BH1098G Bluetooth audio
  module as "Not supported yet" on the Plus.
- The SDK already drives the same module family on the Metalio E-Ink4 (ESP32-S3):
  `freeink-sdk/docs/metalio-audio.md`, `libs/hardware/AudioManager`. ESP32 is I2S slave,
  16 kHz, two 32-bit slots; start-up is `AT+RX=2`, 700 ms delay, `AT+MODE=1`.
- Vendor code `CloudZao/Metalio-E-INK4-Plus`, `main/boards/metalio-e-ink4-plus/config.h` and
  `main/boards/common/audio/bluetooth/{bt_audio_codec.cc,bluetooth_audio.cc}` uses the same
  protocol with these Plus pins: I2S BCLK 42, WS 43, DOUT 44, DIN 45 (no MCLK);
  UART1 TX 39 / RX 38 at 115200; amplifier (NS4150) enable on TCA9555 P0.4, active high.
  These pins do not clash with the pins the Plus profile already uses.

## Approaches

- **Chosen: extend the SDK's existing Metalio audio backend to the Plus.** Add the Plus
  audio pins to its board profile and enable the audio capability there. The protocol is
  identical, so no new driver logic is expected.
- Rejected: a new driver written from scratch. It would duplicate the existing backend.
- Rejected: copy `HalAudio` from EchoPoint. It is GPLv3 and would change the firmware's
  license.

## Design

- Work in the SDK fork `thaitop/freeink-sdk`, branch `thai-eink4plus` (the pinned SDK for
  this firmware branch).
- Plus board profile gains the audio pins and amplifier bit above; the audio capability is
  enabled for the Plus as it is for the E-Ink4.
- The amplifier bit goes through the Plus expander helper (`metalioplus`), serialized like
  the other expander outputs. The radio rail (P1.4) already stays on, so the module is
  powered.
- Test hook (builder's call, approved): serial commands `CMD:PLAYWAV <path>` and `CMD:STOPAUDIO` next to the
  existing `CMD:` handling in `src/main.cpp:1117`. It plays a WAV from the SD card through
  `AudioManager`. No user-facing UI.

## Verification

- SDK host tests for the audio backend still pass
  (`sh libs/hardware/AudioManager/test/host/run_metalio.sh`).
- Plus firmware builds (`pio run -e metalio_eink4_plus`).
- Hardware (owner): flash, copy a MakHam sample converted to 16 kHz mono WAV to the SD card,
  send `CMD:PLAYWAV /<file>.wav`; speech is heard from the speaker at a usable volume, and
  playing twice in a row works. Sleep and wake still work afterwards.

## Open risks

- Whether the module really supplies the I2S clock on the Plus, and whether volume is
  adequate, are known only from hardware testing.
- Amplifier/module current during idle; the amplifier must be off when not playing.

## Left to the builder

Exact profile field names, where the Plus capability flag is set, log lines, and how the test
command reports errors.
