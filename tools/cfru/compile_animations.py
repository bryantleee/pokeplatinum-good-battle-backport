"""Compile all source move programs, then pack replacements for shared DS effects."""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path
import sys
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo

from animation_archive import write_zip

from animation_textures import TextureLibrary

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "res/cfru_data"
SOURCES = DATA / "animation_sources"
RETAIL_SCRIPTS = 501
FIRST_PARTICLE = 536
# The inherited Max Mindstorm program leaves an animation task running on
# both sides in Platinum. A future repaired DS program can be retained.
STALLED_HG_PROGRAM = "fe1d08650356a8dbb8f901017591a36ab9a6bbd8cdba9976ac4c9b5c6fab2ccf"
sys.path.insert(0, str(DATA))
from archive import members, unbundle


def load_json(path):
    return json.loads(path.read_text())


def base_programs():
    catalog = load_json(SOURCES / "catalog.json")
    with ZipFile(DATA / "catalog.zip") as resources:
        scripts = unbundle(resources.read("anim"))
    return {name: scripts[move["ids"][0] - RETAIL_SCRIPTS] for name, move in catalog.items()}


def retail_equivalents(retail_narc):
    stock, _ = members(retail_narc.read_bytes())
    if len(stock) != RETAIL_SCRIPTS:
        raise ValueError("Expected the retail Platinum animation NARC")
    return {name: stock.index(program) for name, program in base_programs().items() if program in stock}


def build(dest):
    from animation_render import compile_animation
    catalog = load_json(SOURCES / "catalog.json")
    source = load_json(SOURCES / "programs.json")
    sounds = load_json(SOURCES / "sounds.json")["sound_ids"]
    baseline = base_programs()
    duplicates = Counter(baseline.values())
    retail = load_json(SOURCES / "retail_equivalents.json")
    with ZipFile(DATA / "animation_backgrounds.zip") as archive:
        backgrounds = json.loads(archive.read("index.json"))
    lib = TextureLibrary()
    particle_id = FIRST_PARTICLE
    index = {}
    report = {}
    unique_particles = {}
    try:
        with write_zip(dest) as archive:
            def save(name, data):
                archive.writestr(ZipInfo(name), data, compress_type=ZIP_DEFLATED, compresslevel=6)

            for name, move in catalog.items():
                original = baseline[name]
                if move["baseline"] == "shared_hg_default":
                    reason = "shared default"
                elif move["baseline"] == "diamond_plus_type_flash":
                    reason = "stock with type flash"
                elif duplicates[original] > 1:
                    reason = "shared DS program"
                elif hashlib.sha256(original).hexdigest() == STALLED_HG_PROGRAM:
                    reason = "stalled DS program"
                elif name in retail:
                    reason = "stock DS program"
                else:
                    reason = "retained distinct DS program"
                script, particles, details = compile_animation(move, source, lib, particle_id, backgrounds, sounds)
                report[name] = {"selection": reason, "source": move["source"], **details}
                if reason == "retained distinct DS program":
                    continue
                required = ("unhandled_tasks", "unhandled_ops", "unknown_expressions", "unresolved_sounds",
                            "missing_backgrounds", "missing_templates", "omitted_texture_templates",
                            "reduced_frame_templates", "skipped_control_queries")
                unresolved = {key: details[key] for key in required if details[key]}
                if unresolved:
                    raise ValueError(f"{name} has unresolved animation dependencies: {unresolved}")
                if particles:
                    digest = hashlib.sha256(particles).digest()
                    if digest in unique_particles:
                        script, _, _ = compile_animation(move, source, lib, unique_particles[digest], backgrounds, sounds)
                    else:
                        unique_particles[digest] = particle_id
                        save(f"particles/{particle_id}", particles)
                        particle_id += 1
                save(f"scripts/{name}", script)
                index[name] = move["ids"]
            save("index.json", json.dumps(index))
            save("coverage.json", json.dumps(report, indent=2))
    finally:
        lib.close()
    print(f"Compiled {len(catalog)} move animations; installed {len(index)} across "
          f"{sum(map(len, index.values()))} move IDs and {particle_id-FIRST_PARTICLE} particle banks.")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("output", type=Path)
    cli.add_argument("--retail-narc", type=Path, help="refresh the list of inherited scripts identical to retail")
    args = cli.parse_args()
    if args.retail_narc:
        args.output.write_text(json.dumps(retail_equivalents(args.retail_narc), indent=2) + "\n")
    else:
        build(args.output)
