Ecology-driven procedural generation (UE 5.9)

Runtime biome regions combine world-simulation vegetation health, corruption and moisture with a configurable 1–5 grid of forest ecology site samples. The bounded result scales native PCG Surface Sampler density on a per-region duplicate of the authored graph. The shared Data Asset graph is never mutated.

Regions refresh on a configurable cadence (default 60 seconds) and regenerate only when density changes by at least the configured threshold (default 0.10). This coalesces simulation changes and avoids rebuilding graphs every ecology tick. This is regional density control, not per-point metadata blending or continuous morphing of existing instances.

Forest site samples expose biome corruption, vegetation health and a bounded vegetation-density response. Manual HISM forest generation uses that response for tree scale and ground-vegetation probability; rock placement deliberately remains independent of vegetation health so geology does not disappear with a damaged forest.

Run HauntedKingdom.Ecology.Biome.PCGDensityRespondsToLivingWorld in UE 5.9. Pair a biome PCG region with a matching forest ecology region, accelerate simulation, inspect density regeneration logs, verify the source graph remains unchanged, and profile PCG regeneration cost before using frequent refreshes in large production regions. Remote CI is not a substitute for UHT, UE compilation or PIE.