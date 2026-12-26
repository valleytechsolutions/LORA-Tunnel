#pragma once

#if defined(LORA_TUNNEL_WIO_L2_PRO)
#include <SD_MMC.h>
static auto &storageCard = SD_MMC;
#else
#include <SD.h>
static auto &storageCard = SD;
#endif
