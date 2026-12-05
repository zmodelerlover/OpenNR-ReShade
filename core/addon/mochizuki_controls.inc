// What mochizuki.inc sends the runtime each frame: its controls and the network the frames ask for.
// Included inside neural.cpp's anonymous namespace, by mochizuki.inc.

// The model's controls, from the same settings the danielblnc runtime reads: it is the same
// network, so Structure, Tone, Skin, Style, the character mask and the per-pass profiles mean the
// same. They go to the runtime's RenoDX stage (reno_*), which the runtime always runs and which
// composes the picture itself, so Intensity and Colour go there too. mochizuki's own rows of the table
// (the Style grade, Passes (fast), the OPTIMIZED networks' levels) are its own keys, as in the OptiScaler
// fork; every other field of the stage stays at the runtime's defaults, as the fork leaves them. A runtime
// from before reads only the struct's front. Sent only on a change.
void MzSendControls() {
    if (mz.setControls == nullptr)
        return;
    MochizukiNrControls c = mz.defaults;
    c.struct_size = sizeof c;
    const PassTune first = TuningFor(0);
    c.local_structure = first.structure;
    c.local_tone = first.tone;
    c.skin_structure = first.skin;
    c.automatic_mask = g.settings.autoMask.load() != 0 ? 1u : 0u;
    c.style = static_cast<uint32_t>(std::clamp(g.settings.style.load(), 0, 2));
    // Encoding 0 hands the network the game's own sRGB values; 1 and 2 hand it linear light.
    c.linear_input = g.settings.encoding.load() == 0 ? 2u : 1u;
    for (UINT i = 1; i < State::kMaxPasses; ++i) {
        const PassTune t = TuningFor(i);
        MochizukiNrPassControls& p = c.pass[i - 1];
        p.used = 1;
        p.style = c.style;
        p.intensity = c.intensity;
        p.local_tone = t.tone;
        p.local_structure = t.structure;
        p.skin_structure = t.skin;
        p.automatic_mask = c.automatic_mask;
    }
    const float intensity = std::clamp(g.settings.intensity.load(), 0.0f, 2.0f);
    c.renodx = 1;
    c.reno_nr_enabled = 1;
    c.reno_intensity = intensity;
    c.reno_style = c.style;
    c.reno_local_tone = std::clamp(first.tone, 0.0f, 2.0f);
    c.reno_local_structure = std::clamp(first.structure, 0.0f, 2.0f);
    c.reno_skin_structure = std::clamp(first.skin, -1.0f, 1.0f);
    c.reno_auto_mask = c.automatic_mask;
    c.reno_passes = static_cast<uint32_t>(std::clamp(g.settings.passes.load(), 1, 3));
    c.reno_color_strength = std::clamp(g.settings.colourStrength.load(), 0.0f, 1.0f);
    // On Encoding 0 the frame arrives as 8-bit sRGB (MzToSdr); said outright all the same.
    c.reno_source_encoding = g.settings.encoding.load() == 0 ? 1u : 2u;
    // A later pass follows pass 1 unless it has a profile of its own (or the taper gives it one). Pass 1's
    // Local tone is then the stage's on every pass, as RenoDX does it, where danielblnc gives later ones 0.
    struct Pass {
        uint32_t *follow, *style, *mask;
        float *intensity, *tone, *structure, *skin;
    } later[] = {
        {&c.reno_pass_follow_0, &c.reno_pass_style_0, &c.reno_pass_auto_mask_0,
         &c.reno_pass_intensity_0, &c.reno_pass_local_tone_0, &c.reno_pass_local_structure_0,
         &c.reno_pass_skin_structure_0},
        {&c.reno_pass_follow_1, &c.reno_pass_style_1, &c.reno_pass_auto_mask_1,
         &c.reno_pass_intensity_1, &c.reno_pass_local_tone_1, &c.reno_pass_local_structure_1,
         &c.reno_pass_skin_structure_1},
    };
    for (UINT i = 1; i < State::kMaxPasses && i <= std::size(later); ++i) {
        const PassTune t = TuningFor(i);
        const Pass& p = later[i - 1];
        *p.follow = g.settings.passOverride[i].load() || g.settings.passTaper.load() ? 0u : 1u;
        *p.style = c.style;
        *p.mask = c.automatic_mask;
        *p.intensity = intensity;
        *p.tone = std::clamp(t.tone, 0.0f, 2.0f);
        *p.structure = std::clamp(t.structure, 0.0f, 2.0f);
        *p.skin = std::clamp(t.skin, -1.0f, 1.0f);
    }
    c.style_grade = g.settings.mzStyleGrade.load() ? 1u : 0u;
    c.style_grade_accel = g.settings.mzStyleGradeAccel.load() ? 1u : 0u;
    c.optimized_layers = static_cast<uint32_t>(std::clamp(g.settings.mzOptimizedLayers.load(), 0, 3));
    c.small_optimized_layers = static_cast<uint32_t>(std::clamp(g.settings.mzSmallOptimizedLayers.load(), 0, 3));
    c.reno_passes_mode = g.settings.mzFastPasses.load() ? 1u : 0u;
    c.reno_fast_method = static_cast<uint32_t>(std::clamp(g.settings.mzFastMethod.load(), 0, 4));
    c.reno_fast_interleaved_passes = static_cast<uint32_t>(std::clamp(g.settings.mzInterleavedPasses.load(), 2, 8));
    c.reno_fast_interleaved_preset = static_cast<uint32_t>(std::clamp(g.settings.mzInterleavedPreset.load(), 1, 2));
    if (mz.sentValid && std::memcmp(&c, &mz.sent, sizeof c) == 0)
        return;
    if (mz.setControls(mz.session, &c) != LMXXF_NR_OK) {
        MzSay("SetControls");
        return;
    }
    mz.sent = c;
    mz.sentValid = true;
    static const char* const kMethods[] = {"extrapolation", "feedback", "hybrid", "edit strength", "interleaved"};
    Log("mochizuki: controls style %u, intensity %.2f, colour %.2f, structure %.2f, tone %.2f, skin %.2f, mask %u, "
        "passes %u, source %s, grade %u (closed form %u), fast passes %s, optimized layers %u, small optimized "
        "layers %u",
        c.reno_style, static_cast<double>(c.reno_intensity),
        static_cast<double>(c.reno_color_strength), static_cast<double>(c.reno_local_structure),
        static_cast<double>(c.reno_local_tone), static_cast<double>(c.reno_skin_structure),
        c.reno_auto_mask, c.reno_passes, c.reno_source_encoding == 1 ? "SDR" : "linear", c.style_grade,
        c.style_grade_accel, c.reno_passes_mode == 0 ? "off" : kMethods[c.reno_fast_method], c.optimized_layers,
        c.small_optimized_layers);
    if (c.reno_passes_mode != 0 && c.reno_fast_method == 4)
        Log("mochizuki: interleaved %u passes, preset %u", c.reno_fast_interleaved_passes,
            c.reno_fast_interleaved_preset);
}

