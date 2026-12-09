# Building the Windhawk branch

## Local x64 compile

The mod is compiled by Windhawk's Clang/MinGW toolchain in C++23 mode. The official Windhawk development guide describes that toolchain and notes that the exact editor flags are available in compile_flags.txt.

Install Windhawk on a Windows x64 machine and make sure its development tools are installed. Open PowerShell in the repository root and run:

    powershell -ExecutionPolicy Bypass -File .\scripts\build-windhawk.ps1

When Windhawk is installed somewhere non-standard, pass its root directory:

    .\scripts\build-windhawk.ps1 -WindhawkRoot 'D:\Apps\Windhawk'

The script reads the mod ID, version, and linker libraries from the source manifest. It uses the installed Compiler\bin\clang++.exe, compiler include directory, and matching Engine\<version>\64\windhawk.lib. It builds an x64 DLL under build\windhawk-check\ and prints its SHA-256 hash. The generated DLL is ignored by Git.

This is a compile check, not an installation step. Do not load the resulting DLL into your everyday desktop as a first test. Review compiler warnings/errors first, then use a Windows VM or Sandbox with Windhawk installed.

## Windhawk editor alternative

You can also open the source in Windhawk's mod editor and use its Compile command. Windhawk documents Ctrl+B as the editor compile shortcut in the legacy editing environment. Use the editor's own compile log as the authoritative result for that environment.

## Required Windows runtime validation

A successful compile does not verify behavior. Test in a disposable Windows VM/Sandbox:

1. Notification permission: allow, deny, dismiss, grant later in Windows Settings, revoke while running, and shut down while the prompt is open.
2. Ensure the prompt appears once and the overlay remains responsive while it is open.
3. Verify notification polling starts only when access is allowed and stops when permission is revoked.
4. Check clean shutdown and restart after each permission state.
5. Confirm no unexpected network requests while idle; test disabled weather and Shazam.
6. Check audio capture lifecycle, especially that the visualizer stops capturing when it is not visible.

Record the source commit, Windows version, Windhawk version, compiler output, and DLL SHA-256 for every test run.

## CI boundary

The GitHub Actions workflow runs source-contract tests on Ubuntu. It does not have Windhawk's compiler, headers, or engine import library and does not compile the Windows DLL. The PowerShell script is the next build gate until a Windows runner with a controlled Windhawk toolchain is configured.
