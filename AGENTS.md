# OpenHarmonicZ

Build a playable, original one-key instrument. The editable pitch timeline, audio and illuminated keyboard must agree. Give the musician a useful result from the first held note.

## Working here

- This is a Windows x64 VST3 project. From the repository root run `build.cmd` with MSVC, Desktop C++ tools and Windows SDK installed. The build runs the native smoke host. Keep generated files in build and dist.
- Keep Git local unless the owner requests a remote. Make focused commits with imperative subjects. Check the working tree before and after changes.
- Inspect build/tree.png and listen to dist/OpenHarmonic.wav after making sound or editor changes. The standalone test host runs against the actual compiled VST3. Separately verify discovery, automation and project recall in FL Studio when available. Never overwrite the user's song.
- Keep the class ID, numeric parameter IDs and saved-state format stable. Append new parameters after the existing nodes and migrate state explicitly. Keep the Steinberg notice with distributions.
- No locks, heap allocation, file access or GUI calls inside process or render. Precompute samples offline. Keep note events sample-offset aware and smooth continuous controls. Test silence, overlapping releases and extreme pitches at multiple rates.
- Keep all harmonic intervals relative to the played key. Share curve logic in src/tree.h. Preserve CC1 Growth, pitch bend and sustain. Keep the Legato key stack separate from Poly voices and editor audition.
- Use original synthesis and properly licensed material. Document sample provenance. Do not check in recordings, user projects or private references.
- Installation changes the shared VST3 directory. Use the installer only when requested. Close instances before updating the binary.
