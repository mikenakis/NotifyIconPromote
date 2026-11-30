// NotifyIconPromote.cpp : This file contains the 'main' function. Program execution begins and ends there.
//

#define WIN32_LEAN_AND_MEAN
#include <wtypes.h>
#include <stdlib.h>
#include <stdio.h>

// [Claude] A failed registry watch is retried at this interval instead of ending the program, because a program that
// [Claude] ends silently leaves new notification icons hidden with nothing to tell why.
static const DWORD RetryDelayMilliseconds = 10 * 1000;

// Registry Watch
struct SKIF_RegistryWatch {
   SKIF_RegistryWatch (HKEY hRootKey,
             const wchar_t* wszSubKey,
                       BOOL bWatchSubtree  = TRUE,
                      DWORD dwNotifyFilter = REG_NOTIFY_CHANGE_LAST_SET);

  ~SKIF_RegistryWatch    (void);

  LSTATUS reset          (void);
  LSTATUS waitForChange  (void);

  struct {
    HKEY         root        = { };
    wchar_t*     sub_key;
    BOOL         watch_subtree;
    DWORD        filter_mask;
  } _init;

  HKEY    _hKeyBase    = NULL;
  HANDLE  _hEvent      = NULL; // If the CreateEvent function fails, the return value is NULL.
};

SKIF_RegistryWatch::SKIF_RegistryWatch (HKEY hRootKey, const wchar_t* wszSubKey, BOOL bWatchSubtree, DWORD dwNotifyFilter)
{
  _init.root          = hRootKey;
  _init.sub_key       = _wcsdup (wszSubKey);
  _init.watch_subtree = bWatchSubtree;
  _init.filter_mask   = dwNotifyFilter;

  _hEvent             =
      CreateEvent ( nullptr, TRUE,
                            FALSE, nullptr );
}

SKIF_RegistryWatch::~SKIF_RegistryWatch (void)
{
  free (_init.sub_key);
  if (_hKeyBase != NULL)
    RegCloseKey (_hKeyBase);
  if (_hEvent != NULL)
    CloseHandle (_hEvent);
}

// [Claude] Reopens the key and arms the notification again.
// [Claude] On failure, the key stays closed and the event stays open, so that a later call can try again.
LSTATUS
SKIF_RegistryWatch::reset (void)
{
  if (_hKeyBase != NULL)
  {
    RegCloseKey (_hKeyBase);
    _hKeyBase = NULL;
  }

  if (_hEvent == NULL)
    return ERROR_INVALID_HANDLE;

  ResetEvent (_hEvent);

  LSTATUS lStat =
    RegOpenKeyEx (_init.root, _init.sub_key, 0, KEY_NOTIFY, &_hKeyBase);

  if (lStat != ERROR_SUCCESS)
  {
    _hKeyBase = NULL;
    return lStat;
  }

  lStat = RegNotifyChangeKeyValue (_hKeyBase, _init.watch_subtree, _init.filter_mask, _hEvent, TRUE);

  if (lStat != ERROR_SUCCESS)
  {
    RegCloseKey (_hKeyBase);
    _hKeyBase = NULL;
  }

  return lStat;
}

// [Claude] Waits until the key changes, then arms the notification again.
LSTATUS
SKIF_RegistryWatch::waitForChange (void)
{
  if (_hKeyBase == NULL)
    return ERROR_INVALID_HANDLE;

  if (WaitForSingleObjectEx (_hEvent, INFINITE, FALSE) != WAIT_OBJECT_0)
    return ERROR_INVALID_HANDLE;

  return reset ();
}

// [Claude] Writes a message to the Application log of Windows.
// [Claude] The event source is not registered, so Event Viewer shows the message after a note that the description of
// [Claude] the event cannot be found.
static void
ReportToEventLog (WORD wType, const wchar_t* wszMessage)
{
  HANDLE hEventLog = RegisterEventSourceW (NULL, L"NotifyIconPromote");
  if (hEventLog == NULL)
    return;

  const wchar_t* strings[] = { wszMessage };
  ReportEventW (hEventLog, wType, 0, 0, NULL, 1, 0, strings, NULL);
  DeregisterEventSource (hEventLog);
}

// Returns a pseudo handle interpreted as the current process handle
static HANDLE
SKIF_Util_GetCurrentProcess (void)
{
  // A pseudo handle is a special constant, currently (HANDLE)-1, that is interpreted as the current process handle.
  // For compatibility with future operating systems, it is best to call GetCurrentProcess instead of hard-coding this constant value.
  static HANDLE
         handle = GetCurrentProcess ( );
  return handle;
}

