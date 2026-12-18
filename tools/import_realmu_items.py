#!/usr/bin/env python3
"""
MuGlok RealMu -> MuGlok Automated Item Importer (TASK-033).

Reads RealMu's 708-byte-record item.bmd (BuxConvert FC CF AB), parses referenced
BMD models (v15 LEA-256 ECB / v12 MapFileDecrypt / v10 raw) to locate all
referenced .OZJ/.OZT textures, and emits synchronized artifacts for:
  1. Isolated PC client staging Data/Item & Data/Player (.bmd + .ozj/.ozt)
  2. Staging Data/Local/RealMuModels.tsv (data-driven client model registry)
  3. Staging Data/Local/Eng/Item_Eng.bmd (84-byte Season 6 records + CRC 0xE2F1)
  4. OpenMU Season 6 partial C# initializers:
     - server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/RealMuImportedArmors.g.cs
     - server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items/RealMuImportedWeapons.g.cs

Usage:
  python3 tools/import_realmu_items.py --list
  python3 tools/import_realmu_items.py --import 7:98,8:98,9:98,10:98,11:98,0:42,0:51,0:54,0:57
"""

import argparse
import os
import shutil
import struct
import sys

BUX_KEY = (0xFC, 0xCF, 0xAB)
MAX_ITEM = 8192
S6_REC_SIZE = 84
REALMU_REC_SIZE = 708

LEA_KEY = bytes([
    0xcc, 0x50, 0x45, 0x13, 0xc2, 0xa6, 0x57, 0x4e,
    0xd6, 0x9a, 0x45, 0x89, 0xbf, 0x2f, 0xbc, 0xd9,
    0x39, 0xb3, 0xb3, 0xbd, 0x50, 0xbd, 0xcc, 0xb6,
    0x85, 0x46, 0xd1, 0xd6, 0x16, 0x54, 0xe0, 0x87,
])
KEY_DELTA = [
    0xc3efe9db, 0x44626b02, 0x79e27c8a, 0x78df30ec,
    0x715ea49e, 0xc785da0a, 0xe04ef22a, 0xe5c40957,
]
MASK32 = 0xFFFFFFFF


def _rol32(x, n):
    n &= 31
    return x if n == 0 else ((x << n) | (x >> (32 - n))) & MASK32


def _ror32(x, n):
    n &= 31
    return x if n == 0 else ((x >> n) | (x << (32 - n))) & MASK32


def _build_lea_rk():
    t = list(struct.unpack("<8I", LEA_KEY))
    rk = []
    for i in range(32):
        d = KEY_DELTA[i & 7]
        s = (i * 6) & 7
        for k, sh in enumerate((1, 3, 6, 11, 13, 17)):
            t[(s + k) & 7] = _rol32((t[(s + k) & 7] + _rol32(d, i + k)) & MASK32, sh)
        rk.append([t[(s + k) & 7] for k in range(6)])
    return rk


LEA_RK = _build_lea_rk()


def decrypt_lea256(buf):
    out = bytearray(len(buf))
    for off in range(0, len(buf), 16):
        s0, s1, s2, s3 = struct.unpack_from("<4I", buf, off)
        for r in range(31, -1, -1):
            rk = LEA_RK[r]
            t0 = s3
            t1 = ((_ror32(s0, 9) - (t0 ^ rk[0])) & MASK32) ^ rk[1]
            t2 = ((_rol32(s1, 5) - (t1 ^ rk[2])) & MASK32) ^ rk[3]
            t3 = ((_rol32(s2, 3) - (t2 ^ rk[4])) & MASK32) ^ rk[5]
            s0, s1, s2, s3 = t0, t1, t2, t3
        struct.pack_into("<4I", out, off, s0, s1, s2, s3)
    return bytes(out)


def map_file_decrypt(src):
    xk = (0xd1, 0x73, 0x52, 0xf6, 0xd2, 0x9a, 0xcb, 0x27,
          0x3e, 0xaf, 0x59, 0x31, 0x37, 0xb3, 0xe7, 0xa2)
    out = bytearray(len(src))
    mk = 0x5E
    for i, b in enumerate(src):
        out[i] = ((b ^ xk[i % 16]) - mk) & 0xFF
        mk = (b + 0x3D) & 0xFF
    return bytes(out)


def bux_convert(buf):
    return bytes(b ^ BUX_KEY[i % 3] for i, b in enumerate(buf))


