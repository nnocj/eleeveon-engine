# Labadi Animals & Wildlife — Asset Pack 007

This pack contains actual, individual 256x256 RGBA PNG files and a 4-frame horizontal spritesheet for each animal. The sprites are original procedural *prototype* illustrations rather than finished naturalistic wildlife paintings.

## Install

Extract this ZIP at the root of your `eleeveon-worlds-labadi` project, keeping the `assets/objects/animals/` folders.

## Usage

Read `animals.catalog.json`. Each character folder includes frames `*_00.png` through `*_03.png` and `*_walk.png` (1024x256, four frames horizontally). All face right. Flip horizontally in the renderer for left-facing movement. Use animation at around 5 fps as a starting point.

Sprites are **not yet hooked up to v0.5**. To see them in-game, an animal entity and sprite renderer will need to load the PNGs, place animals in suitable biomes and animate their movement. This is the next integration phase.

## Style and limitations

These are illustrative stylized top-down/three-quarter assets with approximate anatomy. Actual animal locomotion, ecosystems, collisions, sounds, life cycles and realistic scale will be implemented separately. No wildlife species or habitat should be implied by this artwork alone.
