"""Compile three-layer placements to Platinum land archive model records."""
import json
import struct
import sys
from pathlib import Path

HEADER = struct.Struct("<4I")
PROP = struct.Struct("<I9i8x")
LAYER_NAMES = ("base", "middle", "cover")


def compile_layers(member, layout):
    terrain, span, model, collision = HEADER.unpack_from(member)
    if len(member) != HEADER.size + terrain + span + model + collision or span % PROP.size:
        raise ValueError("This land member does not contain a standard Platinum prop section")
    start = HEADER.size + terrain
    props = [member[i:i + PROP.size] for i in range(start, start + span, PROP.size)]
    occupied = set()
    for block in layout["blocks"]:
        x, z = block["xz"]
        if set(block["layers"]) != set(LAYER_NAMES):
            raise ValueError("Each block must specify base, middle and cover")
        for name in LAYER_NAMES:
            layer = block["layers"][name]
            if layer is None:
                continue
            index = layer.get("slot", len(props))
            if index < 0 or index > len(props) or index in occupied:
                raise ValueError(f"Invalid or repeated map prop slot {index}")
            occupied.add(index)
            rotation = layer.get("rotation", (0, 0, 0))
            scale = layer.get("scale", (4096, 4096, 4096))
            record = PROP.pack(layer["model"], x, layer["height"], z, *rotation, *scale)
            if index == len(props):
                props.append(record)
            else:
                props[index] = record[:-8] + props[index][-8:]
    if len(props) > 32:
        raise ValueError("A Platinum land cell supports at most 32 model placements")
    return (HEADER.pack(terrain, len(props) * PROP.size, model, collision)
            + member[HEADER.size:start] + b"".join(props) + member[start + span:])


if __name__ == "__main__":
    source, config, output = map(Path, sys.argv[1:])
    output.write_bytes(compile_layers(source.read_bytes(), json.loads(config.read_text())))
