// xbmc/platform/ps4/main.cpp
// Entry point for PS4MC (Kodi on PS4)
// Based on working VideoOut path from probe v12.

#include "application/AppEnvironment.h"
#include "application/AppParamParser.h"
#include "platform/ps4/PS4BootLog.h"
#include "platform/xbmc.h"

#include <cerrno>
#include <clocale>
#include <cstdlib>
#include <sys/stat.h>

extern "C" int main(int argc, char* argv[])
{
  PS4BootLog("PS4 main() starting");
  if (mkdir("/data/kodi", 0777) != 0 && errno != EEXIST)
  {
    PS4BootLog("Cannot create /data/kodi (errno=%d)", errno);
    return 1;
  }

  // Settings resolve these paths in SetUp(), before platform InitStageOne().
  setenv("HOME", "/data/kodi", 1);
  setenv("KODI_DATA", "/data/kodi", 1);
  setenv("KODI_HOME", "/app0/share/kodi", 1);
  setenv("KODI_BIN_HOME", "/app0/lib/kodi", 1);
  setenv("KODI_TEMP", "/data/kodi/temp", 1);
  setenv("PYTHONHOME", "/app0", 0);
  setenv("PYTHONNOUSERSITE", "1", 1);
  setenv("PYTHONDONTWRITEBYTECODE", "1", 1);
  setenv("SSL_CERT_FILE", "/app0/share/kodi/system/certs/cacert.pem", 0);
  std::setlocale(LC_NUMERIC, "C");

  CAppParamParser appParamParser;
  appParamParser.Parse(argv, argc);
  PS4BootLog("Preparing Kodi application environment");
  CAppEnvironment::SetUp(appParamParser.GetAppParams());
  PS4BootLog("Kodi application environment ready");
  int status = XBMC_Run(true);

  PS4BootLog("XBMC_Run returned %d", status);
  if (status != -1)
    CAppEnvironment::TearDown();

  return status;
}
