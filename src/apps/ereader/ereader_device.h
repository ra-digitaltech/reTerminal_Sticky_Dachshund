#pragma once

#include "esp_err.h"

class Canvas;

esp_err_t ereader_device_start(Canvas &canvas);
esp_err_t ereader_device_pause();
esp_err_t ereader_device_resume();
