# AGENTS.md

MicroSIP 3.23.7 — a MFC SIP softphone, packaged so that one clone builds the
executable. The application sources are upstream; everything else in this
repository exists to make `build\build.ps1` work end to end.

## Setup and build commands

There is exactly one supported build path. Do not hand-roll `msbuild`
invocations for third-party libraries — the pipeline handles the CRT, the
include paths and the install layout.

```powershell
.\build\build.ps1                              # everything
.\build\build.ps1 -Step check                  # toolchain check only
.\build\build.ps1 -Step prepare                # unpack + stage + config_site.h
.\build\build.ps1 -Step thirdparty -Platform x64 -Configuration Debug
.\build\build.ps1 -Step pjproject              # the pjproject library (all platforms)
.\build\build.ps1 -Step app -Platform x64
.\build\build.ps1 -Platform x64 -Configuration Release
```

Switches: `-Platform x64|Win32|All`, `-Configuration Debug|Release|All`,
`-NoSsl` (no TLS backend), `-BuildSslWin32`, `-Force` (ignore the cache).

Requirements: Visual Studio 2022/2026 with "Desktop development with C++"
**including MFC**, Windows 10 SDK, Strawberry Perl (OpenSSL), git-lfs.

## Project layout

- `build\` — the pipeline: `build.ps1`, `steps\00-check-toolchain.ps1` … `steps\04-app.ps1`, `stub\chkstk_ms.c`, `vs\` (upstream property sheets)
- `third_party\src\` — source archives, tracked with git-lfs
- `third_party\lib\` — build output only: the pjproject and helper archives the
  pipeline produces. Nothing in there is vendored.
- `third_party\pj\`, `third_party\pjsip\`, … — the pjproject headers, flattened (upstream layout)
- `third_party\LICENSES\` — the licence of every vendored dependency
- `tools\` — verification scripts; **not** part of the build
- `BUILD.md` — provenance, measurements, every trap that was solved
- `microsip.vcxproj`, `mainDlg.*` — the application

## Generated files — never edit, never commit

These are produced by the pipeline and are git-ignored:

```
third_party\pj\config_site.h          (written by steps\01-prepare.ps1)
third_party\opus\include\  third_party\bcg729\include\
third_party\SQLiteCpp\SQLiteCpp\  third_party\openssl\
build\work\
```

`pj\config_site.h` is **generated twice** — once for the application
(`third_party\pj\`) and once for the pjproject build tree — and the two files
must stay byte-identical. Change the generator (`steps\01-prepare.ps1`), never
the output.

## Rules that break the build if you ignore them

- **CRT must match the configuration.** Debug uses `/MTd`, Release uses `/MT`,
  for *every* third-party archive. Mixing them yields `LNK4098` plus a set of
  `LNK2019` errors that point at the wrong symbol.
- **Third-party archives live in `third_party\<lib>\<Platform>\<Configuration>\`.**
  The shared `third_party\lib\` is searched *before* the per-platform folders —
  never put an architecture-specific archive there. A 32-bit `opus.lib` there
  breaks the x64 link with unresolved `opus_*` symbols.
- **The Win32 build has neither Opus nor TLS.** OpenSSL is built for x64 only, so
  the Win32 pjproject is compiled without a TLS backend; `config_site.h` guards
  `PJ_HAS_SSL_SOCK` and `PJMEDIA_HAS_OPUS_CODEC` with `#if defined(_M_X64)`.
  Both platforms link the library that `steps\03-pjproject.ps1` builds — there
  is no vendored prebuilt one, so the application and the library always come
  from the same pjproject release.
- **The toolset must be overridden.** Upstream's property sheet hardcodes
  `v140`, which no longer ships. The pipeline passes
  `/p:BuildToolset=<detected>` (`v143` / `v145`).
- **`microsip.vcxproj` is CRLF, without a BOM.** Edit it byte-wise (a script that
  reads and writes raw bytes), never with a text editor that rewrites the
  encoding. (`mainDlg.h` is CRLF too, but without a BOM as well; only the
  `*.cpp` application sources carry one — see the next rule.)
- **`mainDlg.h` carries a local patch; upstream does not.** Upstream binds the
  pjproject static library by name and hardcodes the **32-bit** artefact. The
  repository makes that selection architecture aware (`_M_X64` →
  `libpjproject-x86_64-x64-vc14-*.lib`) and adds `#pragma comment(lib,
  "opus.lib")`. Overwriting `mainDlg.h` with an upstream copy silently pulls in
  `libpjproject-i386-…-Static.lib`; the linker then reports `LNK4272` and a
  flood of unresolved `pjsua_*` symbols that have nothing to do with the code.
  When updating from an upstream release, re-apply this block.
- **The vendored pjproject is 2.17 — the version upstream MicroSIP 3.23.x
  ships.** pjproject 2.15 renamed the compile-time constant
  `PJMEDIA_AUD_MAX_DEVS` to `PJMEDIA_AUD_DEV_MAX_DEVS` (both 64); 2.17 defines
  the new name natively in `pjmedia-audiodev/config.h`, so `config_site.h` must
  **not** alias it — an alias would point at a constant that no longer exists
  and the build fails. See `BUILD.md` §14.
