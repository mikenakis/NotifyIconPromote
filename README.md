# Notification Icon Promoter

A tiny background program for Windows 11 that keeps new notification icons (tray icons) visible on the taskbar, instead of letting Windows hide them in the overflow area behind the "^" arrow.

This is a fork of [Aemony/NotifyIconPromote](https://github.com/Aemony/NotifyIconPromote), maintained by Michael Nakis. This repository is claude-first.

## Why Windows needs it

Windows 11 hides the icon of every application that adds one to the notification area, and has no setting to show all icons, unlike earlier versions of Windows, which had "Always show all icons and notifications on the taskbar". Some applications even come back hidden after each update, because Windows registers the updated application as a new icon.

## What it does

Windows keeps one registry key per notification icon under `HKCU\Control Panel\NotifyIconSettings`. The DWORD value `IsPromoted` of that key decides where the icon goes: 1 shows it on the taskbar, 0 hides it in the overflow, and a new icon has no `IsPromoted` value at all, so it is hidden.

The program sets `IsPromoted` to 1 in every key that has no `IsPromoted` value, once when it starts and again whenever the registry key changes. It never touches a key whose `IsPromoted` is already set, so an icon that you switch off in Settings → Personalization → Taskbar → Other system tray icons stays hidden.

It costs practically nothing: it sleeps until Windows notifies it of a change in the registry key, and it runs in [Efficiency Mode](https://devblogs.microsoft.com/performance-diagnostics/reduce-process-interference-with-task-manager-efficiency-mode/), at idle priority, in background processing mode.

If watching the registry key fails, the program writes a warning to the Application log of Windows and retries every 10 seconds, and writes an information entry once it works again. The event source is not registered, so Event Viewer shows each message after a note that the description of the event cannot be found.

It has no window and no icon of its own. It needs a recent Windows 11; it does not work on Windows 11 21H1, which has no `NotifyIconSettings` key.

## Installation

1. Download `NotifyIconPromote.exe` and `NotifyIconPromote.exe.sha256` from the [latest release](https://github.com/mikenakis/NotifyIconPromote/releases/latest), and put them in a folder of your choice.
2. Optionally, check the download (see "Verifying a release" below).
3. Start `NotifyIconPromote.exe`. It runs hidden in the background; a second copy started while one runs exits at once.
4. To start it at every sign-in, open `shell:startup` in File Explorer and put a shortcut to `NotifyIconPromote.exe` there.

To stop it, end the process `NotifyIconPromote.exe` in Task Manager. To uninstall it, also delete the shortcut and the folder.

## Verifying a release

The releases of the original repository cannot be traced to its source code: it has no CI/CD, its release files are built on the PC of its author and uploaded by hand, without checksums, and the files of its release 1.6 were replaced three days after the release was published. None of this means that those files are malicious; it means that a user has to trust them blindly. Making the releases traceable is the main reason for this fork.

Every release of this fork is built on a GitHub-hosted Windows runner by the [Build workflow](.github/workflows/build.yml), from the tagged commit, and comes with:

* the SHA-256 checksum of the executable, which `sha256sum -c NotifyIconPromote.exe.sha256` checks;
* a [build attestation](https://docs.github.com/en/actions/security-for-github-actions/using-artifact-attestations), signed by GitHub, which states that this exact file was built by this workflow from that commit, and which this command checks:

  ```
  gh attestation verify NotifyIconPromote.exe --repo mikenakis/NotifyIconPromote
  ```

The workflow also stamps the version of the tag into the executable, where the file properties show it.

## Changes from the original

* The releases are built and attested on GitHub, as described above.
* Only the standalone program is kept; the per-user service and its installer are removed.
* The program no longer exits silently when watching the registry key fails; it reports the failure to the event log and retries.
* The project builds only for 64-bit Windows, links only the libraries that the program uses, and no longer links MFC, which it never used.
* Unused code is removed.

## Credits

* Written by [Aemony](https://github.com/Aemony), under the MIT license (see [LICENSE](LICENSE)).
* The original was inspired by [win11-all-icons-on-taskbar](https://github.com/Liub0myr/win11-all-icons-on-taskbar) by Liub0myr.
