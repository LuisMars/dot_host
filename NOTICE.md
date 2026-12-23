# Dot Host notices

Dot Host is an independent application by [LuisMars](https://github.com/LuisMars). The application and website are distributed under [GNU GPL version 3 or later](LICENSE). The additional permission for RFAL and the ST25R3916 driver in the original notice below applies to Dot Host's own GPL code too. The software comes without warranty.

## Origins and changes

- On 23 December 2026 the [Kode app template](https://github.com/kodediy/kode-app-template/tree/482456a05f6d5ab8406b3e01cec6b02da4cdd570) build was adapted for the dot_host project, with its own version, SDK dependencies, network settings, application, icon, tests and embedded website. The internal RAM budget adapts the [SDK v0.1.5 budget](https://github.com/kodediy/kode-sdk/blob/v0.1.5/tests/target/ram_budget.txt) for the display task.
- The GUI task and simulator follow patterns from [Dot Reader](https://github.com/LuisMars/dot-reader) and [Hue Dot](https://github.com/LuisMars/hue-dot). The HTTP server and website are specific to Dot Host. The project includes no astronomy catalogue, AstroHopper code or artwork.
- The build fetches [ESP-IDF components](dependencies.lock), [Kode SDK v0.1.5](https://github.com/kodediy/kode-sdk/blob/v0.1.5/NOTICE.md) and [LVGL](https://github.com/lvgl/lvgl). Third-party software, fonts and other assets retain their own licences. Review the SDK notice for QP/C, fonts, artwork and STMicroelectronics code.

## Sharing changes

Keep the licence, copyright notices, additional terms and warranty disclaimer. Mark changes and their dates. For a firmware download, supply the matching Corresponding Source under [GPL section 6](https://www.gnu.org/licenses/gpl-3.0.html#section6), including required dependency sources and build scripts. Record the revision, toolchain, resolved configuration and any required installation information. The dependency list alone is insufficient. Supply the applicable third-party notices and terms, including [SLA0051](https://github.com/kodediy/kode-sdk/blob/v0.1.5/components/kdrv/rfal/LICENSE.txt) if the build uses the covered ST libraries.

Kode, Kode Dot, kodeOS and Kody are trademarks of Kode. Product references describe compatibility. Kode has no role in maintaining or endorsing this project. Follow [Kode's trademark guidelines](https://github.com/kodediy/.github/blob/main/TRADEMARKS.md) when naming a fork or distributing artwork.

## Original template notice

## The code of Kode

Copyright (C) 2026 Kode.

This program is free software: you can redistribute it and/or modify it under the terms of the GNU General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for more details.

The file `LICENSE` holds the full text of the GNU General Public License, version 3.

### Additional permission under GNU GPL version 3 section 7

If you modify this Program, or any covered work, by linking or combining it with the RF Abstraction Layer (RFAL) and the ST25R3916 driver of STMicroelectronics (or a modified version of those libraries), containing parts covered by the terms of the STMicroelectronics SLA0051 licence, the licensors of this Program grant you additional permission to convey the resulting work. Corresponding Source for a non-source form of such a combination shall include the source code for the parts of RFAL and of the ST25R3916 driver used as well as that of the covered work.

If you change the code of Kode, you can remove this permission from your version. Section 7 of the GNU General Public License allows this.

### Trademarks, under GNU GPL version 3 section 7(e)

This licence gives no right to use the names Kode, Kode Dot, kodeOS and Kody, or the character Kody, as trademarks. `TRADEMARKS.md` in the repository `kodediy/.github` says how you can use them.

## An app that starts from this template

Your app is your code. The SDK that it links is GPL-3.0-or-later, so your app is too. The SDK's NFC is built on RFAL: give your own code the same additional permission, as this file does, so that your app can be shared with RFAL in it.

## The SDK

The SDK is not in this repository: the ESP-IDF component manager downloads it when you build. Its `NOTICE.md` says which licence applies to each of its parts.
