# MyShell

A customizable Windows context menu based on
[Nilesoft Shell](https://github.com/moudey/Shell), with third-party file-manager
integration and an optional Windows 11-style file-action toolbar.
<img width="1260" height="1519" alt="obrázok" src="https://github.com/user-attachments/assets/845ca82f-9f10-4085-865e-9bdab8c6b5f8" />


## Features

- Customize menu items, submenus, icons, and themes using NSS configuration.
- Capture file selections in applications that use Windows Shell context menus,
  including Total Commander, Everything, and EverythingToolbar.
- Support EverythingToolbar's deskband inside Explorer using the captured
  Shell selection when no Explorer folder view is available.
- Retain the original Explorer and taskbar integration, including compatibility
  with StartAllBack.
- Add an optional horizontal toolbar with **Cut, Copy, Paste, Rename, Delete**.
- Keep toolbar buttons compact and edge-aligned, with optional labels and
  separators; hidden labels become tooltips.
- Use the host's original file commands, clipboard behavior, and confirmation
  dialogs.
- Recognize the Windows 11 25H2+ context menu: renamed desktop commands keep
  their `id.*` bindings (`id.next_desktop_background`, `id.more_options`,
  `id.compressed`, `id.share`, `id.send_to`), and the new commands get their
  own identifiers and default images — `id.explore_background`,
  `id.learn_about_this_background`, `id.customize_menu`, `id.app_extensions`,
  `id.more_extensions`, `id.manage_extensions`, `id.compress_to`,
  `id.compress_to_zip`, `id.archive_zip`, `id.archive_7z`, `id.archive_tar`,
  `id.desktop_create_shortcut`, `id.more_actions`, `id.other_actions`,
  `id.organize`, `id.cloud_storage`, `id.compact_view`, `id.documents`.

Third-party integration depends on the host application, its menu implementation,
and the active configuration. Native tests do not replace interactive testing
across Windows versions and applications.

## Download and installation

1. Open [GitHub Releases](https://github.com/neradp/MyShell/releases).
2. Select a release and download **MyShell-vVERSION-x64.zip** from **Assets**
   (not the automatically generated source archives).
3. Extract the package to a permanent installation directory.
4. Use the included `shell.exe` manager to register `shell.dll`. Registration
   may require administrator privileges.
5. Restart Explorer and any applications that already loaded the previous DLL.

The package contains:

- `shell.dll`: the context-menu extension.
- `shell.exe`: the registration and management application.
- `shell.nss` and `imports`: the starter configuration and its dependencies.
- `LICENSE`: the license.

Initial releases are marked **Pre-release** while compatibility testing continues.

Back up your existing configuration before updating. Keep the complete import
tree when using a custom NSS configuration; replacing only `shell.nss` may leave
required imports missing.

A loaded DLL may be locked by Explorer or other applications. Close the affected
applications before replacing it, or restart Windows after updating.

## Configuration

Menu customization is defined in `shell.nss` and its imported NSS files.
If a custom configuration is already configured, edit that active configuration
rather than the starter file.

### Allow third-party applications

The starter configuration restricts customization to Explorer:

```nss
exclude.where = !process.is_explorer
```

Remove or adjust this condition in the `settings` block to allow other hosts.
For example, to allow Explorer, Total Commander, and Everything:

```nss
exclude.where = !process.is_explorer and
                !str.equals(process.name, ['TOTALCMD64', 'Everything'])
```

Exclusion controls menu customization; it does not prevent Windows from loading
the registered DLL into applications that use Shell components.

### Control which programs load Shell

Open `shell.exe` and select **Processes...**. The restriction is **off by
default**. To enable it, check **Allow Shell only in the listed programs**,
edit the list, and select **Save**.

- Enter one executable filename per line, including `.exe`. Matching is exact
  and case-insensitive; paths and wildcards are not supported.
- Explorer and `shell.exe` are always permitted. The initial editable list
  includes `TOTALCMD64.EXE`, `TOTALCMD.EXE`, and `Everything.exe`.
- Settings are per Windows user, stored as the `Policy` registry value under
  `HKCU\SOFTWARE\Nilesoft\Shell\Processes` (64-bit registry view). Use the manager
  as the same Windows account that runs the target applications.
- Disallowed hosts are rejected during DLL initialization, before Shell installs
  its hooks or loads configuration. Windows may briefly map the DLL first:
  this is not a security boundary and does not guarantee zero mapping.
- Already loaded DLLs remain loaded. Close/restart those applications before
  replacing the DLL. Permitted applications, including Explorer, can still lock it.
- The existing `disable\3rdparty` registry switch still takes precedence.
  NSS `exclude.*` settings also still apply to menus in permitted hosts.

The same dialog lists processes reported by Windows Restart Manager for the
registered context-menu DLL, or the DLL beside the manager if it is not
registered. It displays the inspected path and PIDs; **Refresh** updates the list.
This is diagnostic only: it never terminates processes or unloads modules.
Protected processes and permission limitations can prevent a complete list.
An unreadable or malformed process policy refuses initialization in third-party
hosts and reports a debugger diagnostic; Explorer and the manager remain usable.

### Enable the toolbar

Add this inside the existing `settings` block:

```nss
toolbar.enabled = true
```

The toolbar is disabled by default. It appears in suitable file, folder, drive,
and background menus when the host provides a recognized file action. It is
not added to taskbar, Start, or edit-control menus.

To show icons only, hide the labels under them:

```nss
toolbar.labels = false
```

Labels are shown by default. When they are hidden, the buttons become compact
squares, the toolbar row shrinks to fit the icons, and hovering over a button
shows its label as a tooltip instead. A `tip` configured for the underlying
action via `modify` takes precedence.

- Icons use NSS image definitions, theme colors, and `theme.image.size`.
- Buttons have a fixed width and stay aligned to the menu's leading edge as
  other items make the menu wider. Labels appear under each icon in a slightly
  smaller font, with vertical separators between buttons and a horizontal
  divider below the toolbar. Labels
  have room around the separators and wrap when needed; the row grows to fit
  their text. The divider keeps the theme's separator margin below it, and the
  button highlight stays clear of the vertical separators.
- Moving the mouse highlights the enabled button under the pointer.
- Hovering over a button shows a tooltip when the action has a configured
  `tip`, or its localized title when `toolbar.labels = false`.
- Use Up/Down to select the toolbar row, Left/Right to choose a button, and
  Enter to invoke it.
- Missing or disabled host actions are hidden, so the toolbar only takes up
  the space its usable buttons need. It is omitted when no action is usable.
- Actions in the main menu take precedence over submenu actions, including
  Everything's folder menu in the Path column.
- Matching native text commands are hidden while the toolbar is present.
  Custom commands and submenus are preserved.
- Set `toolbar.enabled = false` to restore the normal text-command behavior.

### Folder-specific menu items

Folder-specific menu configuration is opt-in. Add this inside the active
configuration's `settings` block:

```nss
local
{
    enabled = true
    depth = 3
}
```

When enabled, Shell searches for the nearest `shell.nss` in the context folder
and up to three parent folders. For a single selected folder, the search starts
inside that folder; for files and multiple selections it starts in their containing
folder. A depth of `0` checks only the starting folder; the maximum supported
depth is `32`. Search stops at the folder containing the active global
configuration, so the global `shell.nss` is never loaded a second time as a
local menu file.

The local file is a menu fragment: it may define `item`, `menu`, `separator`,
variables, and imports, but cannot change global settings, themes, or existing
system menu items. Keep in mind that local menu files can define commands.

Action recognition uses Shell's localized Windows menu-title mapping, not
hard-coded Slovak or English labels. Arbitrary host labels may not be recognized.
NSS rules that remove native actions or relocate them into custom submenus can
also prevent the toolbar from finding them. Keep the original actions in place
when using the toolbar; its duplicate filtering hides their text entries.

The icon row does not expose separate accessible button objects. For
screen-reader workflows, disable the toolbar and use the normal text commands.

## Build

The [Build workflow](.github/workflows/build.yml) runs on a Windows GitHub runner.
It restores native NuGet dependencies, builds the **release x64** DLL and manager,
runs native tests, and validates the portable package.

Builds run on pushes and pull requests to `main`, version tags matching `v*`,
or can be started manually from GitHub Actions. No local development tools are
required to use this workflow.

### Publishing a release

Push a new version tag pointing to the source revision to release:

```powershell
git tag v0.1.0
git push origin v0.1.0
```

Use a new version for each subsequent release. After the tagged build and tests
succeed, the release job packages the tested build as
`MyShell-v0.1.0-x64.zip` and publishes it to GitHub Releases as a pre-release.
Failed builds do not publish a release. Only the release job has repository
write permissions; ordinary builds retain read-only permissions.

For a local build, install Visual Studio C++ tools with the **v143 toolset**,
a Windows SDK, and NuGet. Run from a developer PowerShell:

```powershell
nuget restore .\src\Shell.sln -NonInteractive
msbuild .\src\Shell.sln /m '/t:dll;exe' /p:Configuration=release /p:Platform=x64
msbuild .\src\tests\SelectionTests.vcxproj /p:Configuration=release /p:Platform=x64
& .\src\tests\bin\selection-tests.exe
```

Product binaries are written to `src\bin`. The workflow builds the portable
package, not an MSI installer.

## Source layout

- [src/Shell.sln](src/Shell.sln): product solution.
- [src/dll](src/dll): menu rendering, selection capture, parser, and hooks.
- [src/exe](src/exe): registration and management application.
- [src/shared](src/shared): shared code and resources.
- [src/bin](src/bin): runtime configuration and product output directory.
- [src/tests](src/tests): native selection and toolbar tests.
- [.github/workflows/build.yml](.github/workflows/build.yml): x64 CI build.

## Troubleshooting

- **Changes do not appear:** verify the active NSS configuration and restart
  applications that loaded an older DLL.
- **A third-party menu remains unchanged:** check `exclude.where` and confirm
  the application uses Windows Shell context menus.
- **Toolbar buttons are missing:** check whether the host provides enabled
  actions and whether NSS rules removed or relocated the original commands.
- **Configuration fails to load:** check imports and `shell.log` next to the
  registered DLL.

## License and attribution

MyShell is based on Nilesoft Shell. See [LICENSE](LICENSE) for license terms.
Third-party selection support includes an adapted implementation inspired by
[moudey/Shell#797](https://github.com/moudey/Shell/pull/797).
