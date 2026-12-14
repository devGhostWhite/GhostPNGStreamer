#include "ghostpng.hpp"
#include <chrono>
#include <cmath>
#include <cstdint>
#include <graphics/graphics.h>
#include <graphics/vec2.h>
#include <obs-data.h>
#include <obs-module.h>
#include <obs-properties.h>
#include <obs-source.h>
#include <obs.h>
#include <qimage.h>

static void audio_capture(
        void *param,
        [[maybe_unused]] obs_source_t *source,
        const audio_data *audio,
        bool muted) {
        auto *instance = static_cast<GhostPNG *>(param);

        if (muted || !audio || audio->frames == 0)
        {
                instance->setTalking(false);
                return;
        }

        double sum   = 0.0;
        size_t count = 0;

        const size_t channels = audio_output_get_channels(
                obs_get_audio());

        for (size_t ch = 0; ch < channels; ch++)
        {
                if (!audio->data[ch])
                        continue;

                const float *samples =
                        reinterpret_cast<const float *>(audio->data[ch]);

                for (uint32_t i = 0; i < audio->frames; i++)
                {
                        sum += samples[i] * samples[i];
                        count++;
                }
        }

        if (!count)
                return;

        const double rms = std::sqrt(sum / count);

        const double threshold =
                instance->getSensibility() / 1000.0;

        instance->setTalking(rms > threshold);
}

GhostPNG::GhostPNG() {}

void GhostPNG::setW(uint32_t _width) {
        size.W = _width;
}

void GhostPNG::setH(uint32_t _height) {
        size.H = _height;
}

void GhostPNG::setName(std::string &_name) {
        name = _name;
}

Vec2 GhostPNG::getSize() {
        return size;
}

double GhostPNG::getSensibility() {
        return mic_sensibility;
}

DoubVec2 GhostPNG::getShake() {
        return shake;
}

void GhostPNG::setIMGs(QImage &_quiet, QImage &_talking) {
        quiet_img   = _quiet;
        talking_img = _talking;
}

void GhostPNG::setSensibility(double setting) {
        mic_sensibility = setting;
}

void GhostPNG::setShake(DoubVec2 _shake) {
        shake = _shake;
}

void GhostPNG::updateTextures() {
        obs_enter_graphics();

        gs_texture_destroy(quiet_texture);
        gs_texture_destroy(talking_texture);

        quiet_texture   = nullptr;
        talking_texture = nullptr;

        QImage quiet = quiet_img.convertToFormat(QImage::Format_RGBA8888);

        QImage talking = talking_img.convertToFormat(QImage::Format_RGBA8888);

        const uint8_t *quiet_data[] = {
                quiet.constBits()

        };

        const uint8_t *talking_data[] = {
                talking.constBits()};

        if (!quiet.isNull())
        {
                quiet_texture = gs_texture_create(
                        quiet.width(),
                        quiet.height(),
                        GS_RGBA,
                        1,
                        quiet_data,
                        0

                );
        }

        if (!talking.isNull())
        {
                talking_texture = gs_texture_create(
                        talking.width(),
                        talking.height(),
                        GS_RGBA,
                        1,
                        talking_data,
                        0);
        }

        obs_leave_graphics();
}

void GhostPNG::setAudioSource(obs_source_t *source) {
        if (audio_source)
        {
                obs_source_remove_audio_capture_callback(
                        audio_source,
                        audio_capture,
                        this);

                obs_source_release(audio_source);
                audio_source = nullptr;
        }

        if (source)
        {
                audio_source = obs_source_get_ref(source);

                obs_source_add_audio_capture_callback(
                        audio_source,
                        audio_capture,
                        this);
        }
}

const char *gps_source::name([[maybe_unused]] void *type_data) {
        return "GhostPNG Streamer";
}

void *gps_source::create([[maybe_unused]] obs_data_t *settings, [[maybe_unused]] obs_source_t *source) {
        GhostPNG *instance = new GhostPNG();

        update(instance, settings);
        return instance;
}

