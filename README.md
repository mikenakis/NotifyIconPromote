# Notification Icon Promoter

## About this fork

This is a fork of [Aemony/NotifyIconPromote](https://github.com/Aemony/NotifyIconPromote) by Michael Nakis. This repository is claude-first.

### Why it exists

The main reason for this fork is that the releases of the original repository cannot be traced to its source code:

* The original repository has no CI/CD. Its release files are built on the PC of the author (the installer script refers to paths such as `D:\Development\NotifyIconPromote\…`) and uploaded by hand.
* The releases come with no checksums and no build attestations, so nobody can check that a downloaded executable was built from the published source code.
* The files of release 1.6 were replaced on 2025-07-17, three days after the release was published, to remove the dependency on the Visual C++ Redistributables. Nothing records what changed in the binaries apart from that note.

None of this means that the original binaries are malicious; the source code is short and harmless. It only means that a user has to trust the binaries blindly.

### What this fork changes

* The [Build workflow](.github/workflows/build.yml) builds the standalone executable on a GitHub-hosted Windows runner on every push to `main`.
* Pushing a tag makes the workflow publish a GitHub release with the executable, its SHA-256 checksum and a [build attestation](https://docs.github.com/en/actions/security-for-github-actions/using-artifact-attestations). The attestation is signed by GitHub and states that this exact file was built by this workflow from the tagged commit. To check a downloaded executable:

  ```
  gh attestation verify NotifyIconPromote.exe --repo mikenakis/NotifyIconPromote
  ```

* The standalone project no longer links MFC statically. The code does not use MFC, and leaving MFC out means the build does not depend on MFC being installed on the runner.
* Only the standalone executable is built and released. The service and its installer are left as they are in the original.

The first release of this fork is 1.6.1. Its code is the same as that of release 1.6 of the original, apart from the MFC setting.

## Original README

This is a Windows service/standalone tool that auto-promotes all newly registered and unconfigured notification icons to be visible by default in the Windows 11 notification area. This somewhat emulates the behavior of `Always show all icons and notifications on the taskbar` from prior Windows versions, but also allows for individual apps to be toggled if so desired (through the Settings app in Windows).

This is the app for you if you:

* Prefer to have new notification icons automatically be visible by default.
* Have disabled the `Hidden icon menu` but want to ensure that only select icons are hidden -- not new notification icons that may appear.
* Use an app that regularly sees updates that are registered as a new notification icon, meaning it is constantly moved back to the `Hidden icon menu` after each update (e.g. Discord and other apps like that).

Note that the app requires a somewhat newer version of Windows 11, and *does not work on Windows 11 v21H1.*

## Two solutions

The tool is provided in two forms: as a [per-user service](https://learn.microsoft.com/en-us/windows/application-management/per-user-services-in-windows) and as a standalone executable.

* The service solution supports shared machines as the tool is installed as a per-user service that starts alongside Windows for all current and future users and is the recommended solution. This however requires administrative privileges to install. Users can control the behavior through the `Notification Icon Promoter` app in their start menu.

* The standalone executable is the original legacy solution that consists of an extremely tiny executable with no visual or user-facing parts. This is currently *not* provided through an installer, and the user have to manually configure it to auto-start alongside Windows and setting it up for any new users on the system.

## Notes

* The tool only affects unconfigured apps; it does not touch any notification icons the user have already modified the behaviour of through the Settings app in Windows.
* It also have no performance impact to speak of as it uses registry change notifications to only run when Windows detects that a completely new notification icon have appeared, or the user toggles the visibility of an existing icon.
* Finally it makes use of [Efficiency Mode](https://devblogs.microsoft.com/performance-diagnostics/reduce-process-interference-with-task-manager-efficiency-mode/) and thread background processing mode to further ensure the app never interferes with any foreground activity.

## Installation

1. Go to the [Releases](https://github.com/Aemony/NotifyIconPromote/releases/latest) page.
2. Download the installer `NotifyIconPromote_Setup.exe` and run it to install the service based solution.
3. Once the installer has finished, restart the system to finalize the install.
   * This is required to start up the per-user service that the installer created.
4. Note the following:
   * The service runs hidden in the background with no visual indicators.
   * Run the `Notification Icon Promoter` app to enable/disable the automatic promotion of new icons.
     * Note that any existing icons must be controlled through Windows:
         Settings -> Personalization -> Taskbar -> Other system tray icons

## Credits

* Inspired by Liub0myr's [win11-all-icons-on-taskbar](https://github.com/Liub0myr/win11-all-icons-on-taskbar).
* [Microchip icon](https://www.iconfinder.com/icons/6380/chip_memory_microchip_processor_ram_icon) is copyright (c) Alessandro Rei and licensed under [GPL-3.0](https://www.gnu.org/licenses/gpl-3.0.html)
