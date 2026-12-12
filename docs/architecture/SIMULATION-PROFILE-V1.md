# Simulation profile v1
Executable schema: `engine/src/simulation/Simulation.cpp`.
Files: UTF-8 key=value, one entry per line; full-line # comments; comma lists; whitespace trimmed; optional UTF-8 BOM. IDs are lowercase ASCII single segments (letters, digits, hyphen, underscore; start with a letter; max 64). `extends` refers to another .cfg in the same directory. Child overrides a complete field, including lists. Duplicate and unknown keys, invalid types, missing required fields, cycles and depth >16 are errors. Max file size 64 KiB. This is a trusted local configuration format, not a sandbox for untrusted packages.

| Key | Type | Rule |
|---|---|---|
| schema_version | integer | 1 |
| name | text | nonempty |
| scope | text | standalone or universe |
| universe | text | valid ID, required only for universe |
| backend | text | registered application backend ID |
| mode | text | headless or graphical |
| tick_hz | integer | 1–1000; applies to fixed-step runner only |
| modules | list | nonempty module IDs; dependencies resolved by registry |

All except universe are required after inheritance. Base profiles can be abstract. The general configuration library supports booleans, integers, finite reals, text and text lists with caller-supplied schemas. Domain schemas (planet, region, place, object) will be introduced when corresponding runtime providers exist. No physical property is changed by this schema yet.
