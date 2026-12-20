#pragma once
// Local configuration is optional and is never tracked by Git.
#if __has_include("WifiPrivate.h")
#include "WifiPrivate.h"
#else
namespace MEKWiFiConfig {
    inline constexpr char SSID_BOX[] = "";
    inline constexpr char MOT_DE_PASSE_BOX[] = "";
}
#endif