// The network the frames ask for, as the OptiScaler fork's MochizukiFrame does. CC_SILVER_AARDWOLD_OPTIMIZED
// (MochizukiInt4) runs as ACO's machine code only and is made from the 310.8 model, so it takes that model with it;
// CC_SMALL_FP8_OPTIMIZED (MochizukiExperimental) is the new model's, ACO only as well. The runtime checks the card
// and the files and says in its log what it ran instead. A change rebuilds the network.
uint32_t MzFrameFlags() {
    const bool aco = g.settings.mzAco.load();
    const bool int4 = g.settings.mzInt4.load() && aco;
    const bool original = int4 || g.settings.mzOriginalModel.load();
    const bool experimental = !original && g.settings.mzExperimental.load() && aco;
    return (int4 ? LMXXF_NR_FRAME_FLAG_INT4 : 0u) | (original ? LMXXF_NR_FRAME_FLAG_ORIGINAL_MODEL : 0u) |
           (experimental ? LMXXF_NR_FRAME_FLAG_EXPERIMENTAL : 0u);
}

// What the session runs, for the panel: the RX 7000 or RX 6000 network, and the OPTIMIZED network with its level
// (MochizukiNrInfo's fields from 0.1.0; a runtime before them leaves them 0).
void MzNetworkStatus(const MochizukiNrInfo& info, PanelStatus& st) {
    st.mochizukiNetwork = info.network;
    st.mochizukiInt8 = info.rdna2_int8 != 0;
    st.mochizukiExperimental = info.experimental;
    st.mochizukiOptimized = info.optimized;
}

// The same in the log, once a frame has run on it and whenever it changes.
void MzNetworkLog(const MochizukiNrInfo& info) {
    static uint32_t said = UINT32_MAX;
    const uint32_t now = info.network | info.rdna2_int8 << 4 | info.experimental << 8 | info.optimized << 12;
    if (info.building != 0 || info.frames == 0 || now == said)
        return;
    said = now;
    static const char* const kNetworks[] = {"the FP8 one (RX 9000)", "the RX 7000 one (FP16)",
                                            "the RX 7000 one (FP16, ACO)", "the RX 6000 one"};
    static const char* const kLevels[] = {"", "Quality", "Balanced", "Performance", "Ultra Performance"};
    Log("mochizuki: network %s%s%s%s%s%s", kNetworks[std::min(info.network, 3u)],
        info.network == 3 ? (info.rdna2_int8 ? " in INT8" : " in FP16") : "",
        info.experimental != 0 ? ", CC_SMALL_FP8_OPTIMIZED " : "",
        info.experimental != 0 ? kLevels[std::min(info.experimental, 4u)] : "",
        info.optimized != 0 ? ", CC_SILVER_AARDWOLD_OPTIMIZED " : "",
        info.optimized != 0 ? kLevels[std::min(info.optimized, 4u)] : "");
}

// Foveated NR's grid at the network's extent, as the OptiScaler fork's FoveationGrid: none with NrFoveation 0, a preset
// at 1 to 3, the four NrFoveation* values at 4. `changed` when it is not the last frame's, which the log says and the
// history starts over for.
foveation::Grid MzFoveation(bool& changed) {
    const int mode = g.settings.foveation.load();
    foveation::Grid grid{g.netWidth, g.netHeight, g.netWidth, g.netHeight};
    if (mode > 0) {
        foveation::Params params = foveation::Preset(mode);
        if (mode >= 4)
            params = {g.settings.foveationCentreWidth.load(), g.settings.foveationCentreHeight.load(),
                      g.settings.foveationFalloff.load(), g.settings.foveationEdge.load()};
        grid = foveation::MakeGrid(g.netWidth, g.netHeight, params);
    }
    // Off at both ends is no change: the frames then run as they did without foveation.
    changed = !(grid == mz.fovGrid) && (grid.Active() || mz.fovGrid.Active());
    if (grid == mz.fovGrid)
        return grid;
    if (grid.Active())
        Log("mochizuki: foveated NR, the network at %ux%u for %ux%u (%.0f%% of the pixels; edge density %.2f x %.2f)",
            grid.workWidth, grid.workHeight, grid.width, grid.height, 100 * grid.Share(), static_cast<double>(grid.x.e),
            static_cast<double>(grid.y.e));
    else if (changed || mode > 0)
        Log("mochizuki: foveated NR off at %ux%u", grid.width, grid.height);
    mz.fovGrid = grid;
    return grid;
}
