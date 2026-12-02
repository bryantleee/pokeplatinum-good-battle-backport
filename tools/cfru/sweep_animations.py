"""Play every installed move animation from both sides in native melonDS battles.

Supply a melonDS savestate from the first Fight prompt of a local singles
trainer battle in the exact ROM under test. Use two conscious, mobile Pokémon
and turn battle animations on. Each process works with private copies of the
cartridge and savestate. The output report includes every member and side.
"""

import argparse
import json
import os
import shlex
import struct
import subprocess
from concurrent.futures import ThreadPoolExecutor
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZipFile

from ndspy.rom import NintendoDSRom


def renderer_binary(source, build, work):
    """Link the small headless test frontend with a configured melonDS core."""
    root = Path(__file__).resolve().parent / "melonds"
    # The melonDS NDS class is different with JIT enabled. Require the same
    # compile definitions as the core, including architecture-specific ones.
    make_flags = build / "src/CMakeFiles/core.dir/flags.make"
    compile_commands = build / "compile_commands.json"
    if make_flags.exists():
        flags = next(
            row
            for row in make_flags.read_text().splitlines()
            if row.startswith("CXX_DEFINES =")
        )
        defines = shlex.split(flags.partition("=")[2])
    elif compile_commands.exists():
        row = next(
            row
            for row in json.loads(compile_commands.read_text())
            if row["file"].endswith("/NDS.cpp")
        )
        args = row.get("arguments") or shlex.split(row["command"])
        defines = [arg for arg in args if arg.startswith("-D")]
    else:
        raise ValueError(
            "Configure melonDS with CMAKE_EXPORT_COMPILE_COMMANDS=ON, or use its Unix Makefiles build"
        )
    output = work / "animation_sweep"
    subprocess.run(
        [
            os.environ.get("CXX", "c++"),
            "-std=c++17",
            "-O2",
            "-DNDEBUG",
            *defines,
            "-I" + str(source / "src"),
            "-I" + str(build / "src"),
            str(root / "animation_sweep.cpp"),
            str(root / "platform.cpp"),
            str(build / "src/libcore.a"),
            str(build / "src/teakra/src/libteakra.a"),
            "-ldl",
            "-pthread",
            "-lrt",
            "-o",
            str(output),
        ],
        check=True,
    )
    return output


def cartridge_layout(path):
    game = NintendoDSRom.fromFile(path)
    member = game.filenames.idOf("wazaeffect/we.arc")
    with path.open("rb") as image:
        image.seek(0x48)
        fat = struct.unpack("<I", image.read(4))[0]
        image.seek(fat + member * 8)
        narc = struct.unpack("<I", image.read(4))[0]
        image.seek(narc + 16)
        magic, btaf_size, _count = struct.unpack("<4sII", image.read(12))
        if magic != b"BTAF":
            raise ValueError("Invalid animation archive file table")
        tree = narc + 16 + btaf_size
        image.seek(tree + 4)
        tree_size = struct.unpack("<I", image.read(4))[0]
        image.seek(tree + tree_size)
        if image.read(4) != b"GMIF":
            raise ValueError("Invalid animation archive data block")
        return narc + 28, tree + tree_size + 8


