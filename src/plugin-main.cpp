#include "plugin/ghostpng.hpp"
#include <obs-frontend-api.h>
#include <obs-module.h>
#include <plugin-support.h>
#include <qwidget.h>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("GhostPNG Streamer", "en-US")

bool obs_module_load(void) {
        obs_register_source(&ghostpng);
        obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
        return true;
}

void obs_module_unload(void) {
        obs_log(LOG_INFO, "plugin unloaded");
}
