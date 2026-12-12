# Labadi Asset Pack 006 — People & Characters

16 stylized, diverse character prefabs (predominantly Black cast) with 4 directions × 4 animation frames = **256 individual transparent PNG frames**, plus **16 transparent spritesheets**.

- Each standalone frame is 256×256 RGBA.
- The 1024×1024 `spritesheet.png` has directions arranged in rows: **down, left, right, up**; animation frames arranged in columns (0–3).
- See `people.catalog.json` for all IDs, paths, roles, FPS, foot anchor, collision radius and preliminary world scale.
- Animations are simple procedural pose changes; not hand-animated production-quality walk cycles.
- No gameplay code is replaced. Copy folder into `assets/objects/people`. Existing game will still need sprite-loader/NPC renderer integration.
- Names are prefab identifiers, not official Labadi narrative-character identities.

## Loading a sheet with raylib

```cpp
Texture2D tex = LoadTexture("assets/objects/people/residents/resident_01/spritesheet.png");
int row = 0;     // down, left, right, up
int frame = 1;   // 0,1,2,3
Rectangle src{ float(frame*256), float(row*256), 256.f, 256.f };
Rectangle dest{ playerX-28, playerY-78, 56, 56 }; // adjust visual scale/anchor in actual game
DrawTexturePro(tex, src, dest, Vector2{0,0}, 0, WHITE);
// Remember UnloadTexture(tex) on exit; cache per character prefab, not per NPC.
```

For actual world positions use catalog anchors and your camera transform rather than the illustrative destination rectangle above.
