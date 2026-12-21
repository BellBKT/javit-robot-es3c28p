#include "music_player.h"

#include "sd_guard.h"

#include <dirent.h>
#include <string.h>

#include "esp_log.h"

namespace javit {

namespace {
constexpr const char* kTag = "MusicPlayer";
constexpr size_t kChunkFrames = 256;  // 256 stereo frames = 512 int16 samples

bool endsWithWav(const char* name) {
    const size_t len = strlen(name);
    if (len < 4) return false;
    const char* ext = name + len - 4;
    return (ext[0] == '.') &&
           (ext[1] == 'w' || ext[1] == 'W') &&
           (ext[2] == 'a' || ext[2] == 'A') &&
           (ext[3] == 'v' || ext[3] == 'V');
}
}  // namespace

bool MusicPlayer::scanDirectory(const std::string& dir) {
    SdGuard guard;
    if (!guard.locked()) return false;

    _tracks.clear();
    DIR* d = opendir(dir.c_str());
    if (!d) {
        ESP_LOGW(kTag, "Music dir %s not found", dir.c_str());
        return false;
    }
    struct dirent* ent = nullptr;
    while ((ent = readdir(d)) != nullptr) {
        if (endsWithWav(ent->d_name)) {
            _tracks.push_back(dir + "/" + ent->d_name);
        }
    }
    closedir(d);
    ESP_LOGI(kTag, "Found %u WAV tracks in %s", (unsigned)_tracks.size(), dir.c_str());
    return !_tracks.empty();
}

bool MusicPlayer::playIndex(size_t index) {
    stop();
    if (index >= _tracks.size()) return false;

    SdGuard guard;
    if (!guard.locked()) return false;

    _file = fopen(_tracks[index].c_str(), "rb");
    if (!_file) return false;

    // ข้ามหัวไฟล์ WAV มาตรฐาน 44 ไบต์ (16-bit Stereo PCM)
    fseek(_file, 44, SEEK_SET);
    _currentIndex = index;
    _playing = true;
    _paused = false;
    ESP_LOGI(kTag, "Playing: %s", _tracks[index].c_str());
    return true;
}

bool MusicPlayer::playNext() {
    if (_tracks.empty()) return false;
    return playIndex((_currentIndex + 1) % _tracks.size());
}

void MusicPlayer::togglePause() {
    if (!_playing) {
        if (!_tracks.empty()) playIndex(_currentIndex);
        return;
    }
    _paused = !_paused;
}

void MusicPlayer::stop() {
    if (_file) {
        fclose(_file);
        _file = nullptr;
    }
    _playing = false;
    _paused = false;
}

void MusicPlayer::pumpAudio(AudioEq15Band& eq, AudioI2sEs8389& i2s, BtAudioManager& bt) {
    if (!_playing || _paused || !_file) return;

    int16_t pcm[kChunkFrames * 2];
    size_t readSamples = 0;
    {
        SdGuard guard;
        if (!guard.locked()) return;
        readSamples = fread(pcm, sizeof(int16_t), kChunkFrames * 2, _file);
    }

    if (readSamples < 2) {
        playNext();
        return;
    }

    const size_t frames = readSamples / 2;
    // ประมวลผลผ่าน Equalizer 15 แบนด์แบบเรียลไทม์!
    eq.processStereoInt16(pcm, frames);

    if (bt.outputRoute() == AudioOutputRoute::BluetoothSpeaker) {
        bt.pushPcm(pcm, frames * 2);
    } else if (i2s.isReady()) {
        i2s.writeSpeaker(pcm, frames, 20);
    }
}

std::string MusicPlayer::currentTrackName() const {
    if (_tracks.empty()) return "ไม่มีไฟล์ .wav ใน /sdcard/music";
    const std::string& full = _tracks[_currentIndex % _tracks.size()];
    const size_t slash = full.find_last_of('/');
    return (slash != std::string::npos) ? full.substr(slash + 1) : full;
}

}  // namespace javit
