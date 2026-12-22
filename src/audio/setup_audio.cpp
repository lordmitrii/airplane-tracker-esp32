#include "audio/setup_audio.h"

#if defined(SETUP_AUDIO)
#include <Arduino.h>
#include <ESP32ES8311.h>
#include <ESP_I2S.h>
#include <Wire.h>

#include <algorithm>
#include <atomic>
#include <optional>

extern const uint8_t songStart[] asm("_binary_assets_setup_song_pcm_start");
extern const uint8_t songEnd[] asm("_binary_assets_setup_song_pcm_end");
extern const uint8_t normalSoundStart[] asm("_binary_assets_normal_sound_pcm_start");
extern const uint8_t normalSoundEnd[] asm("_binary_assets_normal_sound_pcm_end");

namespace
{
    constexpr int CODEC_SDA = 1;
    constexpr int CODEC_SCL = 2;
    constexpr int AUDIO_MCLK = 38;
    constexpr int AUDIO_BCLK = 48;
    constexpr int AUDIO_LRCLK = 21;
    constexpr int AUDIO_DATA = 14;
    constexpr int AMP_ENABLE = 3;
    constexpr int SAMPLE_RATE = 16000;
    constexpr size_t CHUNK_BYTES = 512;
    constexpr uint8_t EXPANDER_ADDRESS = 0x19;
    constexpr uint8_t EXPANDER_INPUT = 0x00;
    constexpr uint8_t EXPANDER_OUTPUT = 0x01;
    constexpr uint8_t EXPANDER_POLARITY = 0x02;
    constexpr uint8_t EXPANDER_DIRECTION = 0x03;
    constexpr uint8_t CODEC_POWER_BIT = 1 << 5;
    constexpr uint8_t K1 = 1 << 1;
    constexpr uint8_t K2 = 1 << 3;
    constexpr uint8_t K3 = 1 << 2;
    constexpr uint8_t KEY_MASK = K1 | K2 | K3;
    constexpr uint32_t KEY_DEBOUNCE_MS = 50;
    constexpr float INITIAL_VOLUME_DB = -12.0f;
    constexpr float VOLUME_STEP_DB = 3.0f;
    constexpr float MIN_VOLUME_DB = -36.0f;
    constexpr float MAX_VOLUME_DB = -6.0f;
    constexpr uint32_t TRIPLE_PRESS_WINDOW_MS = 1500;

    enum class AudioMode { Idle, Setup, Normal };
    std::atomic<AudioMode> audioMode{AudioMode::Idle};

    std::optional<uint8_t> readExpander(uint8_t reg, bool logError = false)
    {
        Wire.beginTransmission(EXPANDER_ADDRESS);
        Wire.write(reg);
        const uint8_t status = Wire.endTransmission(false);
        if (status != 0 || Wire.requestFrom(EXPANDER_ADDRESS, static_cast<size_t>(1)) != 1)
        {
            if (logError)
            {
                Serial.printf("setup audio: expander read 0x%02x failed (I2C status %u)\r\n", reg, status);
            }
            return std::nullopt;
        }
        return static_cast<uint8_t>(Wire.read());
    }

    bool updateExpanderBits(uint8_t reg, uint8_t mask, bool high)
    {
        const auto current = readExpander(reg, true);
        if (!current)
        {
            return false;
        }
        Wire.beginTransmission(EXPANDER_ADDRESS);
        Wire.write(reg);
        Wire.write(static_cast<uint8_t>(high ? *current | mask : *current & ~mask));
        const uint8_t status = Wire.endTransmission();
        if (status != 0)
        {
            Serial.printf("setup audio: expander write 0x%02x failed (I2C status %u)\r\n", reg, status);
        }
        return status == 0;
    }

    class WheelButtons
    {
    public:
        uint8_t pressedEdges()
        {
            const auto input = readExpander(EXPANDER_INPUT);
            if (!input)
            {
                return 0;
            }

            const uint8_t pressed = ~*input & KEY_MASK;
            const uint32_t now = millis();
            if (!hasBaseline_)
            {
                lastRead_ = stableKeys_ = pressed;
                lastChangeMs_ = now;
                hasBaseline_ = true;
                return 0;
            }
            if (pressed != lastRead_)
            {
                lastRead_ = pressed;
                lastChangeMs_ = now;
                return 0;
            }
            if (now - lastChangeMs_ < KEY_DEBOUNCE_MS)
            {
                return 0;
            }
            const uint8_t newlyPressed = pressed & ~stableKeys_;
            stableKeys_ = pressed;

            return newlyPressed;
        }

    private:
        uint8_t lastRead_ = 0;
        uint8_t stableKeys_ = 0;
        uint32_t lastChangeMs_ = 0;
        bool hasBaseline_ = false;
    };

    class SetupAudioControls
    {
    public:
        void handle(ESP32ES8311& codec, uint8_t newlyPressed)
        {
            switch (newlyPressed)
            {
                case K1:
                    changeVolume(codec, VOLUME_STEP_DB);
                    break;
                case K2:
                    if (codec.setMuted(!muted_))
                    {
                        muted_ = !muted_;
                        Serial.println(muted_ ? "setup audio: muted" : "setup audio: unmuted");
                    }
                    break;
                case K3:
                    changeVolume(codec, -VOLUME_STEP_DB);
                    break;
            }
        }

