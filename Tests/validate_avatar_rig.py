"""Run with python3 Tests/validate_avatar_rig.py. No Unreal SDK required."""

import json
import struct
from itertools import product
from pathlib import Path


AVATAR = Path(__file__).resolve().parents[1] / "Content/WorldData/Avatar"
JOINTS = {"Torso", "Cloak", "Coat"} | {
    side + limb for side in ("Left", "Right") for limb in ("Thigh", "Boot", "Arm", "Forearm")
}


def check_part(part, data):
    count, offset = part["count"], part["offset"]
    owner = ["Torso"] * count
    for joint, (first, end) in part.get("rig", {}).items():
        assert joint in JOINTS - {"Torso"} and 0 <= first < end <= count, (offset, joint)
        assert all(name == "Torso" for name in owner[first:end]), (offset, joint, "overlap")
        owner[first:end] = [joint] * (end - first)
        # The studio faces -X. In the world the pawn faces +X, with +Y to its right.
        points = [struct.unpack_from("<3f", data, offset + 28 * i) for i in range(first, end)]
        forward, right, up = zip(*((z, -x, y) for x, y, z in points))
        if joint == "Coat":
            assert min(up) < 75 and max(up) <= 99
            continue
        if joint == "Cloak":
            assert max(forward) < 0 and min(up) < 134 < max(up)
        else:
            assert (sum(right) > 0) == joint.startswith("Right"), (offset, joint)
            if part["material"] != "metal":  # Buckles move with the cloth below.
                hinge = {"Thigh": 85, "Boot": 38, "Arm": 133, "Forearm": 96}
                height = next(v for name, v in hinge.items() if joint.endswith(name))
                assert min(up) < height < max(up), (offset, joint)
                if joint.endswith("Boot"):
                    assert 0 <= min(up) < 0.1

    assert part["indices"] > 0 and part["indices"] % 3 == 0
    start = offset + 28 * count
    end = start + 4 * part["indices"]
    assert end <= len(data)
    used = set()
    for a, b, c in struct.iter_unpack("<3I", data[start:end]):
        assert max(a, b, c) < count, (offset, a, b, c)
        assert owner[a] == owner[b] == owner[c], (offset, "split triangle", a, b, c)
        used.add(owner[a])
    assert used == set(owner), (offset, "empty joint")
    return used, end


def main():
    model = json.loads((AVATAR / "parts.json").read_text(encoding="utf-8"))
    data = (AVATAR / "parts.bin").read_bytes()
    counts = [len(model["scales"])] + [len(f["options"]) for f in model["features"]]
    variants = []
    offset = 0
    for part in model["parts"]:
        assert part["offset"] == offset
        joints, offset = check_part(part, data)
        rule = part["when"]
        assert len(rule) == len(counts) and all(-1 <= v < n for v, n in zip(rule, counts))
        variants.append(([(i, v) for i, v in enumerate(rule) if v >= 0], joints))
    assert offset == len(data)

    # Enumerate every distinct geometry. Color-only features never select a mesh.
    active = {i for conditions, _ in variants for i, _ in conditions}
    options = [range(n) if i in active else (0,) for i, n in enumerate(counts)]
    checked = 0
    for choices in product(*options):
        pieces = set()
        for conditions, joints in variants:
            if all(choices[i] == v for i, v in conditions):
                pieces.update(joints)
        assert pieces == JOINTS, (choices, "missing", JOINTS - pieces)
        checked += 1
    triangles = sum(p["indices"] for p in model["parts"]) // 3
    print(f"Checked {triangles:,} triangles and all {checked:,} avatar geometries with {len(JOINTS)} joints.")


if __name__ == "__main__":
    main()
