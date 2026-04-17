#ifndef SOUND_MANAGER_H
#define SOUND_MANAGER_H

#include <string>
#include "miniaudio.h"

// Low-latency audio via miniaudio (WASAPI): sounds decode to memory; engine mixes on a dedicated thread.
class SoundManager {
public:
    std::string waterPath   = "../codes/water_fountain.wav";
    std::string missionPath = "../codes/mission_music.mp3";
    std::string gunPath     = "../codes/firing.mp3";
    std::string enginePath  = "../codes/engine_loop.wav";

    SoundManager();
    ~SoundManager();

    void init();
    void shutdown();

    void playGunshot();
    void playHit();

    void playMissionMusic();
    void stopMissionMusic();
    void playBackgroundMusic();
    void stopBackgroundMusic();

    void setFountainAmbient(bool on);
    void updateCarEngine(bool inCar, float speedAbs);
    void stopEngine();

private:
    ma_engine engine{};
    ma_sound  sndWater{};
    ma_sound  sndMission{};
    ma_sound  sndGun{};
    ma_sound  sndHit{};
    ma_sound  sndEngine{};
    bool      engineInit = false;
    bool      waterLoaded = false;
    bool      missionLoaded = false;
    bool      gunLoaded = false;
    bool      hitLoaded = false;
    bool      engineLoaded = false;
    bool      waterPlaying = false;
    bool      missionPlaying = false;
    bool      enginePlaying = false;
    bool      m_initAttempted = false;

    static bool fileExists(const std::string& path);
};

#endif
