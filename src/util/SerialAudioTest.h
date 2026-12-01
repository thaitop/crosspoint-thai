#pragma once

#if CROSSPOINT_SERIAL_AUDIO_TEST
#include <Arduino.h>

// Serial commands for checking the speaker. Not a user feature.
//
//   CMD:PLAYWAV /path.wav   play a 16 kHz 16-bit PCM WAV from the SD card
//   CMD:STOPAUDIO           stop playback
//
// Returns true when `command` (the text after "CMD:") was one of these.
bool handleSerialAudioCommand(const String& command);

// Stops playback and closes its file. Call before the SD card is shut down or
// handed to USB: the playback task reads the file until then.
void stopSerialAudioTest();
#endif
