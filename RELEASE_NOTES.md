Phased 1.5.1: stereo phaser by Dani Koenig.

### v1.5.1
- **Level match:** at Mix 100 % the effect is now as loud as the original within about 1 dB, with Color on (was up to +2.5 dB louder), Ensemble on and any Echo and Reverb setting. Measured with the F9 reference loops
- **Fix:** NaN or Inf at the input no longer poisons the plug-in permanently (it was silent until a restart or Erase). Such samples are now treated as silence

### v1.5.0
- 4-stage stereo phaser with Rate, Color and Width, 4x oversampled
- Ensemble string chorus, ping pong echo (tempo sync), big reverb
- Five presets, four themes
- macOS Apple Silicon: VST3, Audio Unit, CLAP, Standalone