void gps_source::update(void *data, obs_data_t *settings) {
        GhostPNG *instance = static_cast<GhostPNG *>(data);

        const char *quiet_sett   = obs_data_get_string(settings, "quiet");
        const char *talking_sett = obs_data_get_string(settings, "talking");

        QImage quiet_img(quiet_sett);
        QImage talking_img(talking_sett);

        if (!quiet_img.isNull() && !talking_img.isNull())
        {
                instance->setW(quiet_img.width());
                instance->setH(quiet_img.height());
        }

        instance->setIMGs(quiet_img, talking_img);
        instance->updateTextures();

        const double sensibility_sett = obs_data_get_double(settings, "sensibility");

        instance->setSensibility(sensibility_sett);

        const char *audio_name =
                obs_data_get_string(settings, "audio_source");

        obs_source_t *source = nullptr;

        if (audio_name && *audio_name)
                source = obs_get_source_by_name(audio_name);

        instance->setAudioSource(source);

        if (source)
                obs_source_release(source);

        DoubVec2 shakes = DoubVec2{obs_data_get_double(settings, "shake_x"), obs_data_get_double(settings, "shake_y")};

        instance->setShake(shakes);
}

void gps_source::destroy(void *data) {
        delete static_cast<GhostPNG *>(data);
}

void gps_source::render(void *data, [[maybe_unused]] gs_effect_t *effect) {
        auto *instance = static_cast<GhostPNG *>(data);

        gs_texture_t *texture = instance->isTalking()
                                        ? instance->talking_texture
                                        : instance->quiet_texture;

        if (!texture)
                return;

        if (instance->isTalking())
        {
                static const auto start = std::chrono::steady_clock::now();

                const float time = std::chrono::duration<float>(
                        std::chrono::steady_clock::now() - start)
                                           .count();

                const float x = std::sin(time * 45.0f) * instance->getShake().X;
                const float y = std::sin(time * 37.0f) * instance->getShake().Y;

                gs_matrix_push();
                gs_matrix_translate3f(x, y, 0.0f);

                obs_source_draw(texture, 0, 0, 0, 0, false);

                gs_matrix_pop();
        }
        else
        {
                obs_source_draw(texture, 0, 0, 0, 0, false);
        }
}

uint32_t gps_source::width([[maybe_unused]] void *data) {
        GhostPNG *instance = static_cast<GhostPNG *>(data);

        return instance->getSize().W;
}

uint32_t gps_source::height([[maybe_unused]] void *data) {
        GhostPNG *instance = static_cast<GhostPNG *>(data);

        return instance->getSize().H;
}

static bool add_audio_source(void *data, obs_source_t *source) {
        obs_property_t *list = static_cast<obs_property_t *>(data);

        uint32_t flags = obs_source_get_output_flags(source);

        if (flags & OBS_SOURCE_AUDIO)
        {
                const char *name = obs_source_get_name(source);
                obs_property_list_add_string(list, name, name);
        }

        return true;
}

obs_properties_t *gps_source::properties([[maybe_unused]] void *data) {
        obs_properties_t *props = obs_properties_create();

        obs_properties_add_path(
                props,
                "quiet",
                "Quiet",
                OBS_PATH_FILE,
                "Imagens (*.png *.webp)",
                nullptr

        );

        obs_properties_add_path(
                props,
                "talking",
                "Talking",
                OBS_PATH_FILE,
                "Imagens (*.png *.webp)",
                nullptr

        );

        obs_property_t *audio_list = obs_properties_add_list(
                props,
                "audio_source",
                "Audio Source",
                OBS_COMBO_TYPE_LIST,
                OBS_COMBO_FORMAT_STRING);

        obs_property_list_add_string(audio_list, "Nenhuma", "");

        obs_enum_sources(add_audio_source, audio_list);

        obs_properties_add_float_slider(
                props,
                "sensibility",
                "Mic Sensibility",
                0.0,
                100.0,
                0.1

        );

        obs_properties_add_float_slider(
                props,
                "shake_x",
                "Shake X",
                0.0,
                10.0,
                0.1

        );

        obs_properties_add_float_slider(
                props,
                "shake_y",
                "Shake Y",
                0.0,
                10.0,
                0.1

        );

        return props;
}

struct obs_source_info ghostpng = {
        .id             = "ghostpngstreamer",
        .type           = OBS_SOURCE_TYPE_INPUT,
        .output_flags   = OBS_SOURCE_VIDEO,
        .get_name       = gps_source::name,
        .create         = gps_source::create,
        .destroy        = gps_source::destroy,
        .get_width      = gps_source::width,
        .get_height     = gps_source::height,
        .get_properties = gps_source::properties,
        .update         = gps_source::update,
        .video_render   = gps_source::render,
};