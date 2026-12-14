#pragma once

struct PhasedPreset
{
    const char* name;
    float rate; bool color, ensemble; float width, echo, reverb, mix; bool sync;
};

inline constexpr PhasedPreset phasedPresets[] =
{
    //  Name               Rate   Color  Ens.   Width  Echo   Reverb  Mix    Sync
    { "Init",             0.40f, true,  false,  50.0f, 30.0f, 50.0f, 100.0f, true },
    { "Classic Strings",  0.40f, true,  true,   50.0f, 45.0f, 70.0f, 100.0f, true },
    { "Wide Pad",         0.25f, true,  true,  100.0f, 35.0f, 55.0f, 100.0f, true },
    { "Deep Space",       0.15f, true,  true,   80.0f, 55.0f, 90.0f, 100.0f, true },
    { "Dry Phaser",       0.60f, true,  false,  40.0f,  0.0f,  0.0f, 100.0f, true },
};
