# RIFT WARDEN — Audio Production Plan v1

## Sole audio owner

**VentuSample** is the exclusive owner of original music creation, sound design, sample provenance, DSP, mixing, offline print and the bounded game-audio PCM runtime. No audio engine, sampler, codec or DSP module is to be added to Rift Warden, HopeYouRise, DAK or DIND. DAK owns the physical output-device/session host; it submits the rendered PCM buffers to the device.

All score and sound assets must be produced with VentuSample's internal or repository-resident tools. **Suno is disabled for this project**: no calls, generated assets, imported drafts or external Suno references.

## Creative brief

An original dark medieval-fantasy score for the Court of Unfinished Stories:

- low bowed strings and restrained brass for the Warden's monumental presence;
- frame drums, low toms and metallic strikes for physical combat weight;
- plucked/struck medieval timbres for the court's fairy-tale strangeness;
- a narrow choral/organ-like harmonic bed for the Rift, used sparingly;
- clear rhythmic and spectral space for telegraphs, parries, counters and impacts.

The score should feel ancient, physical and unsettling, with an occasional strange or dryly whimsical turn. Avoid generic sci-fi pulses, orbital sweeps or shield hums.

This is a **new RIFT WARDEN cinematic/fantasy profile to author in VentuSample**. The VentuSample repository already documents deterministic composition/sample generation, independent seeded random domains, offline print, quality analysis and a bounded game-audio runtime; this does not prove that a ready-made medieval-fantasy preset or a RIFT WARDEN master already exists.

## Music layers

1. **Court theme:** sparse motif and low drone; establishes the arena.
2. **Examination:** measured pulse, low strings and restrained percussion.
3. **Fracture:** add a second rhythmic layer and harsher bowed/metallic textures.
4. **Last Warden:** increase harmonic tension and rhythmic commitment without masking attack tells.
5. **Final sequence:** remove density before the confirmed final strike, then resolve the central motif.
6. **Victory / defeat / retry:** short transitions that preserve the musical identity and do not loop abruptly.

Every loop must be seam-tested. Phase transitions must be musically aligned without delaying or changing simulation ticks.

## Sound cue groups

- arena ambience and Rift presence;
- Warden telegraph families;
- physical weapon swing/contact;
- ordinary and perfect Parry;
- Slip/Pivot/Rift Shift;
- Counter and boss stagger;
- phase transition and armour fracture;
- player damage, defeat and Warden defeat;
- menu/confirmation UI.

The stable semantic IDs live in `audio/cues.v1.json`. Asset paths, sample handles and decoded PCM pointers are resolved inside VentuSample/host content management and are never embedded in simulation events.

## Reproducible production recipe

For every sound or music print, preserve:

- VentuSample source commit, generator/DSP version and creative profile version;
- explicit master seed, variation index and seed-stream derivation version;
- source-material fingerprints and rights/provenance status;
- tempo, meter, key/scale, duration, sample rate, channel count and render settings;
- master/stem hashes, render receipt and quality-analysis report.

Use VentuSample's documented independent seed domains so adding a noise variation cannot silently change pitch, pattern or timing streams. A seed alone is not a cross-CPU bit-identical render guarantee; record the engine version and print receipt.

## Export and runtime

- Preferred approved master handoff: WAV PCM24, 48 kHz, stereo (subject to final listening and measurement review).
- Keep editable stems and a manifest for music; use short, bounded one-shots for moment-to-moment combat cues.
- VentuSample's game-audio runtime is caller-owned and bounded: 64 voice slots, 8 buses, 256 queued commands and render blocks up to 2,048 frames. Its callback contract forbids allocation, blocking locks, file I/O and device I/O.
- The host must separately validate device negotiation, callback deadline, underruns and output conversion.
- DIND may align picture/shot events with approved sound cues or final approved mix files; it must not render or process the game's audio.

## Current delivery status

**Design/contract only. No RIFT WARDEN music master, stem pack or SFX bank is claimed as rendered or validated in this repository yet.** The next concrete audio task is to implement the custom fantasy score profile and cue assets inside VentuSample, print deterministic takes, measure them, then integrate approved assets through the cue identifiers.
