# 五行 — 5 Elements (Cantonese Guitar Talkbox & Vocal Synth VST3/AU)

> 《古本粵韻發聲經》・金木水火土・音律調和

A dual-mode Cantonese vocal guitar effect plugin (**VST3** for Windows & macOS, **AU** for macOS) dressed in a distressed 1,000-year-old ancient Chinese scripture (*古籍經書*) faceplate with vintage guitar chicken-head knobs. Transforms your guitar into speaking or singing the Five Elements in **Cantonese**:

| Element | Cantonese (Jyutping) | IPA | Acoustic Articulation |
| :--- | :--- | :--- | :--- |
| **金** | `gam1` | `/kɐm˥/` | Velar `/k/` burst → open `/ɐ/` → bilabial nasal `/m/` closure |
| **木** | `muk6` | `/mʊk̚˨/` | Nasal `/m/` → rounded `/ʊ/` → clipped checked `/k̚/` stop (入聲) |
| **水** | `seoi2` | `/sɵy˧˥/` | Crisp `/s/` sibilant → `/ɵy/` front-rounded diphthong glide |
| **火** | `fo2` | `/fɔː˧˥/` | Breathy `/f/` fricative → resonant open `/ɔː/` vowel |
| **土** | `tou2` | `/tʰou˧˥/` | Aspirated `/tʰ/` burst+breath → `/ou/` back-rounded diphthong |

## Controls
- **Central 五行相生相剋 5-Way Chicken-Head Rotary Switch (`木 火 土 金 水`)**: Turn the center chicken-head pointer knob or click any element medallion.
- **Double-Click Any Chicken-Head Knob**: Opens an inline editor to type exact values (`dB`, `%`, or `Hz`).
- **發聲 Voice Mode (`喉管 TALKBOX` / `人聲 VOCAL SYNTH`)**:
  - **喉管 Talkbox**: Feeds your real guitar signal (with internal harmonic pre-exciter) through the Cantonese formant vocal tract. Works on bends, vibrato, and full chords.
  - **人聲 Vocal Synth**: Real-time YIN monophonic pitch tracking drives a bright Rosenberg glottal vocal synthesizer with blooming vibrato & vocal register shifting.
- **選字模式 Word Order (3-Way Toggle)**:
  1. **一・旋鈕 Selected**: Speaks whichever element the central rotary switch points to.
  2. **二・順序 金木水火土**: Steps through `金 → 木 → 水 → 火 → 土` and repeats on every attack or sustain repeat.
  3. **三・隨機 Random**: Picks a fresh random element from `金木水火土` on every trigger (no back-to-back duplicates).
- **觸發 Trigger (`連發 REPEAT` / `感應 AUTO`) + 感應靈敏 (`Sensitivity`)**:
  - **感應 Auto**: Auto-wah style input-attack trigger — every pick attack above the Sensitivity threshold fires a word once, with pick velocity dynamically opening vocal brightness.
  - **連發 Repeat**: Triggers on attack and repeats at the **Speed** rate while sustaining.
- **輸入增益 (`Input Gain`)**: `-24 dB` to `+24 dB` input drive.
- **輸出增益 (`Output Gain`)**: `-24 dB` to `+24 dB` output level with soft safety limiting.
- **語速連發 (`Speed`)**: `0%` = One-Shot per pick attack; `3%–100%` = `1.15–7.5 Hz` sustain repeat.
- **回音仙氣 (`Echo`)**: One-knob warm analog-style stompbox echo (`335 ms` low-pass feedback delay).
- **乾濕比例 (`Dry / Wet`)**: Seamless blend from `0%` dry guitar to `100%` full 5 Elements voice.

## Building for Windows & macOS

### Option A: Automated GitHub Actions Build
Push this repository to GitHub to automatically build and upload:
- `5-Elements-Windows-VST3` (`5 Elements.vst3`)
- `5-Elements-macOS-Universal-VST3-AU` (`5 Elements.vst3` + `5 Elements.component` for Apple Silicon & Intel)

### Option B: Build Locally
Requires CMake 3.22+ and Xcode (macOS) or Visual Studio 2022 (Windows).

**macOS (Universal arm64 + x86_64 VST3 & AU):**
```bash
cmake -B build -G Xcode -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release --target FiveElements_VST3 FiveElements_AU
```

**Windows (x64 VST3):**
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target FiveElements_VST3
```