def jobs_for_build(build, include_retained, requested):
    with ZipFile(build / "res/battle_animations.zip") as archive:
        index = json.loads(archive.read("index.json"))
    if include_retained:
        catalog = (
            Path(__file__).resolve().parents[2]
            / "res/cfru_data/animation_sources/catalog.json"
        )
        index = {
            name: move["ids"] for name, move in json.loads(catalog.read_text()).items()
        }
    # Physical/special generated variants have byte-identical programs. The
    # packed cartridge regression checks that independently for every pair.
    return [
        (move, side, name)
        for name, ids in index.items()
        for move in (ids if requested else ids[:1])
        if not requested or move in requested
        for side in (0, 1)
    ]


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--build", type=Path, default=Path("build-extra-enhanced"))
    cli.add_argument(
        "--state",
        type=Path,
        required=True,
        help="uncompressed melonDS Fight-menu state from this ROM",
    )
    cli.add_argument("--melonds-source", type=Path, required=True)
    cli.add_argument("--melonds-build", type=Path, required=True)
    cli.add_argument(
        "--include-retained",
        action="store_true",
        help="also test retained native scripts in the source catalog",
    )
    cli.add_argument("--jobs", type=int, default=min(8, os.cpu_count() or 1))
    cli.add_argument("--output", type=Path, required=True, help="JSON report")
    cli.add_argument(
        "--move",
        type=int,
        action="append",
        help="restrict to a move ID (includes physical or special variants; repeatable)",
    )
    options = cli.parse_args()
    if options.jobs < 1:
        cli.error("--jobs must be positive")
    build = options.build.resolve()
    cartridge = build / "pokeplatinum.us.nds"
    file_table, data = cartridge_layout(cartridge)
    jobs = jobs_for_build(build, options.include_retained, set(options.move or []))
    if options.move:
        requested = set(options.move)
        missing = requested - {move for move, _, _ in jobs}
        if missing:
            cli.error(
                f"IDs absent from the selected move set (use --include-retained for native scripts): {sorted(missing)}"
            )
        jobs = [job for job in jobs if job[0] in requested]
    with TemporaryDirectory(prefix="platinum-animation-sweep-") as temporary:
        work = Path(temporary)
        worker = renderer_binary(
            options.melonds_source.resolve(), options.melonds_build.resolve(), work
        )
        subprocess.run(
            [worker, "prepare", cartridge, options.state.resolve(), work], check=True
        )

        def run_group(group):
            command = [
                str(worker),
                "run",
                str(cartridge),
                str(work),
                str(file_table),
                str(data),
            ]
            moves = "".join(f"{move} {side}\n" for move, side, _ in group)
            output = subprocess.run(
                command, input=moves, stdout=subprocess.PIPE, check=True, text=True
            ).stdout.splitlines()
            if len(output) != len(group):
                raise RuntimeError(
                    "The emulator stopped before completing every request"
                )
            rows = []
            for (move, side, name), line in zip(group, output):
                (
                    number,
                    actor,
                    result,
                    frames,
                    pc,
                    opcode,
                    delay,
                    particles,
                    tasks,
                    sounds,
                ) = line.split()
                if (int(number), int(actor)) != (move, side):
                    raise ValueError(f"Unexpected emulator response: {line}")
                rows.append(
                    {
                        "move": move,
                        "name": name,
                        "side": side,
                        "result": result,
                        "frames": int(frames),
                        "longest_wait_word": int(pc),
                        "longest_wait_opcode": int(opcode),
                        "longest_wait_frames": int(delay),
                        "live_particle_systems": int(particles),
                        "live_animation_tasks": int(tasks),
                        "live_sound_tasks": int(sounds),
                    }
                )
            return rows

        parallel = min(options.jobs, len(jobs))
        with ThreadPoolExecutor(max_workers=parallel) as pool:
            batches = pool.map(
                run_group, (jobs[index::parallel] for index in range(parallel))
            )
            results = sorted(
                (row for batch in batches for row in batch),
                key=lambda row: (row["move"], row["side"]),
            )
    with cartridge.open("rb") as stream:
        checksum = sha256()
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            checksum.update(chunk)
    failures = [row for row in results if row["result"] != "ok"]
    report = {
        "rom_sha256": checksum.hexdigest(),
        "cases": len(results),
        "failures": len(failures),
        "results": results,
    }
    options.output.parent.mkdir(parents=True, exist_ok=True)
    options.output.write_text(json.dumps(report, indent=2) + "\n")
    for row in failures:
        print(
            f"{row['name']} side {row['side']}: {row['result']} at word {row['longest_wait_word']} (opcode {row['longest_wait_opcode']}, {row['live_animation_tasks']} effect tasks, {row['live_sound_tasks']} sound tasks, {row['live_particle_systems']} particle systems)"
        )
    print(
        f"{len(results) - len(failures)}/{len(results)} native animation cases passed. {options.output}"
    )
    return bool(failures)


if __name__ == "__main__":
    raise SystemExit(main())
