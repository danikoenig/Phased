# Phased

Stereo-Phaser als Plugin (macOS Apple Silicon, VST3, Audio Unit, CLAP). Von Dani Koenig.

Signalweg: Ensemble > Phaser (4 Allpass-Stufen pro Seite) > Echo > Reverb > Mix

- **Rate** 0.05 bis 8 Hz
- **Color** mehr Feedback, tieferer und etwas langsamerer Sweep
- **Ensemble** String-Chorus vor dem Phaser
- **Width** Versatz des Sweeps zwischen links und rechts (0 bis 180 Grad)
- **Echo** Ping-Pong-Echo, mit **Echo Sync** im Tempo (3/16 links, 1/4 rechts), sonst 430 / 645 ms
- **Presets:** Init, Classic Strings, Wide Pad, Deep Space, Dry Phaser
- **Reverb** grosser Hall, 3 bis 14 Sekunden
- Phaser mit 4x Oversampling (2x ab 88.2 kHz), 64 Samples Latenz
- **Mix**, Fussschalter (Bypass), vier Themes (Klick auf die Kopfzeile)
- Mono- oder Stereo-Eingang, Stereo-Ausgang

Installation: siehe INSTALL.txt. Build: GitHub Actions (.github/workflows/build.yml).
Ein Release entsteht nur bei einem Tag `v*` oder mit `[release]` in der Commit-Nachricht.

Test des DSP-Kerns: `g++ -std=c++17 -O2 -o enginetest tests/EngineTest.cpp Source/Engine.cpp && ./enginetest`