    private:
        void changeVolume(ESP32ES8311& codec, float deltaDb)
        {
            const float volume = std::clamp(volumeDb_ + deltaDb, MIN_VOLUME_DB, MAX_VOLUME_DB);
            if (volume != volumeDb_ && codec.setVolumeDb(volume))
            {
                volumeDb_ = volume;
                Serial.printf("setup audio: volume %.0f dB\r\n", volumeDb_);
            }
        }

        float volumeDb_ = INITIAL_VOLUME_DB;
        bool muted_ = false;
    };

    bool configureWheel()
    {
        return updateExpanderBits(EXPANDER_POLARITY, KEY_MASK, false) &&
               updateExpanderBits(EXPANDER_DIRECTION, KEY_MASK, true);
    }

    void playClip(const uint8_t* first, const uint8_t* end, AudioMode mode, bool keysReady)
    {
        pinMode(AMP_ENABLE, OUTPUT);
        digitalWrite(AMP_ENABLE, LOW);

        I2SClass i2s;
        i2s.setPins(AUDIO_BCLK, AUDIO_LRCLK, AUDIO_DATA, -1, AUDIO_MCLK);
        if (!i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT,
                       I2S_SLOT_MODE_MONO, I2S_STD_SLOT_LEFT))
        {
            Serial.println("setup audio: i2s initialization failed");
            return;
        }

        ESP32ES8311Config codecConfig;
        codecConfig.initializeWire = false;
        codecConfig.outputVolumeDb = INITIAL_VOLUME_DB;
        ESP32ES8311 codec(codecConfig);
        if (!codec.begin())
        {
            Serial.printf("setup audio: %s\r\n", codec.lastErrorMessage());
            return;
        }

        if (audioMode.load() != mode)
        {
            return;
        }

        digitalWrite(AMP_ENABLE, HIGH);
        Serial.println(mode == AudioMode::Setup ? "setup audio: playing" : "normal audio: playing");
        WheelButtons buttons;
        SetupAudioControls controls;
        const uint8_t* sample = first;
        bool writeFailed = false;
        while (audioMode.load() == mode)
        {
            const size_t length = std::min(CHUNK_BYTES, static_cast<size_t>(end - sample));
            const size_t written = i2s.write(sample, length);
            if (written == 0)
            {
                writeFailed = true;
                break;
            }
            sample += written;
            if (sample == end)
            {
                if (mode == AudioMode::Normal)
                {
                    delay(100); // Let the final DMA samples reach the speaker.
                    break;
                }
                sample = first;
            }
            if (mode == AudioMode::Setup && keysReady)
            {
                controls.handle(codec, buttons.pressedEdges());
            }
        }

        digitalWrite(AMP_ENABLE, LOW);
        codec.end();
        Serial.println(writeFailed ? "audio: i2s write failed" : "audio: stopped");
    }

    bool powerCodec()
    {
        for (int attempt = 0; attempt < 3; ++attempt)
        {
            delay(50);
            if (updateExpanderBits(EXPANDER_OUTPUT, CODEC_POWER_BIT, true) &&
                updateExpanderBits(EXPANDER_DIRECTION, CODEC_POWER_BIT, false))
            {
                return true;
            }
        }
        return false;
    }

    void playPoweredClip(const uint8_t* first, const uint8_t* end, AudioMode mode, bool keysReady)
    {
        if (!powerCodec())
        {
            Serial.println("audio: could not power the codec");
            return;
        }
        delay(50);
        playClip(first, end, mode, keysReady);
        updateExpanderBits(EXPANDER_OUTPUT, CODEC_POWER_BIT, false);
    }

    void watchNormalButtons(bool keysReady)
    {
        WheelButtons buttons;
        uint8_t pressCount = 0;
        uint32_t firstPressAt = 0;
        for (;;)
        {
            if (!keysReady)
            {
                keysReady = configureWheel();
                delay(1000);
                continue;
            }
            if (buttons.pressedEdges() & K2)
            {
                const uint32_t now = millis();
                if (pressCount == 0 || now - firstPressAt > TRIPLE_PRESS_WINDOW_MS)
                {
                    firstPressAt = now;
                    pressCount = 0;
                }
                if (++pressCount == 3)
                {
                    playPoweredClip(normalSoundStart, normalSoundEnd, AudioMode::Normal, false);
                    buttons = WheelButtons{};
                    pressCount = 0;
                }
            }
            delay(10);
        }
    }

    void audioTask(void*)
    {
        while (!Wire.begin(CODEC_SDA, CODEC_SCL, 100000))
        {
            Serial.println("audio: i2c initialization failed");
            delay(1000);
        }

        const bool keysReady = configureWheel();
        if (audioMode.load() == AudioMode::Setup)
        {
            playPoweredClip(songStart, songEnd, AudioMode::Setup, keysReady);
        }

        while (audioMode.load() != AudioMode::Normal)
        {
            delay(50);
        }
        watchNormalButtons(keysReady);
    }

    void startAudio(AudioMode mode)
    {
        static bool started = false;
        audioMode.store(mode);
        if (!started)
        {
            started = xTaskCreate(audioTask, "audio", 6144, nullptr, 1, nullptr) == pdPASS;
            if (!started)
            {
                Serial.println("audio: could not start task");
            }
        }
    }
}  // namespace
#endif

void startSetupAudio()
{
#if defined(SETUP_AUDIO)
    startAudio(AudioMode::Setup);
#endif
}

void startNormalAudio()
{
#if defined(SETUP_AUDIO)
    startAudio(AudioMode::Normal);
#endif
}

void stopSetupAudio()
{
#if defined(SETUP_AUDIO)
    audioMode.store(AudioMode::Idle);
#endif
}
