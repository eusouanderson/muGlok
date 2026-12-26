#!/usr/bin/env python3
"""
Extract 65,539-byte OpenMU Terrain<N>.att files from staging World<N>/EncTerrain<N>.att
and print verified walkable spawn, exit, NPC, and hunting coordinates for the 7 native
staging custom maps (Worlds 76, 77, 83, 85, 86, 88, 93 -> Maps 75, 76, 82, 84, 85, 87, 92).

Read-only on staging Data/; outputs strictly into server-openmu/src/Persistence/Initialization/Resources/.
"""

import os
import sys

MAP_KEY = (
    0xD1, 0x73, 0x52, 0xF6, 0xD2, 0x9A, 0xCB, 0x27,
    0x3E, 0xAF, 0x59, 0x31, 0x37, 0xB3, 0xE7, 0xA2,
)
BUX_KEY = (0xFC, 0xCF, 0xAB)

STAGING_DATA = "/mnt/i/MuGlok-Dev/run-pc-test/Data"
OPENMU_RESOURCES = "/home/bob/MuGlok/server-openmu/src/Persistence/Initialization/Resources"

STAGING_WORLDS = (
    (75, 76, "Uruk Coast", (173, 149, 175, 151), (173, 144, 175, 146), ((168, 144), (172, 144))),
    (76, 77, "Acheron Sanctuary", (126, 148, 128, 150), (126, 143, 128, 145), ((121, 143), (125, 143))),
    (82, 83, "Event Square", (123, 142, 125, 144), (123, 137, 125, 139), ((118, 137), (122, 137))),
    (84, 85, "Acheron", (124, 25, 126, 27), (124, 20, 126, 22), ((119, 20), (123, 20))),
    (85, 86, "Debenter", (232, 158, 234, 160), (237, 158, 239, 160), ((231, 153), (235, 153))),
    (87, 88, "Ferea", (147, 16, 149, 18), (147, 13, 149, 14), ((145, 15), (150, 15))),
    (92, 93, "Custom Arena", (65, 64, 67, 66), (65, 59, 67, 61), ((61, 59), (68, 59))),
)


def map_file_decrypt(data: bytes) -> bytearray:
    out = bytearray(len(data))
    mk = 0x5E
    for i, b in enumerate(data):
        out[i] = ((b ^ MAP_KEY[i % 16]) - mk) & 0xFF
        mk = (b + 0x3D) & 0xFF
    return out


def bux_convert(data: bytearray) -> bytearray:
    out = bytearray(len(data))
    for i, b in enumerate(data):
        out[i] = b ^ BUX_KEY[i % 3]
    return out


def find_encterrain_att(world_num: int) -> str:
    world_dir = os.path.join(STAGING_DATA, f"World{world_num}")
    for entry in sorted(os.listdir(world_dir)):
        if entry.lower() == f"encterrain{world_num}.att":
            return os.path.join(world_dir, entry)
    raise FileNotFoundError(f"EncTerrain{world_num}.att not found in {world_dir}")


def extract_grid(att_path: str) -> bytes:
    with open(att_path, "rb") as f:
        enc = f.read()
    dec = bux_convert(map_file_decrypt(enc))
    if len(dec) == 65540:
        grid = bytes(dec[4:])
    elif len(dec) == 131076:
        grid = bytes(dec[4::2])
    else:
        raise ValueError(f"Unexpected decrypted ATT size {len(dec)} for {att_path}")
    if len(grid) != 65536:
        raise ValueError(f"Expected 65536 tile bytes, got {len(grid)}")
    return grid


def is_walkable_tile(val: int) -> bool:
    # OpenMU WalkMap excludes NoMove (0x04), Height (0x08), Hole (0x10?) - walkable is bit 0x04 == 0 and bit 0x08 == 0
    return (val & 0x0C) == 0


def find_hunting_spots(grid: bytes, spawn_rect: tuple[int, int, int, int], count: int = 16) -> list[tuple[int, int]]:
    sx1, sy1, sx2, sy2 = spawn_rect
    spots: list[tuple[int, int]] = []
    for y in range(14, 242, 16):
        for x in range(14, 242, 16):
            if grid[y * 256 + x] == 0:
                if abs(x - sx1) > 6 or abs(y - sy1) > 6:
                    spots.append((x, y))
    if not spots:
        for y in range(6, 250, 8):
            for x in range(6, 250, 8):
                if grid[y * 256 + x] == 0 and not (sx1 <= x <= sx2 and sy1 <= y <= sy2):
                    spots.append((x, y))
    if len(spots) <= count:
        return spots
    step = len(spots) / count
    return [spots[int(i * step)] for i in range(count)]


def main() -> int:
    os.makedirs(OPENMU_RESOURCES, exist_ok=True)
    for map_id, world_num, name, spawn_rect, exit_rect, npcs in STAGING_WORLDS:
        att_src = find_encterrain_att(world_num)
        grid = extract_grid(att_src)
        out_path = os.path.join(OPENMU_RESOURCES, f"Terrain{world_num}.att")
        payload = bytes((0, 255, 255)) + grid
        assert len(payload) == 65539
        with open(out_path, "wb") as f:
            f.write(payload)

        for label, (x1, y1, x2, y2) in (("spawn", spawn_rect), ("exit", exit_rect)):
            for yy in range(y1, y2 + 1):
                for xx in range(x1, x2 + 1):
                    v = grid[yy * 256 + xx]
                    if not is_walkable_tile(v):
                        raise RuntimeError(f"Map {map_id} ({name}) {label} ({xx},{yy}) not walkable (val={v})")
        for nx, ny in npcs:
            v = grid[ny * 256 + nx]
            if not is_walkable_tile(v):
                raise RuntimeError(f"Map {map_id} ({name}) npc ({nx},{ny}) not walkable (val={v})")

        hunts = find_hunting_spots(grid, spawn_rect, 16)
        if not hunts:
            raise RuntimeError(f"Map {map_id} ({name}) found 0 hunting spots!")
        print(f"OK Terrain{world_num}.att ({len(payload)}B) | Map {map_id:2d} {name:18s} | hunts({len(hunts)}): {hunts}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
