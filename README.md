# 五行效果器 (WuXing Effect) — Cantonese Guitar Talkbox & Miku Stomp VST3/AU

> ☀ 早安・平安喜樂・五行調和・彈奏順利・夾Band大吉 ☀

A dual-mode Cantonese vocal guitar stompbox plugin (**VST3** for Windows & macOS, **AU** for macOS) that transforms your guitar into speaking or singing the Five Elements in **Cantonese**:

| Element | Cantonese (Jyutping) | IPA | Acoustic Articulation |
| :--- | :--- | :--- | :--- |
| **金** | `gam1` | `/kɐm˥/` | Velar `/k/` burst → open `/ɐ/` → bilabial nasal `/m/` closure |
| **木** | `muk6` | `/mʊk̚˨/` | Nasal `/m/` → rounded `/ʊ/` → clipped checked `/k̚/` stop (入聲) |
| **水** | `seoi2` | `/sɵy˧˥/` | Crisp `/s/` sibilant → `/ɵy/` front-rounded diphthong glide |
| **火** | `fo2` | `/fɔː˧˥/` | Breathy `/f/` fricative → resonant open `/ɔː/` vowel |
| **土** | `tou2` | `/tʰou˧˥/` | Aspirated `/tʰ/` burst+breath → `/ou/` back-rounded diphthong |

## Controls
- **八卦羅盤 5-Way Switch (`金 木 水 火 土`)**: Click any medallion (or click the center `五行` Taiji hub to cycle).
- **發聲模式 (`喉管 TALKBOX` / `初音 MIKU`)**:
  - **喉管 Talkbox**: Feeds your real guitar signal (with internal harmonic pre-exciter) through the Cantonese formant vocal tract. Works on bends, vibrato, and full chords.
  - **初音 Miku**: Real-time YIN monophonic pitch tracking drives a bright Rosenberg glottal vocal synth with blooming vibrato & Korg-Miku-style register shifting.
- **輸入增益 (`Input Gain`)**: `-12 dB` to `+24 dB` input drive for gate & pitch tracking.
- **語速連發 (`Speed`)**: `0%` = One-Shot per pick attack; `3%–100%` = rhythmic syllable repeats (`1.15–7.5 Hz`) while sustaining a note (active in Repeat trigger mode).
- **觸發模式 (`連發 REPEAT` / `感應 AUTO`) + 感應靈敏 (`Sensitivity`)**:
  - **感應 Auto**: Auto-wah style input-attack trigger — every pick attack above the **Sensitivity** threshold fires the next word once, with pick velocity dynamically opening vocal brightness.
  - **連發 Repeat**: Triggers on attack and repeats at the **Speed** rate while sustaining.
- **選字模式 3-Way Toggle (`Word Order`)**:
  1. **旋鈕 Selected**: Speaks whichever element the central 五行 rotary switch points to.
  2. **順序 Sequence**: Steps through `金 → 木 → 水 → 火 → 土` and repeats on every attack (or every Speed repeat).
  3. **隨機 Random**: Picks a fresh random element from `金木水火土` on every trigger (avoiding immediate duplicates).
- **回音仙氣 (`Echo`)**: One-knob warm analog-style stompbox echo (`335 ms` BBD low-pass feedback delay).
- **乾濕比例 (`Dry / Wet`)**: Blend between dry guitar (`0%`) and full 五行 voice (`100%`).
- **輸出音量 (`Output Vol`)**: `-24 dB` to `+12 dB` with soft safety limiting.
- **開運啟動 (`Bypass`)**: True-bypass stompbox switch.

## Building for Windows & macOS

### Option A: Automated Cloud Build (Recommended — zero local toolchain needed)
Push this repository to GitHub and run the included **GitHub Actions** workflow (`.github/workflows/build.yml`). It automatically builds and uploads:
- `WuXing-Effect-Windows-VST3` (`WuXing Effect.vst3`)
- `WuXing-Effect-macOS-Universal-VST3-AU` (`WuXing Effect.vst3` + `WuXing Effect.component` for Apple Silicon & Intel)

### Option B: Build Locally
Requires CMake 3.22+ and Xcode (macOS) or Visual Studio 2022 (Windows).

**macOS (Universal arm64 + x86_64 VST3 & AU):**
```bash
cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --target WuXingEffect_VST3 WuXingEffect_AU
```
Install by copying:
- `build/WuXingEffect_artefacts/Release/VST3/WuXing Effect.vst3` → `~/Library/Audio/Plug-Ins/VST3/`
- `build/WuXingEffect_artefacts/Release/AU/WuXing Effect.component` → `~/Library/Audio/Plug-Ins/Components/`

**Windows (x64 VST3):**
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target WuXingEffect_VST3
```
Install by copying `build\WuXingEffect_artefacts\Release\VST3\WuXing Effect.vst3` → `C:\Program Files\Common Files\VST3\`.
