#include <boil2d/audio/Audio.hpp>
#include <boil2d/core/Logger.hpp>
#include <boil2d/resources/Resources.hpp>

#include <algorithm>

namespace boil2d
{

AudioManager::AudioManager(Resources& resources)
: m_resources(resources)
{
}

void AudioManager::playSound(const std::string& name, float volume, float pitch)
{
    if (m_muted || m_sfxVolume <= 0.f || m_masterVolume <= 0.f) return;

    sf::SoundBuffer& buffer = m_resources.soundBuffer(name);
    if (buffer.getSampleCount() == 0)
    {
        if (m_missingWarned.insert(name).second)
            Logger::warn("Audio: no such sound: " + name);
        return;
    }

    // Reuse a stopped voice if possible, else steal the oldest.
    sf::Sound* voice = nullptr;
    for (sf::Sound& s : m_voices)
        if (s.getStatus() == sf::Sound::Stopped) { voice = &s; break; }

    if (!voice)
    {
        if (m_voices.size() >= MAX_VOICES)
        {
            m_voices.front().stop();
            m_voices.pop_front();
        }
        m_voices.emplace_back();
        voice = &m_voices.back();
    }

    voice->setBuffer(buffer);
    voice->setVolume((volume / 100.f) * (m_sfxVolume / 100.f) * (m_masterVolume / 100.f) * 100.f);
    voice->setPitch(pitch);
    voice->play();
}

void AudioManager::playMusic(const std::string& name, bool loop, float fadeInSeconds)
{
    if (m_musicName == name && m_musicPlaying) return;

    const std::string full = m_resources.resolve(name);
    if (!m_music.openFromFile(full))
    {
        if (m_missingWarned.insert(name).second)
            Logger::warn("Music missing: " + full);
        return;
    }

    m_musicName = name;
    m_music.setLoop(loop);
    m_musicPlaying = true;
    m_fadingOut = false;

    if (fadeInSeconds > 0.f)
    {
        m_fadeVolume = 0.f;
        m_fadeSpeed = 100.f / fadeInSeconds;
    }
    else
    {
        m_fadeVolume = 100.f;
        m_fadeSpeed = 0.f;
    }
    applyMusicVolume();
    m_music.play();
}

void AudioManager::stopMusic(float fadeOutSeconds)
{
    if (!m_musicPlaying) return;

    if (fadeOutSeconds > 0.f)
    {
        m_fadingOut = true;
        m_fadeSpeed = m_fadeVolume / fadeOutSeconds;
    }
    else
    {
        m_music.stop();
        m_musicPlaying = false;
        m_musicName.clear();
    }
}

void AudioManager::pauseMusic()
{
    if (m_musicPlaying) m_music.pause();
}

void AudioManager::resumeMusic()
{
    if (m_musicPlaying) m_music.play();
}

void AudioManager::setMasterVolume(float volume)
{
    m_masterVolume = std::max(0.f, std::min(100.f, volume));
    applyMusicVolume();
}

void AudioManager::setMusicVolume(float volume)
{
    m_musicVolume = std::max(0.f, std::min(100.f, volume));
    applyMusicVolume();
}

void AudioManager::setSfxVolume(float volume)
{
    m_sfxVolume = std::max(0.f, std::min(100.f, volume));
}

void AudioManager::setMuted(bool muted)
{
    m_muted = muted;
    applyMusicVolume();
}

void AudioManager::applyMusicVolume()
{
    const float v = m_muted ? 0.f
                            : (m_musicVolume / 100.f) * (m_masterVolume / 100.f) * m_fadeVolume;
    m_music.setVolume(v);
}

void AudioManager::update(float dt)
{
    if (m_fadeSpeed == 0.f) return;

    if (m_fadingOut)
    {
        m_fadeVolume -= m_fadeSpeed * dt;
        if (m_fadeVolume <= 0.f)
        {
            m_fadeVolume = 0.f;
            m_fadeSpeed = 0.f;
            m_music.stop();
            m_musicPlaying = false;
            m_musicName.clear();
        }
    }
    else
    {
        m_fadeVolume += m_fadeSpeed * dt;
        if (m_fadeVolume >= 100.f)
        {
            m_fadeVolume = 100.f;
            m_fadeSpeed = 0.f;
        }
    }
    applyMusicVolume();
}

} // namespace boil2d
