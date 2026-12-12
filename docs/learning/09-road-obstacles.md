# Road obstacles and signs
Deck-side collision compares the player's vertical interval with the deck slab when entering its footprint. Pillar entry uses an axis-aligned footprint and vertical overlap. These are discrete tests, not swept capsule collision. Nearby signs use projected screen labels; they do not yet have occlusion or textured faces.
Remaining: route realignment, junction meshes, ramps, earthworks, guardrail collision, dynamic GPU lighting and graphical runtime verification.
