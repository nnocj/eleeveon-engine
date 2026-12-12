# 20 — Pedestrian navigation
Road-relative distance is measured in metres; road coordinates are converted using Terrain::scale. Agents follow offset polylines, reverse at endpoints, and reject blocked steps. This is not a connected navigation graph or a crossing system.
