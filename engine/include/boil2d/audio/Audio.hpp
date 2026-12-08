////////////////////////////////////////////////////////////
// boil2d — Audio
// Sound-effect voice pool + streaming music with fades and
// master/music/sfx volume buses. Designed for mobile: small
// fixed voice count, steals the oldest sound when saturated.
////////////////////////////////////////////////////////////
#ifndef BOIL2D_AUDIO_AUDIO_HPP
#define BOIL2D_AUDIO_AUDIO_HPP

#include <SFML/Audio.hpp>

#include <deque>
#include <set>
#include <string>

namespace boil2d
{

class Resources;

class AudioManager
{
public:
    static const std::size_t MAX_VOICES = 24;

    explicit AudioManager(Resources& resources);

    /// Fire-and-forget SFX. `name` is a resource path (or preloaded buffer key).
    void playSound(const std::string& name, float volume = 100.f, float pitch = 1.f);

    /// Streaming music. Replaces any current track.
    void playMusic(const std::string& name, bool loop = true, float fadeInSeconds = 0.f);
    void stopMusic(float fadeOutSeconds = 0.f);
    void pauseMusic();
    void resumeMusic();

    /// Volume buses, 0..100.
    void setMasterVolume(float volume);
    void setMusicVolume(float volume);
    void setSfxVolume(float volume);
    float masterVolume() const { return m_masterVolume; }
    float musicVolume() const { return m_musicVolume; }
    float sfxVolume() const { return m_sfxVolume; }

    void setMuted(bool muted);
    bool muted() const { return m_muted; }
    void toggleMuted() { setMuted(!m_muted); }

    /// Call once per frame to advance music fades.
    void update(float dt);

private:
    void applyMusicVolume();

    Resources& m_resources;

    std::deque<sf::Sound> m_voices;
    sf::Music m_music;

    std::string m_musicName;
    bool m_musicPlaying = false;
    std::set<std::string> m_missingWarned;

    float m_masterVolume = 100.f;
    float m_musicVolume = 70.f;
    float m_sfxVolume = 90.f;
    bool m_muted = false;

    // fade bookkeeping
    float m_fadeVolume = 100.f;   // 0..100 multiplier applied to music
    float m_fadeSpeed = 0.f;      // per second
    bool m_fadingOut = false;
};

} // namespace boil2d

#endif // BOIL2D_AUDIO_AUDIO_HPP
