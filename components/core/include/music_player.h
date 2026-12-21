/**
 * @file music_player.h
 * @brief เครื่องเล่นเพลง WAV จาก SD Card (/sdcard/music) ผ่านระบบปรับแต่งเสียง EQ 15 แบนด์
 *        ส่งออกได้ทั้งลำโพงในตัว (ES8389 I2S) และลำโพงบลูทูธ (Bluetooth A2DP)
 */

#pragma once

#include "audio_eq.h"
#include "audio_i2s.h"
#include "bt_audio.h"

#include <stdio.h>
#include <string>
#include <vector>

namespace javit {

class MusicPlayer {
public:
    bool scanDirectory(const std::string& dir = "/sdcard/music");
    bool playIndex(size_t index);
    bool playNext();
    void togglePause();
    void stop();

    // เรียกใน audioTask เพื่ออ่านเฟรม PCM -> ผ่าน EQ 15 แบนด์ -> ออกลำโพง/บลูทูธ
    void pumpAudio(AudioEq15Band& eq, AudioI2sEs8389& i2s, BtAudioManager& bt);

    bool isPlaying() const { return _playing && !_paused; }
    std::string currentTrackName() const;
    size_t trackCount() const { return _tracks.size(); }

private:
    std::vector<std::string> _tracks;
    size_t _currentIndex = 0;
    FILE* _file = nullptr;
    bool _playing = false;
    bool _paused = false;
};

}  // namespace javit
