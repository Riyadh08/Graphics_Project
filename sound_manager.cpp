#define MINIAUDIO_IMPLEMENTATION
#include "sound_manager.h"
#include <fstream>
#include <cmath>

bool SoundManager::fileExists(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return f.good();
}

SoundManager::SoundManager() = default;

SoundManager::~SoundManager() {
    shutdown();
}

void SoundManager::init() {
    if (m_initAttempted) return;
    m_initAttempted = true;

    ma_engine_config ecfg = ma_engine_config_init();
    ecfg.noDevice = MA_FALSE;
    if (ma_engine_init(&ecfg, &engine) != MA_SUCCESS) {
        engineInit = false;
        return;
    }
    engineInit = true;

    ma_uint32 decodeFlags = MA_SOUND_FLAG_DECODE | MA_SOUND_FLAG_ASYNC;

    if (fileExists(waterPath)) {
        if (ma_sound_init_from_file(&engine, waterPath.c_str(), decodeFlags, nullptr, nullptr, &sndWater) == MA_SUCCESS) {
            waterLoaded = true;
            ma_sound_set_volume(&sndWater, 0.22f);
            ma_sound_set_looping(&sndWater, MA_TRUE);
        }
    }
    if (fileExists(missionPath)) {
        if (ma_sound_init_from_file(&engine, missionPath.c_str(), decodeFlags, nullptr, nullptr, &sndMission) == MA_SUCCESS) {
            missionLoaded = true;
            ma_sound_set_volume(&sndMission, 0.55f);
            ma_sound_set_looping(&sndMission, MA_TRUE);
        }
    }
    if (fileExists(gunPath)) {
        if (ma_sound_init_from_file(&engine, gunPath.c_str(), decodeFlags, nullptr, nullptr, &sndGun) == MA_SUCCESS) {
            gunLoaded = true;
            ma_sound_set_volume(&sndGun, 0.85f);
            if (ma_sound_init_copy(&engine, &sndGun, 0, nullptr, &sndHit) == MA_SUCCESS) {
                hitLoaded = true;
                ma_sound_set_volume(&sndHit, 0.42f);
            }
        }
    }
    if (fileExists(enginePath)) {
        if (ma_sound_init_from_file(&engine, enginePath.c_str(), decodeFlags, nullptr, nullptr, &sndEngine) == MA_SUCCESS) {
            engineLoaded = true;
            ma_sound_set_volume(&sndEngine, 0.35f);
            ma_sound_set_looping(&sndEngine, MA_TRUE);
        }
    }

    playBackgroundMusic();
}

void SoundManager::shutdown() {
    if (!engineInit) return;

    if (waterLoaded) {
        ma_sound_stop(&sndWater);
        ma_sound_uninit(&sndWater);
        waterLoaded = false;
    }
    if (missionLoaded) {
        ma_sound_stop(&sndMission);
        ma_sound_uninit(&sndMission);
        missionLoaded = false;
    }
    if (hitLoaded) {
        ma_sound_stop(&sndHit);
        ma_sound_uninit(&sndHit);
        hitLoaded = false;
    }
    if (gunLoaded) {
        ma_sound_stop(&sndGun);
        ma_sound_uninit(&sndGun);
        gunLoaded = false;
    }
    if (engineLoaded) {
        ma_sound_stop(&sndEngine);
        ma_sound_uninit(&sndEngine);
        engineLoaded = false;
    }
    ma_engine_uninit(&engine);
    engineInit = false;
    m_initAttempted = false;
}

void SoundManager::playGunshot() {
    if (!engineInit || !gunLoaded) return;
    ma_sound_seek_to_pcm_frame(&sndGun, 0);
    ma_sound_start(&sndGun);
}

void SoundManager::playHit() {
    if (!engineInit) return;
    if (hitLoaded) {
        ma_sound_seek_to_pcm_frame(&sndHit, 0);
        ma_sound_start(&sndHit);
    } else {
        playGunshot();
    }
}

void SoundManager::stopEngine() {
    updateCarEngine(false, 0.0f);
}

void SoundManager::playMissionMusic() {
    if (!engineInit || !missionLoaded || missionPlaying) return;
    if (waterPlaying) {
        ma_sound_stop(&sndWater);
        waterPlaying = false;
    }
    ma_sound_seek_to_pcm_frame(&sndMission, 0);
    ma_sound_start(&sndMission);
    missionPlaying = true;
}

void SoundManager::stopMissionMusic() {
    if (!engineInit || !missionLoaded || !missionPlaying) return;
    ma_sound_stop(&sndMission);
    missionPlaying = false;
}

void SoundManager::playBackgroundMusic() {
    if (!engineInit || !waterLoaded || waterPlaying) return;
    if (missionPlaying) {
        ma_sound_stop(&sndMission);
        missionPlaying = false;
    }
    ma_sound_seek_to_pcm_frame(&sndWater, 0);
    ma_sound_start(&sndWater);
    waterPlaying = true;
}

void SoundManager::stopBackgroundMusic() {
    if (!engineInit || !waterLoaded || !waterPlaying) return;
    ma_sound_stop(&sndWater);
    waterPlaying = false;
}

void SoundManager::setFountainAmbient(bool on) {
    if (on) playBackgroundMusic();
    else stopBackgroundMusic();
}

void SoundManager::updateCarEngine(bool inCar, float speedAbs) {
    if (!engineInit || !engineLoaded) return;

    const float minPitch = 0.85f;
    const float maxPitch = 1.35f;
    float t = std::fmin(speedAbs / 18.0f, 1.0f);
    float pitch = minPitch + (maxPitch - minPitch) * t;

    if (inCar && speedAbs > 0.4f) {
        ma_sound_set_pitch(&sndEngine, pitch);
        if (!enginePlaying) {
            ma_sound_seek_to_pcm_frame(&sndEngine, 0);
            ma_sound_start(&sndEngine);
            enginePlaying = true;
        }
    } else {
        if (enginePlaying) {
            ma_sound_stop(&sndEngine);
            enginePlaying = false;
        }
    }
}
