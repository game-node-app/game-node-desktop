# License and asset inventory

Application code: GPL-3.0-only, copyright GameNode contributors. The full license
is in `../LICENSE`.

GameNode artwork: GPL-3.0-only, attribution **GameNode**. The project owner chose
GPLv3 for the wordmark and application icon on 2026-11-04, separately from the
code license. Distribute `LICENSE` and this attribution with copies.

| Asset | Provenance | License / attribution |
| --- | --- | --- |
| `packages/uikit/assets/gamenode-logo.svg` | Exact Figma Version 3.0 export, group `I4330:1986;4111:5253` | GPL-3.0-only / GameNode |
| `packages/gamenode/assets/gamenode.png` | Existing mobile application icon, `game-node-clients/apps/mobile/assets/android/icon/drawable-xxxhdpi-icon.png` | GPL-3.0-only / GameNode |
| `packages/uikit/assets/Roboto-Variable.ttf` | Google Fonts `ofl/roboto/Roboto[wdth,wght].ttf`, unmodified variable font including weights 400/500/600/700 | OFL-1.1 / The Roboto Project Authors |

`assets.json` records immutable download URLs and SHA-256 hashes. The complete
font copyright and SIL Open Font License accompany it in `Roboto-OFL-1.1.txt`.
Roboto retains its upstream license independently of the code and artwork.
The wordmark's intrinsic 72.8:28 aspect ratio must be preserved.

`THIRD-PARTY-NOTICES.txt` has the notices of the libraries inside wgpu-native. The other bundled parts are
in `packages/gamenode/assets/notices.txt`. The app shows both files in Settings, About.

The definitions of the emulators (`packages/emulation/*.json`) come from facts in the definitions of Playnite and
the find rules of ES-DE. Both are MIT; their notices are in `Playnite-MIT.txt` and `ES-DE-MIT.txt`, and About shows them.

`gamenode-romhash` has the libraries of `packages/romhash/third_party`. Their notices are in `romhash-libraries.txt`,
and About shows them.

The Windows package includes Ludusavi v0.32.1 and a pinned primary manifest at
revision `b58576fb97d128089fc3017033d8b9aff695465d`. Their MIT notices are retained in
`Ludusavi-MIT.txt` and `Ludusavi-manifest-MIT.txt`, and shown in About. Release URLs
and SHA-256 inputs are recorded in `packaging/windows/backup-inputs.json`;
`backup-assets/build-inputs.json` records the digests actually packaged. The helper
is distributed with the application and never downloaded at runtime.

The Linux package includes umu-launcher 1.4.4, which starts Windows programs with
Proton. It is GPL-3.0-only; its license text is in `umu-GPL-3.0.txt`, and its
source is <https://github.com/Open-Wine-Components/umu-launcher>. The release URL
and SHA-256 input are recorded in `packaging/linux/umu-inputs.json`. The program
is distributed with the application and never downloaded at runtime.
