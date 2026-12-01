#include "SerialAudioTest.h"

#if CROSSPOINT_SERIAL_AUDIO_TEST
#include <AudioManager.h>
#include <HalStorage.h>
#include <Logging.h>

namespace {
AudioManager speaker;
HalFile file;  // read by the playback task; replaced only after stop()
bool begun = false;

void stopAndClose() {
  speaker.stop();
  if (file) file.close();
}

void playWav(const String& path) {
  stopAndClose();
  if (path.isEmpty()) {
    LOG_ERR("AUDIO", "PLAYWAV needs a path");
    return;
  }
  if (!Storage.openFileForRead("AUDIO", path.c_str(), file)) {
    LOG_ERR("AUDIO", "Cannot open %s", path.c_str());
    return;
  }
  if (!begun && !(begun = speaker.begin())) {
    LOG_ERR("AUDIO", "Speaker init failed");
    file.close();
    return;
  }
  speaker.setVolume(60);
  AudioManager::WavSource source;
  source.read = [](uint8_t* dst, size_t len) { return file.read(dst, len); };
  source.seek = [](size_t pos) { return file.seek(pos); };
  if (!speaker.play(source, false)) {
    LOG_ERR("AUDIO", "Cannot play %s: needs a 16 kHz 16-bit PCM WAV, or the I2S start failed", path.c_str());
    file.close();
    return;
  }
  LOG_INF("AUDIO", "Playing %s", path.c_str());
}
}  // namespace

void stopSerialAudioTest() { stopAndClose(); }

bool handleSerialAudioCommand(const String& command) {
  if (command.startsWith("PLAYWAV")) {
    String path = command.substring(7);
    path.trim();
    playWav(path);
    return true;
  }
  if (command == "STOPAUDIO") {
    stopAndClose();
    LOG_INF("AUDIO", "Stopped");
    return true;
  }
  return false;
}
#endif
