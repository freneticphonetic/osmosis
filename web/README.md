# OS/mosis in the browser

Enable Settings → Pages → Source → GitHub Actions, then run **OS/mosis browser build** from Actions. The workflow builds and verifies the native guest in QEMU, builds v86_64 at pinned revision `7f56102f19054d2fba042870647fd6cc0f7ea2f7`, and tests actual guest serial output and an independent echo utility under Node WASM before deployment. This is not a browser UI test; browser compatibility remains experimental.

The static site loads the existing Multiboot ELF32 wrapper containing the native x86-64 kernel. No server-side execution or network relay is required. The console sends complete command lines by default. Opt-in Direct keystroke mode forwards printable keys, Escape, arrows and control keys as serial input for raw-mode programs; it is not a full VT terminal emulator. The terminal must still be put into raw mode by the guest program. The emulator is BSD-2-Clause licensed; upstream source: https://github.com/portlandhodl/v86_64. Firmware and other upstream component licenses must be retained as applicable.

Expected site: https://freneticphonetic.github.io/osmosis/ after successful deployment.