- **Source files must keep their UTF-8 BOM.** The machine's ANSI code page is
  936 (GBK). MSVC reads a BOM-less file as ACP, so the `·` (U+00B7) and `–`
  (U+2013) literals in `mainDlg.cpp` are mis-decoded and `C4819` is emitted.
  Upstream 3.23.7 ships `mainDlg.cpp` without the BOM; put it back.
- **`const.h`, `global.cpp`, `global.h`, `mainDlg.cpp`, `settings.cpp` and
  `settings.h` carry local patches too** - they implement the self-hosted update
  check described below (`_GLOBAL_UPDATE_URL`, the `updatesUrl` ini key,
  `strictTls` and the JSON response parsing). Copying an upstream release over
  them silently reverts the check to `http://update.microsip.org/softphone-update.txt`
  and to ignoring every certificate error. Merge them instead of overwriting; the
  patch lives in `CheckUpdates` / `OnUpdateCheckerLoaded`.
- **Upstream 3.23.7 renamed the dialog classes and their files.** `CmainDlg` became
  `MainDlg`, `Preview` became `PreviewDlg` (`Preview.cpp/h` -> `PreviewDlg.cpp/h`),
  `Transfer` became `TransferDlg` (`Transfer.cpp/h` -> `TransferDlg.cpp/h`), and
  `lib\VisualStylesXP.*` was dropped. The project file lists `MainDlg.cpp` while
  the file on disk is still `mainDlg.cpp` - Windows is case-insensitive, so that links.

## Update check — self-hosted JSON endpoint

The upgrade check no longer talks to upstream's plain-text endpoint. It queries
a self-hosted CDN over **HTTPS** and parses **JSON**.

- Endpoint: `https://cdn18.air32.cn/files/public/microsip/update.json`
  (`_GLOBAL_UPDATE_URL` in `const.h`). A machine can override it with the ini
  key `[Settings] updatesUrl`.
- The request appends `version`, `client`, `lang`, `type` (and `lite` for
  non-video builds) as query parameters, so the server may answer with a
  different package per client.
- The response is UTF-8 JSON, see `update.json.sample`:

```json
{
  "version": "3.23.6",
  "url": "https://cdn18.air32.cn/files/public/microsip/3.23.6.zip",
  "notes": "free-form release notes"
}
```

- The download link must be **https** and either on the **same host as the
  check URL** or under `*.microsip.org`; anything else is dropped.
- Versions are compared segment by segment as integers, so `3.23.10` is newer
  than `3.23.9`. Upstream used `inet_addr()` for this, which silently failed
  for anything that was not a plain dotted quad.

### `strictTls`

`URLGetAsync()` gained a `strictTls` flag. Upstream ignored **every**
certificate error on HTTPS requests (`SECURITY_FLAG_IGNORE_CERT_CN_INVALID`,
`..._DATE_INVALID`, `..._UNKNOWN_CA`, `..._WRONG_USAGE`, `..._REVOCATION` in
`global.cpp`), so an https request proved nothing — any self-signed
certificate was accepted. The update check now passes `strictTls=true` so the
response that decides "download and run this installer" is validated against
the Windows trust store.

The other caller — the users directory — keeps the permissive behaviour on
purpose, because it is commonly pointed at an internal server with a
self-signed certificate.

The CDN certificate is issued by Let's Encrypt and rotates every 90 days, so
**do not** pin the certificate thumbprint here; a pin would expire on its own.

## Testing and verification

There is no unit-test framework. Verification is script based:

```powershell
.\tools\verify-manifest.ps1                                   # SHA-256 of the vendored archives
.\tools\verify-app.ps1 -Exe .\x64\Release\microsip.exe        # starts the app, checks window/threads/db
.\tools\verify-openssl.ps1 -Configuration Debug                # static OpenSSL self test
.\tools\verify-tls.ps1 -Configuration Debug                     # real SIP-over-TLS transport
.\tools\verify-pjproject-provenance.ps1 `
    -UpstreamRoot .\build\work\pjproject-2.17 -HeaderTree .\third_party
```

After touching the pipeline or the project file, rebuild **and** run
`verify-app` plus `verify-tls`. A build that links is not proof that the
binary works.

## Code style

- MFC / Win32 C++, MSVC, Unicode
- Match the surrounding file: the application sources use the author's
  formatting, the pipeline scripts use 4-space indent and
  `Write-Ok` / `Write-Note` / `Write-Miss` for step output
- Comments explain *why*, especially around the traps listed above
- Keep `BUILD.md` in sync when a build behaviour changes

## Commits and branches

- Branch from `main`; do not push straight to it
- Conventional commits: `feat:`, `fix:`, `docs:`, `chore:`
- Remotes: `gitee` (`git@gitee.com:wendal/microsip.git`) is the primary one,
  `origin` (`git@github.com:wendal/MicroSIP.git`) is a backup
- The seven archives in `third_party\src\` are **git-lfs** objects — keep the
  `.gitattributes` rules intact

## Security

- Never commit credentials, tokens or `.env` files
- The OpenSSL build uses `no-shared no-module no-tests no-legacy`; the provider
  archives are merged into `libcrypto.lib` so the single
  `#pragma comment(lib, "libcrypto")` in pjlib keeps working
- The executables statically link the CRT and import **no** `msvcrt*.dll` /
  `ucrtbase.dll` — keep it that way (check with `dumpbin /dependents`)
