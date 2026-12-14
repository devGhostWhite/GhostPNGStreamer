#pragma once

#include <cstdint>
#include <graphics/graphics.h>
#include <graphics/vec2.h>
#include <obs-data.h>
#include <obs.h>
#include <qimage.h>
#include <string>
#include <sys/types.h>

struct Vec2
{
        u_int32_t W, H;
};

struct DoubVec2
{
        double X, Y;
};

class GhostPNG {
      protected:
        Vec2 size        = Vec2{100, 100};
        std::string name = "none";

        double mic_sensibility;
        DoubVec2 shake = {1.0, 1.0};

      public:
        QImage quiet_img, talking_img;
        gs_texture_t *quiet_texture   = nullptr;
        gs_texture_t *talking_texture = nullptr;
        obs_source_t *audio_source    = nullptr;

        std::atomic_bool talking{false};
        GhostPNG();

        void setW(uint32_t _width);

        void setH(uint32_t _height);

        void setName(std::string &_name);

        Vec2 getSize();

        void setIMGs(QImage &_quiet, QImage &_talking);

        void setSensibility(double setting);

        void updateTextures();

        void setShake(DoubVec2 _shake);

        DoubVec2 getShake();

        double getSensibility();

        void setTalking(bool value) {
                talking.store(value);
        }

        bool isTalking() const {
                return talking.load();
        }

        void setAudioSource(obs_source_t *source);
};

namespace gps_source {
        const char *name(void *type_data);
        void *create(obs_data_t *settings, obs_source_t *source);
        void destroy(void *data);
        void update(void *data, obs_data_t *settings);
        void render(void *data, gs_effect_t *effect);
        uint32_t width(void *data);
        uint32_t height(void *data);
        obs_properties_t *properties(void *data);
} // namespace gps_source

extern struct obs_source_info ghostpng;

static void audio_capture(void *param, obs_source_t *source, const struct audio_data *audio_data, bool muted);