<!-- agents-md-meta
module: tdegraphics
tree: main/core/tdegraphics/AGENTS.md
dependencies: tde-cmake, tdelibs
consumers: 2
-->

# AGENTS.md — tdegraphics

## Purpose

`tdegraphics` groups the graphics applications and libraries of the Trinity
Desktop Environment: viewers and editors (`kview`, `kuickshow`, `kolourpaint`,
`kcoloredit`, `ksnapshot`, `kruler`, `kpovmodeler`, `tdeiconedit`), document and
fax viewers (`kdvi`, `kghostview`, `kpdf`, `kfax`, `kfaxview`), the `ksvg` SVG
library, scanner support (`libkscan`, `kooka`), `kamera`, `kgamma` and the
`tdefile-plugins` file-type plugins. The graph records 2 direct consumers, so the
exported libraries (`kscan`, `poppler-tqt`, `tdemultipage`), the installed headers
and the `tdefile_*` plugin names are downstream contracts.

## Role in the TDE source tree

This repository is `main/core/tdegraphics`; this guide is
`main/core/tdegraphics/AGENTS.md`. Parent folder guide:
[main/core/AGENTS.md](../AGENTS.md). Authoritative graph:
[main/.metadata/tde_module_dependencies.json](../../.metadata/tde_module_dependencies.json).

The direct dependencies are [tde-cmake](../../dependencies/tde-cmake/AGENTS.md),
which supplies the CMake macros (`tde_add_library()`, `tde_add_kpart()`,
`tde_create_handbook()`), and [tdelibs](../tdelibs/AGENTS.md), which supplies the
link targets such as `tdeio-shared`, `tdeparts-shared`, `tdeui-shared` and
`tdeutils-shared`. The graph records 2 direct consumers,
[koffice](../../applications/office/koffice/AGENTS.md) and
[tellico](../../applications/office/tellico/AGENTS.md). Inside the module, `kooka` links
`kscan-shared` from `libkscan`, and `kdvi` and `kfaxview` import `kviewshell`.

## Layout

- [CMakeLists.txt](CMakeLists.txt) is the only top-level build file. It reads
  `TDEVersion`, includes `TDEMacros` and `TDESetupPaths`, declares the `WITH_*` and
  `BUILD_*` options, includes [ConfigureChecks.cmake](ConfigureChecks.cmake) and adds
  component directories with `tde_conditional_add_subdirectory()`. Two directories
  have their own conditions: `kghostview/dscparse` (for `tdefile-plugins/ps`) and
  `kviewshell` (for `kdvi` and `kfaxview`). Its comment naming `kfax` is stale.
- [ConfigureChecks.cmake](ConfigureChecks.cmake) finds TQt and TDE and checks
  FreeType and fontconfig. Components with their own library needs carry their own
  checks, for example [libkscan](libkscan/ConfigureChecks.cmake) (SANE) and
  [poppler-tqt](tdefile-plugins/dependencies/poppler-tqt/ConfigureChecks.cmake) (poppler).
- [config.h.cmake](config.h.cmake) is the template for the generated `config.h`.
  [CMakeL10n.txt](CMakeL10n.txt) takes the POT source from the sibling `tde-i18n` tree.

Component directories, each built through its `CMakeLists.txt`:

- Viewers and documents: `kview/`, `kuickshow/`, `kdvi/`, `kghostview/` (with
  `dscparse/`), `kpdf/` (`xpdf/`, `core/`, `ui/`, `conf/`, `shell/`), `kfax/`,
  `kfaxview/` (with `libkfaximage/`), `kviewshell/` (with `plugins/djvu/`) and `ksvg/`.
- Editors and utilities: `kolourpaint/`, `kcoloredit/`, `ksnapshot/`, `kruler/`,
  `tdeiconedit/`, `kpovmodeler/`. Devices and settings: `libkscan/`, `kooka/`,
  `kamera/`, `kgamma/`.
- `tdefile-plugins/`: one directory per format, plus `dependencies/poppler-tqt/`,
  added only with `WITH_PDF`.
- `doc/`: DocBook handbooks and `man/` pages, added only with `BUILD_DOC`.
- `translations/desktop_files/`: translatable desktop-file material; CMake does not name it.
- `admin/` is the shared-helper submodule declared in [.gitmodules](.gitmodules). It
  is empty in this checkout, and no CMake file refers to it.

Not the build recipe: the autotools files ([Makefile.am.in](Makefile.am.in),
[Makefile.cvs](Makefile.cvs), [configure.in.in](configure.in.in), the per-component
`Makefile.am` files) and directories with no CMake file, such as
`ksvg/plugin/backends/agg/` and `kview/modules/scale/`.

Documentation: [README](README) is historical (Qt 3.3.x, `--enable-debug`, a `debian/`
reference); [INSTALL](INSTALL) is generic GNU autotools text; [ChangeLog](ChangeLog)
holds 1998 entries; [Mainpage.dox](Mainpage.dox) is referenced by no CMake file. Current
notes: [kviewshell/DESIGN](kviewshell/DESIGN) and [RETURNED_ITEMS](tdefile-plugins/RETURNED_ITEMS).
Per-component `ChangeLog` and `NEWS` files are history; `TODO` and `BUGS` files are not guidance.

