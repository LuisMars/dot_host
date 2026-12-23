# Contributing to Dot Host

Start from `develop` and open a focused pull request against that branch. Describe the problem, your change, and what you tested. For significant changes, open an issue first. Keep credentials, private URLs, serial numbers, real Wi-Fi QR codes and personal data out of reports and test fixtures.

Use English and [Kode's contribution conventions](https://github.com/kodediy/.github/blob/main/CONTRIBUTING.md). Use a short branch name such as `fix/stop-server` or `feat/status-view`. Use a commit subject such as `fix(host): Stop serving when the address changes` and explain the reason in the body. Keep versioned source on `main`.

## Checks

1. Build from the repository root with ESP-IDF 6.1.1 and run `python3 tests/check_firmware.py`. Check [ram_budget.txt](ram_budget.txt) with the pinned SDK's `tools/check_ram.sh build/dot_host.elf ram_budget.txt`.
2. Run `./test.sh` and the [browser checks](README.md#tested). Include simulator previews for UI changes and identify how they were produced. Verify a replacement website contains only public files.
3. For the [Kode catalog checks](https://github.com/kodediy/kode-apps/blob/main/RULES.md), use a clean checkout named `dot_host`, KodeOS's `kappdata.py`, the SDK at the pinned release, the SDK releases list and a Gitleaks history scan using the catalog configuration. Keep generated files out of the source tree or under `build/`.
4. Record any hardware tests separately. Before a catalog submission, replace the three simulator previews with real 410 × 502 captures from `kcli.py screenshot`, check joining, stopping, sleep and reconnection on a board, and run `test component=mem` after the heaviest use. Review the official ownership and submission requirements.

## Licensing

Only submit work you have permission to share. Contributions are under GPL-3.0-or-later with the [additional permission](NOTICE.md#additional-permission-under-gnu-gpl-version-3-section-7) for covered ST libraries. Document the origin, licence and changes for any reused code. Keep third-party notices with it. See [NOTICE.md](NOTICE.md) before sharing builds.
