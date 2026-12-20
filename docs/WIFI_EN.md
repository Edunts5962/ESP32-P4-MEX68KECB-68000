# Wi-Fi and remote Web operation (beta)

[Français](WIFI_FR.md) · [Home](../README_EN.md)

The target ESP32-P4 board uses an associated ESP32-C6 via ESP-Hosted SDIO. Standalone operation does not require Wi-Fi. No personal credentials are included.

1. In `MEX68KECB_P4`, copy `WifiPrivate.example.h` to `WifiPrivate.h` (case-sensitive). Do not alter the template.
2. Edit the local copy, replacing the SSID and password placeholders.
```cpp
namespace MEKWiFiConfig {
    inline constexpr char SSID_BOX[] = "YOUR_WIFI_SSID";
    inline constexpr char MOT_DE_PASSE_BOX[] = "YOUR_WIFI_PASSWORD";
}
```
Use a compatible 2.4 GHz network. These credentials are local and excluded by Git. Never commit them. This beta does not offer a complete touch-screen SSID/password setup wizard.
3. Compile and upload using the installation guide.
4. On the TFT, open **Settings → Connections → Wi-Fi / Web → Wi-Fi boot ON** and restart the ESP32.
5. Return to the Wi-Fi / Web page. Check Radio / Web ON and record the IP address. From a browser on the same local network, open `http://DEVICE_IP/` (port 80).
6. Use the browser development workshops: TUTOR, assembler, BASIC, debugger, memory, files, cassettes, Academy, captures and diagnostics. The TFT and browser share device state; protected or hardware-specific actions may require local confirmation or local operation.

**Web interface beta:** connection, synchronization and ergonomics issues may occur. Use a trusted local network only. Do not expose the HTTP server to the Internet; encrypted transport or authentication is not guaranteed.

Troubleshooting: verify credentials, 2.4 GHz Wi-Fi and same network; restart. If hosted Wi-Fi fails, disable Wi-Fi on boot in Settings and restart offline. Without a configured SSID, the network startup is skipped. Changing credentials requires local recompilation and upload. Never put secrets in Issues.