Licensing: [COPYING](COPYING) (GPL) and [COPYING-DOCS](COPYING-DOCS) (GFDL 1.2);
components add their own, such as [libkscan/COPYING.LIB](libkscan/COPYING.LIB) (LGPL).

Deliberately absent: no `.gitignore`, no `debian/` or spec file (packaging lives in
the separate `packaging` repository), no `.tdescminfo`, no CI configuration, no
linter or formatter configuration, and no CTest registration.

## Build and verify

Build with CMake through the TDE macro package, out of the source tree:
`configure_file( config.h.cmake config.h @ONLY )` writes `config.h` into the binary
directory; with no `.gitignore`, in-source output would show up as untracked files.

With no options set, no component directory is added: `BUILD_ALL` and
`WITH_ALL_OPTIONS` are OFF, and each `BUILD_<component>` defaults to `BUILD_ALL`.
Select components individually, such as `BUILD_KVIEW`, or set `BUILD_ALL`.

Optional `WITH_*` features are `WITH_PAPER` (kpdf), `WITH_TIFF`
(`tdefile-plugins/tiff`), `WITH_OPENEXR` (`tdefile-plugins/exr`) and `WITH_PDF`
(`tdefile-plugins/pdf` and `poppler-tqt`). `ksnapshot` reads `WITH_XEXT`, which the
top-level file does not declare, so pass it explicitly to enable the Xext check.
Exact distribution flags come from `debian/rules` in the separate `packaging`
repository, not from this module.

Libraries use `tde_add_library()` as `SHARED`, `STATIC` or `STATIC_PIC`; targets are
named `<name>-shared` and `<name>-static`, as in `kviewshell-static`. Shared and module
links get `-Wl,--no-undefined`. Threaded TQt variants and the renamed tools `tqmake`,
`tqmoc` and `tquic` belong to the TQt module, reached through tdelibs; nothing here
names them.

There is no test suite. Nothing calls `enable_testing()`, `add_test()` or
`tde_add_check_executable()`, so there is no `check` target. `ksvg/test/external`
builds two separate executables, `svgdisplay` and `printnodetest`, not CTest cases.
Verify a change by building the affected option and its in-module users: `libkscan`
with `BUILD_KOOKA`; `kviewshell` with `BUILD_KDVI` and `BUILD_KFAXVIEW`; `dscparse`
with `BUILD_TDEFILE_PLUGINS` and `BUILD_KGHOSTVIEW`; `poppler-tqt` with `WITH_PDF`;
and `config.h.cmake` with every component that reads the changed define.

## Conventions

- Names follow existing patterns: `tdefile_<format>` for file-type plugins,
  `tdeio_kamera`, `kcm_<name>` for settings modules, `kview_<name>plugin` for kview
  modules, and `<app>part` or `lib<app>part` for KParts (keep the form in use).
  [kview/modules/NAMING](kview/modules/NAMING) describes libtool `.la` names that the
  CMake targets no longer use.
- Keep `tde_add_library()` `VERSION` values and exported target names stable: `kscan`
  1.0.0, `kfaximage` 1.0.0 (shared), `ksvg` 0.0.1, and 0.0.0 for `poppler-tqt`,
  `tdemultipage`, `kghostviewlib`, `kpovmodeler`, `kimageviewer` and `text2path`.
  Exports come from `tde_install_export()` in `libkscan`, `poppler-tqt` and `kviewshell`.
- Installed headers are public API: `poppler-qt.h`, the `kviewshell` headers
  (including `tdemultipage.h`), the `ksvg` headers, `libtext2path-0.1` and
  `kfaximage.h`. Change them deliberately.
- A new component adds a `BUILD_<NAME>` option and a `tde_conditional_add_subdirectory()`
  line in the top-level file, its own `CMakeLists.txt`, and a line in
  [doc/CMakeLists.txt](doc/CMakeLists.txt) if it ships a handbook. A new file-type
  plugin also updates [RETURNED_ITEMS](tdefile-plugins/RETURNED_ITEMS).
- CMake files keep the GPL >= 2 header block; preserve each source file's license notice.
- Never commit generated `config.h`, `poppler-tqt.pc` (from
  [poppler-tqt.pc.cmake](tdefile-plugins/dependencies/poppler-tqt/poppler-tqt.pc.cmake)),
  moc and ui output, object files or build directories. Nothing is ignored by Git
  here, because there is no `.gitignore`.
- Do not add packaging metadata or historical notes, and do not treat the autotools
  files or old docs as the build reference.

## Dependencies

This module directly depends on the following TDE modules:

- [tde-cmake](../../dependencies/tde-cmake/AGENTS.md)
- [tdelibs](../tdelibs/AGENTS.md)

Read each dependency guide listed above before working in this repository. Then follow the dependency links inside those guides and continue recursively until the whole dependency chain has been reviewed.

Authoritative dependency graph: [main/.metadata/tde_module_dependencies.json](../../.metadata/tde_module_dependencies.json).