static BOOL
WINAPI
SKIF_Util_SetProcessInformation (HANDLE hProcess, PROCESS_INFORMATION_CLASS ProcessInformationClass, LPVOID ProcessInformation, DWORD ProcessInformationSize)
{
  // SetProcessInformation (Windows 8+)
  using SetProcessInformation_pfn =
    BOOL (WINAPI *)(HANDLE, PROCESS_INFORMATION_CLASS, LPVOID, DWORD);

  static SetProcessInformation_pfn
    SKIF_SetProcessInformation =
        (SetProcessInformation_pfn)GetProcAddress (LoadLibraryEx (L"kernel32.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32),
        "SetProcessInformation");

  if (SKIF_SetProcessInformation == nullptr)
    return FALSE;

  return SKIF_SetProcessInformation (hProcess, ProcessInformationClass, ProcessInformation, ProcessInformationSize);
}

// Sets the power throttling execution speed (EcoQoS) of a process
//   1 = enable; 0 = disable; -1 = auto-managed
static BOOL
SKIF_Util_SetProcessPowerThrottling (HANDLE processHandle, INT state)
{
  PROCESS_POWER_THROTTLING_STATE throttlingState;
  ZeroMemory(&throttlingState, sizeof(throttlingState));

  throttlingState.Version     =                PROCESS_POWER_THROTTLING_CURRENT_VERSION;
  throttlingState.ControlMask = (state > -1) ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED : 0;
  throttlingState.StateMask   = (state == 1) ? PROCESS_POWER_THROTTLING_EXECUTION_SPEED : 0;

  return SKIF_Util_SetProcessInformation (processHandle, ProcessPowerThrottling, &throttlingState, sizeof(throttlingState));
}

static void
PromoteNotificationIcons (void)
{
  // Constants
  static const DWORD dwIsPromoted = 1;

  HKEY  hKey;
  DWORD dwIndex  = 0,
        dwResult = 0,
        dwSize   = 0;
  WCHAR szSubKey[MAX_PATH] = { };

  if (RegOpenKeyExW (HKEY_CURRENT_USER, LR"(Control Panel\NotifyIconSettings\)", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
  {
    if (RegQueryInfoKeyW (hKey, NULL, NULL, NULL, &dwIndex, NULL, NULL, NULL, NULL, NULL, NULL, NULL) == ERROR_SUCCESS)
    {
      while (dwIndex > 0)
      {
        dwIndex--;

        dwSize   = sizeof(szSubKey) / sizeof(WCHAR);
        dwResult = RegEnumKeyExW (hKey, dwIndex, szSubKey, &dwSize, NULL, NULL, NULL, NULL);

        if (dwResult == ERROR_NO_MORE_ITEMS)
          break;

        if (dwResult == ERROR_SUCCESS)
        {
          // Only act if the IsPromoted value does not exist, as this ensures the user can still toggle the icons through the Settings app
          if (RegGetValueW (hKey, szSubKey, L"IsPromoted", RRF_RT_REG_DWORD, NULL, NULL, NULL) == ERROR_FILE_NOT_FOUND)
          {
            RegSetKeyValueW (hKey, szSubKey, L"IsPromoted", REG_DWORD, &dwIsPromoted, sizeof(DWORD));
          }
        }
      }
    }

    RegCloseKey (hKey);
  }
}

// Main function
int APIENTRY wWinMain (_In_     HINSTANCE hInstance,
                       _In_opt_ HINSTANCE hPrevInstance,
                       _In_     LPWSTR    lpCmdLine,
                       _In_     int       nCmdShow)
{
  UNREFERENCED_PARAMETER (hInstance);
  UNREFERENCED_PARAMETER (hPrevInstance);
  UNREFERENCED_PARAMETER (lpCmdLine);
  UNREFERENCED_PARAMETER (nCmdShow);

  // Enforce a single instance of the application
  HANDLE hStartEvent = CreateEventW (NULL, TRUE, FALSE, LR"(Local\NotifyIconPromote)");
  if (GetLastError() == ERROR_ALREADY_EXISTS)
  {
    if (hStartEvent != NULL)
    {
      CloseHandle (hStartEvent);
      hStartEvent = NULL;
    }

    return ERROR_NO_PROC_SLOTS;
  }

  // Enable Efficiency Mode in Windows 11 (requires idle (low) priority + EcoQoS)
  SKIF_Util_SetProcessPowerThrottling (SKIF_Util_GetCurrentProcess ( ), 1);
  SetPriorityClass  (SKIF_Util_GetCurrentProcess ( ), IDLE_PRIORITY_CLASS);

  // Begin background processing mode
  SetThreadPriority (GetCurrentThread ( ), THREAD_MODE_BACKGROUND_BEGIN);

  // This will fail on older versions of Windows 11 which does not have nor use the HKCU\Control Panel\NotifyIconSettings registry key!

  // Set up the registry watch
  SKIF_RegistryWatch regWatch (HKEY_CURRENT_USER, LR"(Control Panel\NotifyIconSettings)");

  LSTATUS status  = regWatch.reset ( );
  bool    failing = false;

  // [Claude] Promote the icons once at start, and again after each change of the key.
  // [Claude] When the watch fails, report it once to the event log, and retry until it works again.
  while (true)
  {
    if (status != ERROR_SUCCESS)
    {
      if (! failing)
      {
        wchar_t wszMessage[128];
        swprintf_s (wszMessage, L"Watching the notification icon settings failed with error %ld; retrying every %lu seconds.",
                    status, RetryDelayMilliseconds / 1000);
        ReportToEventLog (EVENTLOG_WARNING_TYPE, wszMessage);
        failing = true;
      }

      Sleep (RetryDelayMilliseconds);
      status = regWatch.reset ( );
      continue;
    }

    if (failing)
    {
      ReportToEventLog (EVENTLOG_INFORMATION_TYPE, L"Watching the notification icon settings works again.");
      failing = false;
    }

    PromoteNotificationIcons ( );
    status = regWatch.waitForChange ( );
  }
}