def generate_checksum2(buf, key=0xE2F1):
    dw_key = key & MASK32
    dw_result = (dw_key << 9) & MASK32
    for off in range(0, len(buf) - 3, 4):
        dw_temp = struct.unpack_from("<I", buf, off)[0]
        if ((off // 4 + key) % 2) == 0:
            dw_result ^= dw_temp
        else:
            dw_result = (dw_result + dw_temp) & MASK32
        if (off % 16) == 0:
            shift = ((off // 4) % 8) + 1
            dw_result ^= ((dw_key + dw_result) & MASK32) >> shift
    return dw_result & MASK32


def extract_bmd_textures(bmd_path):
    raw = open(bmd_path, "rb").read()
    if len(raw) < 40 or raw[:3] != b"BMD":
        raise ValueError(f"Not a valid BMD file: {bmd_path}")
    ver = raw[3]
    if ver == 15:
        enc_size = struct.unpack_from("<I", raw, 4)[0]
        dec = decrypt_lea256(raw[8:8 + enc_size])
    elif ver == 12:
        enc_size = struct.unpack_from("<I", raw, 4)[0]
        dec = map_file_decrypt(raw[8:8 + enc_size])
    else:
        dec = raw[4:]

    meshes, _, _ = struct.unpack_from("<HHH", dec, 32)
    off = 38
    textures = []
    for _ in range(meshes):
        nv, nn, nt, ntri, _ = struct.unpack_from("<5h", dec, off)
        off += 10
        off += nv * 16 + nn * 20 + nt * 8 + ntri * 64
        tex = dec[off:off + 32].split(b"\x00")[0].decode("latin1", "replace").strip()
        off += 32
        if tex:
            textures.append(tex)
    return ver, textures


def parse_realmu_items(item_bmd_path):
    raw = open(item_bmd_path, "rb").read()
    count = struct.unpack_from("<I", raw, 0)[0]
    expected = 4 + count * REALMU_REC_SIZE + 4
    if len(raw) != expected:
        raise ValueError(f"Unexpected item.bmd size {len(raw)} (expected {expected})")

    items = {}
    for i in range(count):
        rec = bux_convert(raw[4 + i * REALMU_REC_SIZE: 4 + (i + 1) * REALMU_REC_SIZE])
        iid, grp, idx = struct.unpack_from("<IHH", rec, 0)
        model_folder = rec[8:268].split(b"\x00")[0].decode("latin1", "replace").strip()
        model_file = rec[268:528].split(b"\x00")[0].decode("latin1", "replace").strip()
        name = rec[528:592].split(b"\x00")[0].decode("latin1", "replace").strip()
        if not name:
            continue
        drop_level = struct.unpack_from("<H", rec, 596)[0]
        slot = struct.unpack_from("<H", rec, 598)[0]
        skill_idx = struct.unpack_from("<H", rec, 600)[0]
        width = rec[602]
        height = rec[603]
        dmg_min, dmg_max, def_rate, defense, magic_def, atk_speed, durability, walk_speed = struct.unpack_from(
            "<HHHHHHHH", rec, 604
        )
        magic_power = struct.unpack_from("<H", rec, 628)[0]
        req_str, req_dex, req_ene, req_vit, req_cmd, req_lvl = struct.unpack_from("<HHHHHH", rec, 636)
        zen = struct.unpack_from("<I", rec, 648)[0]
        req_classes = list(rec[657:673])  # 16 classes: DW..GrowLancer, RuneWiz..Crusader
        items[(grp, idx)] = {
            "id": iid,
            "group": grp,
            "index": idx,
            "model_folder": model_folder,
            "model_file": model_file,
            "name": name,
            "drop_level": drop_level,
            "slot": slot,
            "skill_idx": skill_idx,
            "width": width,
            "height": height,
            "dmg_min": dmg_min,
            "dmg_max": dmg_max,
            "def_rate": def_rate,
            "defense": defense,
            "magic_def": magic_def,
            "atk_speed": atk_speed,
            "durability": durability,
            "walk_speed": walk_speed,
            "magic_power": magic_power,
            "req_str": req_str,
            "req_dex": req_dex,
            "req_ene": req_ene,
            "req_vit": req_vit,
            "req_cmd": req_cmd,
            "req_lvl": req_lvl,
            "zen": zen,
            "req_classes": req_classes,
        }
    return items


def find_case_insensitive_file(directory, filename):
    if not os.path.isdir(directory):
        return None
    target = filename.lower()
    for f in os.listdir(directory):
        if f.lower() == target:
            return os.path.join(directory, f)
    return None


def resolve_texture_in_dirs(tex_name, search_dirs):
    base = os.path.splitext(tex_name)[0].lower()
    for ext in (".ozj", ".ozt"):
        for d in search_dirs:
            hit = find_case_insensitive_file(d, base + ext)
            if hit:
                return hit
    return None


def pack_s6_item_record(item):
    rec = bytearray(S6_REC_SIZE)
    name_bytes = item["name"].encode("latin1", "replace")[:29]
    rec[0:len(name_bytes)] = name_bytes

    is_two_hand = 1 if (item["group"] <= 5 and item["width"] >= 2 and not (item["group"] == 5 and item["index"] in (81, 86))) else 0
    rec[30] = is_two_hand
    struct.pack_into("<H", rec, 32, min(item["drop_level"], 65535))
    slot_val = 0 if item["group"] <= 5 else item["group"] - 5
    rec[34] = slot_val & 0xFF
    skill_s6 = item["skill_idx"] if item["skill_idx"] in (0, 18, 19, 20, 22, 56, 223, 224, 225, 260, 261, 270) else (22 if item["group"] <= 5 and item["skill_idx"] > 0 else 0)
    struct.pack_into("<H", rec, 36, skill_s6)

    rec[38] = min(max(item["width"], 1), 8)
    rec[39] = min(max(item["height"], 1), 8)
    rec[40] = min(item["dmg_min"], 255)
    rec[41] = min(item["dmg_max"], 255)
    rec[42] = min(item["def_rate"], 255)
    rec[43] = min(item["defense"], 255)
    rec[44] = min(item["magic_def"], 255)
    rec[45] = min(item["atk_speed"], 255)
    rec[46] = min(item["walk_speed"], 255)
    rec[47] = 80 if item["durability"] == 0 else min(item["durability"], 255)
    rec[48] = 0
    rec[49] = min(item["magic_power"], 255)

    # Season 6 characters cap at Lv 400. Clamp level > 400 and scale damage safely via OpenMU server rules.
    req_lvl_s6 = min(item["req_lvl"], 400)
    struct.pack_into("<6H", rec, 50, item["req_str"], item["req_dex"], item["req_ene"], item["req_vit"], item["req_cmd"], req_lvl_s6)
    rec[62] = 0
    struct.pack_into("<I", rec, 64, item["zen"] if item["zen"] > 0 else 50000)
    rec[68] = 1
    for ci in range(7):
        # Clamp 4th-class requirement (>=4) to 3rd-class (3) so Season 6 evolved classes can equip it.
        rec[69 + ci] = min(item["req_classes"][ci], 3)
    return bytes(rec)


def class_flags_expr(req_classes):
    # Indices: 0..15 = DW..GrowLancer, RuneWizard..Crusader
    parts = []
    mappings = [
        (0, "CharacterClasses.AllWizards", "CharacterClasses.SoulMaster | CharacterClasses.GrandMaster", "CharacterClasses.GrandMaster"),
        (1, "CharacterClasses.AllKnights", "CharacterClasses.BladeKnightAndBladeMaster", "CharacterClasses.BladeMaster"),
        (2, "CharacterClasses.AllElfs", "CharacterClasses.MuseElfAndHighElf", "CharacterClasses.HighElf"),
        (3, "CharacterClasses.AllMGs", "CharacterClasses.AllMGs", "CharacterClasses.DuelMaster"),
        (4, "CharacterClasses.AllLords", "CharacterClasses.AllLords", "CharacterClasses.LordEmperor"),
        (5, "CharacterClasses.AllSummoners", "CharacterClasses.BloodySummonerAndDimensionMaster", "CharacterClasses.DimensionMaster"),
        (6, "CharacterClasses.AllFighters", "CharacterClasses.AllFighters", "CharacterClasses.FistMaster"),
        (7, "CharacterClasses.AllLancers", "CharacterClasses.AllLancers", "CharacterClasses.MirageLancer"),
        (8, "CharacterClasses.AllRuneWizards", "CharacterClasses.AllRuneWizards", "CharacterClasses.GrandRuneMaster"),
        (9, "CharacterClasses.AllSlayers", "CharacterClasses.AllSlayers", "CharacterClasses.MasterSlayer"),
        (10, "CharacterClasses.AllGunCrushers", "CharacterClasses.AllGunCrushers", "CharacterClasses.MasterGunCrusher"),
        (11, "CharacterClasses.AllWhiteWizards", "CharacterClasses.AllWhiteWizards", "CharacterClasses.MasterWhiteWizard"),
        (12, "CharacterClasses.AllMages", "CharacterClasses.AllMages", "CharacterClasses.MasterMage"),
        (13, "CharacterClasses.AllIllusionKnights", "CharacterClasses.AllIllusionKnights", "CharacterClasses.MasterIllusionKnight"),
        (14, "CharacterClasses.AllAlchemists", "CharacterClasses.AllAlchemists", "CharacterClasses.MasterAlchemist"),
        (15, "CharacterClasses.AllCrusaders", "CharacterClasses.AllCrusaders", "CharacterClasses.MasterCrusader"),
    ]
    for ci, all_flag, tier2_flag, tier3_flag in mappings:
        if ci >= len(req_classes):
            continue
        val = req_classes[ci]
        if val <= 0:
            continue
        if val == 1:
            parts.append(all_flag)
        elif val == 2:
            parts.append(tier2_flag)
        else:
            parts.append(tier3_flag)
    return " | ".join(parts) if parts else "CharacterClasses.All"


def cs_escape(text):
    return text.replace("\\", "\\\\").replace('"', '\\"')


def emit_openmu_files(imported, openmu_items_dir):
    armors = [it for it in imported if (7 <= it["group"] <= 11) or it["group"] == 6]
    weapons = [it for it in imported if 0 <= it["group"] <= 5]

    armors_path = os.path.join(openmu_items_dir, "RealMuImportedArmors.g.cs")
    lines = [
        "// <auto-generated>",
        "// Generated by tools/import_realmu_items.py (TASK-033). Do not edit manually.",
        "// </auto-generated>",
        "",
        "namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Items;",
        "",
        "using MUnique.OpenMU.DataModel.Configuration;",
        "using MUnique.OpenMU.Persistence.Initialization.CharacterClasses;",
        "",
        "public partial class Armors",
        "{",
        "    private void InitializeRealMuImportedArmors()",
        "    {",
    ]
    for it in armors:
        grp = it["group"]
        num = it["index"]
        name = cs_escape(it["name"])
        drop_lvl = min(it["drop_level"], 255)
        dur = 80 if it["durability"] == 0 else min(it["durability"], 255)
        req_lvl = min(it["req_lvl"], 400)
        cls_expr = class_flags_expr(it["req_classes"])
        if grp == 6:
            skill = 18 if it["skill_idx"] > 0 else 0
            lines.append(
                f'        this.CreateShield({num}, 1, {skill}, {it["width"]}, {it["height"]}, "{name}", {drop_lvl}, {it["defense"]}, {it["def_rate"]}, {dur}, {req_lvl}, {it["req_str"]}, {it["req_dex"]}, {it["req_ene"]}, {it["req_vit"]}, {it["req_cmd"]}, {cls_expr});'
            )
        elif grp == 10:
            lines.append(
                f'        this.CreateGloves({num}, "{name}", {drop_lvl}, {it["defense"]}, {it["atk_speed"]}, {dur}, {req_lvl}, {it["req_str"]}, {it["req_dex"]}, {cls_expr});'
            )
        elif grp == 11:
            lines.append(
                f'        this.CreateBoots({num}, "{name}", {drop_lvl}, {it["defense"]}, {it["walk_speed"]}, {dur}, {req_lvl}, {it["req_str"]}, {it["req_dex"]}, {it["req_ene"]}, {it["req_vit"]}, {it["req_cmd"]}, {cls_expr});'
            )
        else:
            slot = grp - 5
            lines.append(
                f'        this.CreateArmor({num}, {slot}, {it["width"]}, {it["height"]}, "{name}", {drop_lvl}, {it["defense"]}, {dur}, {req_lvl}, {it["req_str"]}, {it["req_dex"]}, {it["req_ene"]}, {it["req_vit"]}, {it["req_cmd"]}, {cls_expr});'
            )
    lines.extend(["    }", "}", ""])
    with open(armors_path, "w", encoding="utf-8") as f:
        f.write("\n".join(lines))

    weapons_path = os.path.join(openmu_items_dir, "RealMuImportedWeapons.g.cs")
    wlines = [
        "// <auto-generated>",
        "// Generated by tools/import_realmu_items.py (TASK-033). Do not edit manually.",
        "// </auto-generated>",
        "",
        "namespace MUnique.OpenMU.Persistence.Initialization.VersionSeasonSix.Items;",
        "",
        "using MUnique.OpenMU.DataModel.Configuration;",
        "using MUnique.OpenMU.Persistence.Initialization.CharacterClasses;",
        "",
        "internal partial class Weapons",
        "{",
        "    private void InitializeRealMuImportedWeapons()",
        "    {",
    ]
    for it in weapons:
        num = it["index"]
        name = cs_escape(it["name"])
        drop_lvl = min(it["drop_level"], 255)
        dur = 80 if it["durability"] == 0 else min(it["durability"], 255)
        req_lvl = min(it["req_lvl"], 400)
        slot = 1 if (it["group"] == 5 and it["slot"] == 1) else 0
        if it["group"] == 4 and it["index"] in (42, 48):
            skill = 24
        else:
            skill = it["skill_idx"] if it["skill_idx"] in (0, 18, 19, 20, 22, 24, 56, 223, 224, 225, 260, 261, 270) else (22 if it["skill_idx"] > 0 else 0)
        cls_expr = class_flags_expr(it["req_classes"])
        wlines.append(
            f'        this.CreateWeapon({it["group"]}, {num}, {slot}, {skill}, {it["width"]}, {it["height"]}, false, "{name}", {drop_lvl}, {it["dmg_min"]}, {it["dmg_max"]}, {it["atk_speed"]}, {dur}, {it["magic_power"]}, {req_lvl}, {it["req_str"]}, {it["req_dex"]}, {it["req_ene"]}, {it["req_vit"]}, {cls_expr});'
        )
    wlines.extend(["    }", "}", ""])
    with open(weapons_path, "w", encoding="utf-8") as f:
        f.write("\n".join(wlines))

    return armors_path, weapons_path


SKILL_ITEM_CLASS_GROUPS = {
    (15, 0): (14,),
    (15, 1): (10, 11, 12),
    (15, 2): (8, 10, 11, 12),
    (15, 3): (10, 11, 14),
    (15, 4): (11, 14),
    (15, 5): (8, 11, 12),
    (15, 6): (8, 12),
    (15, 7): (11, 12),
    (15, 8): (8, 12),
    (15, 9): (8, 11, 14),
    (15, 10): (8, 10, 11, 12),
    (15, 11): (8, 12),
    (15, 12): (11,),
    (15, 13): (11, 14),
    (15, 14): (11,),
    (15, 15): (8, 11, 12),
    (15, 16): (8, 12, 14),
    (15, 17): (8, 12),
    (15, 18): (11,),
    (15, 19): (8, 12),
    (15, 20): (14,),
    (15, 21): (8, 12),
    (15, 22): (14, 15),
    (15, 23): (9, 14),
    (15, 24): (11, 14),
    (15, 26): (14,),
    (15, 27): (14,),
    (15, 28): (8, 11, 12),
    (15, 29): (8, 10, 12),
    (15, 30): (9, 13),
    (15, 31): (9, 13),
    (15, 32): (15,),
    (15, 33): (7, 13),
    (15, 34): (7, 9, 13),
    (15, 35): (7, 15),
    (15, 36): (7, 15),
    (12, 7): (7, 9, 13, 15),
    (12, 8): (11, 12, 14, 15),
    (12, 9): (11, 14, 15),
    (12, 10): (11, 14, 15),
    (12, 12): (7, 9, 13, 15),
    (12, 13): (7, 15),
    (12, 14): (7, 15),
    (12, 16): (9, 13),
    (12, 17): (10,),
    (12, 18): (10,),
    (12, 19): (7, 9, 13),
    (12, 44): (7, 9, 13, 15),
    (12, 45): (10,),
    (12, 46): (11, 12, 14, 15),
    (12, 47): (9, 10, 13),
    (12, 21): (10, 15),
    (12, 23): (7, 15),
    (12, 24): (10, 15),
    (12, 35): (10,),
    (12, 48): (10,),
}


def build_base_class_req_entries():
    entries = {
        (0, 2, 7): 1,    # Rapier -> Grow Lancer
        (6, 0, 7): 1,    # Small Shield -> Grow Lancer
        (6, 1, 7): 1,    # Horn Shield -> Grow Lancer
        (6, 2, 7): 1,    # Kite Shield -> Grow Lancer
        (6, 4, 7): 1,    # Buckler -> Grow Lancer
        (6, 5, 7): 1,    # Dragon Slayer Shield -> Grow Lancer
        (12, 2, 7): 1,   # Wings of Satan -> Grow Lancer
        (12, 5, 7): 1,   # Wings of Dragon -> Grow Lancer
        (12, 36, 7): 3,  # Wing of Storm -> Mirage Lancer
        (12, 134, 7): 1, # Small Wings of Satan -> Grow Lancer
        (12, 1, 8): 1,   # Wings of Heaven -> Rune Wizard
        (12, 4, 8): 1,   # Wings of Soul -> Rune Wizard
        (12, 37, 8): 3,  # Wing of Eternal -> Grand Rune Master
        (12, 2, 9): 1,   # Wings of Satan -> Slayer
        (12, 5, 9): 1,   # Wings of Dragon -> Slayer
        (12, 36, 9): 3,  # Wing of Storm -> Master Slayer
        (12, 1, 10): 1,  # Wings of Heaven -> Gun Crusher
        (12, 4, 10): 1,  # Wings of Soul -> Gun Crusher
        (12, 37, 10): 3, # Wing of Eternal -> Master Gun Crusher
        (12, 1, 11): 1,  # Wings of Heaven -> White Wizard
        (12, 4, 11): 1,  # Wings of Soul -> White Wizard
        (12, 37, 11): 3, # Wing of Eternal -> Master White Wizard
        (5, 5, 11): 1,   # Legendary Staff -> White Wizard
        (5, 10, 11): 1,  # Divine Staff of Archangel -> White Wizard
        (12, 1, 12): 1,  # Wings of Heaven -> Mage
        (12, 4, 12): 1,  # Wings of Soul -> Mage
        (12, 37, 12): 3, # Wing of Eternal -> Master Mage
        (12, 2, 13): 1,  # Wings of Satan -> Illusion Knight
        (12, 5, 13): 1,  # Wings of Dragon -> Illusion Knight
        (12, 36, 13): 3, # Wing of Storm -> Master Illusion Knight
        (12, 1, 14): 1,  # Wings of Heaven -> Alchemist
        (12, 4, 14): 1,  # Wings of Soul -> Alchemist
        (12, 37, 14): 3, # Wing of Eternal -> Master Alchemist
        (12, 2, 15): 1,  # Wings of Satan -> Crusader
        (12, 5, 15): 1,  # Wings of Dragon -> Crusader
        (12, 36, 15): 3, # Wing of Storm -> Master Crusader
    }
    for (grp, idx), cls_list in SKILL_ITEM_CLASS_GROUPS.items():
        for ci in cls_list:
            entries[(grp, idx, ci)] = 1
    for ci in range(7, 16):
        entries[(13, 37, ci)] = 1  # Horn of Fenrir -> all extended classes
    return entries


def read_and_merge_class_req_entries(class_req_path):
    entries = build_base_class_req_entries()
    if os.path.isfile(class_req_path):
        with open(class_req_path, "r", encoding="utf-8") as f:
            for line in f:
                s = line.strip()
                if not s or s.startswith("#"):
                    continue
                parts = s.split("\t")
                if len(parts) == 4:
                    key = (int(parts[0]), int(parts[1]), int(parts[2]))
                    if key not in entries:
                        entries[key] = int(parts[3])
    return entries


def write_class_req_file(class_req_path, class_req_entries):
    with open(class_req_path, "w", encoding="utf-8", newline="\r\n") as f:
        f.write("# MuGlok RealMu Extended Class Requirements (group\\tindex\\tclassIdx\\treqStep)\n")
        for key in sorted(class_req_entries.keys()):
            f.write(f"{key[0]}\t{key[1]}\t{key[2]}\t{class_req_entries[key]}\n")


def run_import(args):
    items = parse_realmu_items(os.path.join(args.realmu, "Data", "Local", "item.bmd"))
    staging_data = os.path.join(args.staging, "Data")
    for sub in ("Item", "Player", "Local"):
        p = os.path.join(staging_data, sub)
        if os.path.islink(p):
            raise RuntimeError(f"Refusing to write into symlink/junction staging folder: {p}")

    targets = []
    for token in args.items.split(","):
        token = token.strip()
        if not token:
            continue
        g_s, n_s = token.split(":")
        key = (int(g_s), int(n_s))
        if key not in items:
            raise KeyError(f"Item {key} not found in RealMu item.bmd")
        targets.append(items[key])

    real_dirs = [
        os.path.join(args.realmu, "Data", "Item"),
        os.path.join(args.realmu, "Data", "Player"),
    ]
    real_tex_dirs = [
        os.path.join(args.realmu, "Data", "Item"),
        os.path.join(args.realmu, "Data", "Item", "texture"),
        os.path.join(args.realmu, "Data", "Item", "textures"),
        os.path.join(args.realmu, "Data", "Player"),
        os.path.join(args.realmu, "Data", "Player", "texture"),
        os.path.join(args.realmu, "Data", "Player", "textures"),
    ]
    tsv_entries = {}
    tsv_path = os.path.join(staging_data, "Local", "RealMuModels.tsv")
    if os.path.isfile(tsv_path):
        with open(tsv_path, "r", encoding="utf-8") as f:
            for line in f:
                s = line.strip()
                if not s or s.startswith("#"):
                    continue
                parts = s.split("\t")
                if len(parts) == 5:
                    tsv_entries[(int(parts[0]), int(parts[1]))] = s

    # Load staging Item_Eng.bmd
    item_eng_path = os.path.join(staging_data, "Local", "Eng", "Item_Eng.bmd")
    s6_raw = open(item_eng_path, "rb").read()
    expected_s6_size = MAX_ITEM * S6_REC_SIZE + 4
    if len(s6_raw) != expected_s6_size:
        raise ValueError(f"Unexpected Item_Eng.bmd size {len(s6_raw)} != {expected_s6_size}")

    bak_path = item_eng_path + ".pre_realmu_import.bak"
    if not os.path.exists(bak_path):
        shutil.copy2(item_eng_path, bak_path)

    s6_buf = bytearray(MAX_ITEM * S6_REC_SIZE)
    for i in range(MAX_ITEM):
        s6_buf[i * S6_REC_SIZE:(i + 1) * S6_REC_SIZE] = bux_convert(s6_raw[i * S6_REC_SIZE:(i + 1) * S6_REC_SIZE])

    class_req_path = os.path.join(staging_data, "Local", "RealMuClassReq.tsv")
    class_req_entries = read_and_merge_class_req_entries(class_req_path)

    for it in targets:
        grp, idx = it["group"], it["index"]
        model_path = None
        for d in real_dirs:
            hit = find_case_insensitive_file(d, it["model_file"])
            if hit:
                model_path = hit
                break
        if not model_path:
            raise FileNotFoundError(f"Model {it['model_file']} for ({grp},{idx}) not found in RealMu")

        ver, textures = extract_bmd_textures(model_path)
        is_armor = (7 <= grp <= 11)
        dest_sub = "Player" if is_armor else "Item"
        dest_dir = os.path.join(staging_data, dest_sub)
        model_dir_tag = "Data\\Player\\" if is_armor else "Data\\Item\\"
        tex_dir_tag = "Player\\" if is_armor else "Item\\"

        # Copy .bmd
        dst_bmd = os.path.join(dest_dir, os.path.basename(model_path))
        shutil.copy2(model_path, dst_bmd)

        # Copy all textures referenced by the .bmd into the SAME destination dir so OpenTexture resolves 100%
        copied_texs = []
        for t in textures:
            src_tex = resolve_texture_in_dirs(t, real_tex_dirs)
            if not src_tex:
                raise FileNotFoundError(f"Texture {t!r} referenced by {it['model_file']} not found in RealMu")
            dst_tex = os.path.join(dest_dir, os.path.basename(src_tex))
            shutil.copy2(src_tex, dst_tex)
            copied_texs.append(os.path.basename(src_tex))

        base_name = os.path.splitext(os.path.basename(model_path))[0]
        tsv_entries[(grp, idx)] = f"{grp}\t{idx}\t{model_dir_tag}\t{base_name}\t{tex_dir_tag}"

        for ci in range(7, len(it["req_classes"])):
            if it["req_classes"][ci] > 0:
                class_req_entries[(grp, idx, ci)] = min(it["req_classes"][ci], 3)

        slot_idx = grp * 512 + idx
        s6_buf[slot_idx * S6_REC_SIZE:(slot_idx + 1) * S6_REC_SIZE] = pack_s6_item_record(it)
        print(f"IMPORTED ({grp:2d},{idx:3d}) {it['name']!r:38s} | bmd={os.path.basename(model_path)} (v{ver}) | texs={copied_texs}")

    # Verify Kris (0,0) and Bless (14,13) width/height sentinels before encrypting
    kris = s6_buf[0:S6_REC_SIZE]
    bless = s6_buf[(14 * 512 + 13) * S6_REC_SIZE:(14 * 512 + 14) * S6_REC_SIZE]
    assert kris[38] == 1 and kris[39] == 2, f"Kris sentinel corrupted: {kris[38]}x{kris[39]}"
    assert bless[38] == 1 and bless[39] == 1, f"Bless sentinel corrupted: {bless[38]}x{bless[39]}"

    enc_buf = bytearray(len(s6_buf))
    for i in range(MAX_ITEM):
        enc_buf[i * S6_REC_SIZE:(i + 1) * S6_REC_SIZE] = bux_convert(s6_buf[i * S6_REC_SIZE:(i + 1) * S6_REC_SIZE])

    crc = generate_checksum2(enc_buf, 0xE2F1)
    with open(item_eng_path, "wb") as f:
        f.write(enc_buf)
        f.write(struct.pack("<I", crc))

    # Read back and verify CRC
    verify_raw = open(item_eng_path, "rb").read()
    assert len(verify_raw) == expected_s6_size
    assert struct.unpack_from("<I", verify_raw, len(enc_buf))[0] == generate_checksum2(verify_raw[:-4], 0xE2F1)

    with open(tsv_path, "w", encoding="utf-8", newline="\r\n") as f:
        f.write("# MuGlok RealMu Imported Models (auto-generated by tools/import_realmu_items.py)\n")
        for key in sorted(tsv_entries.keys()):
            f.write(tsv_entries[key] + "\n")

    write_class_req_file(class_req_path, class_req_entries)

    all_imported_items = [items[k] for k in sorted(tsv_entries.keys()) if k in items]
    armors_cs, weapons_cs = emit_openmu_files(all_imported_items, args.openmu_items)
    print(f"OK: Item_Eng.bmd CRC=0x{crc:08X} verified | RealMuModels.tsv ({len(tsv_entries)} entries) | RealMuClassReq.tsv ({len(class_req_entries)} entries)")
    print(f"OK: Generated {armors_cs}")
    print(f"OK: Generated {weapons_cs}")


def list_candidates(args):
    items = parse_realmu_items(os.path.join(args.realmu, "Data", "Local", "item.bmd"))
    for key in sorted(items.keys()):
        g, idx = key
        if (g == 8 and idx > 73) or (g == 0 and idx > 35):
            it = items[key]
            print(f"{g}:{idx:<3d}  {it['name']:40s}  {it['width']}x{it['height']}  model={it['model_file']}")


def sync_class_reqs(args):
    class_req_path = os.path.join(args.staging, "Data", "Local", "RealMuClassReq.tsv")
    entries = read_and_merge_class_req_entries(class_req_path)
    write_class_req_file(class_req_path, entries)
    print(f"OK: Synced {class_req_path} ({len(entries)} entries)")


def main():
    parser = argparse.ArgumentParser(description="Import RealMu items into MuGlok client + OpenMU")
    parser.add_argument("--realmu", default="/mnt/i/RealMu", help="Path to RealMu client root")
    parser.add_argument("--staging", default="/mnt/i/MuGlok-Dev/run-pc-test", help="Path to MuGlok PC staging root")
    parser.add_argument(
        "--openmu-items",
        default="/home/bob/MuGlok/server-openmu/src/Persistence/Initialization/VersionSeasonSix/Items",
        help="Path to OpenMU VersionSeasonSix Items directory",
    )
    parser.add_argument("--list", action="store_true", help="List candidate post-S6 items")
    parser.add_argument("--import", dest="items", help="Comma-separated group:index list to import")
    parser.add_argument("--sync-class-reqs", action="store_true", help="Sync extended class requirements into RealMuClassReq.tsv without touching Item_Eng.bmd")
    args = parser.parse_args()

    if args.list:
        list_candidates(args)
    elif args.items:
        run_import(args)
    elif args.sync_class_reqs:
        sync_class_reqs(args)
    else:
        parser.print_help()
        sys.exit(1)


if __name__ == "__main__":
    main()
