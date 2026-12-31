#pragma once
/* Private provisioning is deliberately absent from Git.
 * For a local build only, create ignored Core/Inc/watch_local.h and
 * uncomment these defines there. Never publish a provisioned HEX or APK key.
 * // #define WATCH_LOCAL_SSID "YOUR_HOTSPOT"
 * // #define WATCH_LOCAL_KEY  "YOUR_PASSWORD"
 * // #define WATCH_LOCAL_IP   "YOUR_PC_IPV4"
 * // #define WATCH_LOCAL_PIN  "YOUR_6_DIGITS"
 */
#if defined(__has_include) && !defined(WIFI_HOST_TEST) && !defined(WATCH_PUBLIC_BUILD)
# if __has_include("watch_local.h")
#  include "watch_local.h"
# endif
#endif
#ifndef WATCH_LOCAL_SSID
#define WATCH_LOCAL_SSID ""
#define WATCH_LOCAL_KEY ""
#endif
#ifndef WATCH_LOCAL_IP
#define WATCH_LOCAL_IP ""
#define WATCH_LOCAL_PIN ""
#endif
