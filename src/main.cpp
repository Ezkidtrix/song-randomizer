#include "Geode/loader/SettingV3.hpp"
#include <Geode/Geode.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <random>

using namespace geode::prelude;

struct Settings {
  bool enabled = false;
  
  float minOffset = 0;
  float maxOffset = 30;
};
static Settings settings;

class $modify(PlayLayer) {
  struct Fields {
    float m_length = 0.0f;

    float m_time = 0.0f;
    float m_interval = 0.0f;

    int m_id = 0;
    int m_channel = 0;
  };

  bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
    if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;
    if (!settings.enabled) return true;

    auto audio = FMODAudioEngine::sharedEngine();
    m_fields->m_id = m_level->m_songID;

    m_fields->m_channel = audio->getMusicChannelID(m_fields->m_id);
    m_fields->m_length = audio->getMusicLengthMS(m_fields->m_channel);

    m_fields->m_time = 0.0f;
    m_fields->m_interval = getRandomOffset(settings.minOffset, settings.maxOffset);
    
    startAtOffset();
    return true;
  }

  void postUpdate(float dt) {
    PlayLayer::postUpdate(dt);
    if (!settings.enabled || m_isEditor) return;
    
    m_fields->m_time += dt;

    if (m_fields->m_time >= m_fields->m_interval) {
      startAtOffset();

      m_fields->m_time = 0.0f;
      m_fields->m_interval = getRandomOffset(settings.minOffset, settings.maxOffset);
    }
  }

  void startAtOffset() {
    auto audio = FMODAudioEngine::sharedEngine();
    if (!audio) return;

    float offset = getRandomOffset(0.0f, m_fields->m_length);
    audio->setMusicTimeMS(offset, true, m_fields->m_id);
  }

  float getRandomOffset(float min, float max) {
    std::random_device rd;
    std::mt19937 gen(rd());
  
    std::uniform_real_distribution<float> dis(min, max);
    return dis(gen);
  }
};

$on_mod(Loaded) {
  settings.enabled = Mod::get()->getSettingValue<bool>("enabled");

  settings.minOffset = Mod::get()->getSettingValue<float>("min-offset");
  settings.maxOffset = Mod::get()->getSettingValue<float>("max-offset");

  listenForSettingChanges<bool>("enabled", [](bool value) {
    settings.enabled = value;
  });

  listenForSettingChanges<float>("min-offset", [](float value) {
    settings.minOffset = value;
  });
  listenForSettingChanges<float>("max-offset", [](float value) {
    settings.maxOffset = value;
  });
}