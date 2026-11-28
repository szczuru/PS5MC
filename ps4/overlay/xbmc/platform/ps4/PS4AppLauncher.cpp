// SPDX-License-Identifier: GPL-2.0-or-later
#include "PS4AppLauncher.h"

#include "dialogs/GUIDialogKaiToast.h"
#include "utils/StringUtils.h"
#include "utils/log.h"

#include <algorithm>
#include <orbis/Sysmodule.h>
#include <orbis/SystemService.h>
#include <orbis/UserService.h>

// Some SDK archives declare this export as void(); use its documented ABI.
extern "C" int32_t PS4SystemServiceLaunchApp(const char*, const char*[], LncAppParam*)
    asm("sceSystemServiceLaunchApp");

namespace KODI::PLATFORM::PS4
{
int LaunchApp(const std::string& titleId)
{
  const auto fail = [](const std::string& message) {
    CLog::Log(LOGERROR, "PS4 launcher: {}", message);
    CGUIDialogKaiToast::QueueNotification(CGUIDialogKaiToast::Error, "PS4 App Launcher", message);
    return -1;
  };
  if (titleId.size() != 9 ||
      !std::all_of(titleId.begin(), titleId.end(), [](char c) {
        return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
      }))
    return fail("Invalid application title ID");
  if (titleId == "PSMC00001")
    return fail("Kodi is already running");

  const uint32_t moduleResult =
      sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SYSTEM_SERVICE);
  if (moduleResult != 0)
    return fail(StringUtils::Format("Cannot load SystemService (0x{:08x})", moduleResult));

  int32_t user = -1;
  const int32_t userResult = sceUserServiceGetInitialUser(&user);
  if (userResult != 0)
    return fail(StringUtils::Format("Cannot get active user (0x{:08x})",
                                   static_cast<uint32_t>(userResult)));

  LncAppParam options{};
  static_assert(sizeof(LncAppParam) == 32);
  options.size = sizeof(options);
  options.user_id = static_cast<uint32_t>(user);
  options.LaunchAppCheck_flag = LaunchApp_None;
  const char* arguments[] = {nullptr};
  // Use the public launcher in the SystemService module already linked by Kodi.
  const int32_t result = PS4SystemServiceLaunchApp(titleId.c_str(), arguments, &options);
  if (result < 0)
    return fail(StringUtils::Format("Cannot launch {} (0x{:08x})", titleId,
                                   static_cast<uint32_t>(result)));
  CLog::Log(LOGINFO, "PS4 launcher: launch requested for {} (0x{:08x})", titleId,
            static_cast<uint32_t>(result));
  return 0;
}
}
