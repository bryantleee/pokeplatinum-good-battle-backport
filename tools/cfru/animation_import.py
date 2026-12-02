"""Import named battle animation programs for Platinum's expanded move catalogue.

See res/cfru_data/animation_sources/README.md for source revisions and regeneration.
The programs retain symbolic graphics, sounds, tasks and control flow; a DS renderer
can compile them without a GBA ROM or access to the upstream source trees.
"""

import argparse
from collections import defaultdict
from dataclasses import dataclass
import hashlib
import json
from pathlib import Path
import re
import struct
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "res/cfru_data"
OUTPUT = DATA / "animation_sources"
RHH_PIN = "bb1093a7c72d3961d9a37d8e02ad2abc2c866682"
CFRU_PIN = "b637a27898b14e25dd24d0f69a3e302f0069deb8"
FIRERED_SYMBOLS_PIN = "3b401eaf14f193946899eb7c056d5ac02a470126"

# Check the actual files so this also works with GitHub's pinned source tarballs.
INPUT_HASHES = {
    ('cfru', 'asm_defines.s'): "9fc695800ed789e9dbd320d22cf02e34a74867c36e6f5f3ad4758bf3c5076352",
    ('rhh', 'include/constants/battle.h'): "56f3649dbd8bcae10cc2b43b868bc5a900e7a482ded422e7c0e26864cf00b0e8",
    ('rhh', 'include/constants/pokemon.h'): "9718b67e727a1ff1882f2ffb0239fe57705aa9d11adf9c8769440cb503b6eb2f",
    ('rhh', 'include/constants/rgb.h'): "bb16824aaaa9a3dc5000c1091b1b2c4f7744bb9f34a43f3ea371a30e698802bb",
    ('rhh', 'include/constants/sound.h'): "f304f178686da44755cf7f11a45f9fc69265318019141e2cd54e85ca73de6de0",
    ('rhh', 'include/gba/defines.h'): "4e82e037973d235ed6195e0771cc049268b71d2a364031b9b1a6d816500877f4",
    ('rhh', 'data/battle_anim_scripts.s'): "99fb4f6ed6ad92a8d1eedb837cccf5d570116b38c408d5921d71b43522c2efb2",
    ('rhh', 'src/data/moves_info.h'): "31c841954be8ca3f24b48c49dc447cd90678c9530045f7c43772dcaea95ade1f",
    ('rhh', 'asm/macros/battle_anim_script.inc'): "b286e1216a3fa0e38269d15344e6ec9ee1aa435e4e3e2006868526a15413f777",
    ('rhh', 'include/constants/battle_anim_scripts.h'): "fa96a782d10280db04d3d4aa364948228c4a31371187d703f02978c7f7eb84d1",
    ('rhh', 'include/constants/battle_anim.h'): "e264098a4574f1a1e3c67dfce3aaf9d2f06ce7f9ab980ff60cbc400b7feb7ef8",
    ('rhh', 'include/constants/songs.h'): "0f72438198633285084a22a9ac2e2a9b87e15bb2b02604773e0352360fcca3ab",
    ('cfru', 'assembly/data/attack_anim_table.s'): "779d4bcf38bf832603e46a20e2ecfc5bcc72bef8f2f5a0a3ce547ae254393bc7",
    ('cfru', 'anim_defines.s'): "d633c0b7eec0d0aa54f6b8bed04f2003b1700df8ef3b83bd8a0cd138baf15319",
    ('cfru', 'include/constants/moves.h'): "94f69fe59f8e435af9bc7e429f3b45242696188c1e69310a45f1a9362388fe12",
    ('cfru', 'include/constants/songs.h'): "c7eaf72edcd9c8f5f8fd4f01d30907deeee0eca5ef42b1997ca3962d0aab89f5",
    ('firered', 'pokefirered.sym'): "6f9d2929b78d0b723180653082c9a115b4b876657af8ab1c0493b4d14151f7b0",
    ('firered', 'fr_songs.h'): "ae4166b40bdde0bc014657636f63b49ebe0d3e00f7fb61531c99bf714eba36b4",
}
TERMINALS = {"end", "return", "goto", "choosetwoturnanim"}
CONDITIONALS = {"jumpifcontest", "jumpargeq", "jumpreteq", "jumpretfalse", "jumprettrue",
                "jumpifmovetypeequal", "jumpifmoveturn", "jumpifdoublebattle"}
TRANSFERS = TERMINALS - {"end", "return"} | CONDITIONALS | {"call"}
OPERATORS = {"+", "-", "*", "/", "|", "&", "^", "<<", ">>", "%"}
ASM_LABEL = re.compile(r"^([A-Za-z_.][\w.]*)::{0,1}\s*(.*)$")
NUMBER = re.compile(r"(?:0x[0-9a-f]+|\d+)$", re.I)
WORD = re.compile(r"\b[A-Za-z_]\w*\b")


def pinned_file(folder, relative, project):
    path = folder / relative
    data = path.read_bytes()
    expected = INPUT_HASHES[project, relative]
    if hashlib.sha256(data).hexdigest() != expected:
        raise ValueError(f"{path} does not match the pinned {project} revision")
    return data.decode("utf-8")


def symbol_key(name):
    return re.sub(r"[^A-Z0-9]", "", name.upper())


def render_op(op, args):
    return op + (" " + ", ".join(args) if args else "")


def parse_op(line):
    """Split a canonical or GAS instruction into its opcode and expression operands.

    GAS permits whitespace instead of commas. Spaces in RGB(), arithmetic and
    bit-mask expressions remain inside the operand. A standalone minus is binary,
    whereas the minus in '8 -3' begins a second (negative) GAS argument.
    """
    fields = line.strip().split(None, 1)
    if len(fields) == 1:
        return fields[0].lower(), []
    text = fields[1]
    args = []
    item = ""
    tokens = []
    depth = 0
    for ch in text + ",":
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if depth or (ch != "," and not ch.isspace()):
            item += ch
            continue
        if item:
            tokens.append(item)
            item = ""
        if ch == ",":
            pending = ""
            for token in tokens:
                if token in OPERATORS or (pending and pending.split()[-1] in OPERATORS):
                    pending += " " + token
                elif pending:
                    args.append(pending)
                    pending = token
                else:
                    pending = token
            if pending:
                args.append(pending)
            tokens.clear()
    if depth:
        raise ValueError(f"unbalanced expression in {line}")
    return fields[0].lower(), args


def shared_symbol(name, available):
    # FireRed and Emerald expose some of the same animation tables with
    # different linkage. C decompilation names use s for static, g for global.
    if name in available:
        return name
    if name and name[0] in "sg" and len(name) > 1 and name[1].isupper():
        alias = ("g" if name[0] == "s" else "s") + name[1:]
        if alias in available:
            return alias
    return None


def expanded_move_ids():
    header = (ROOT / "include/constants/cfru_data.h").read_text()
    defines = dict(re.findall(r"^#define (\w+) (\w+)$", header, re.M))
    def value(name):
        while not name.isdecimal():
            name = defines[name]
        return int(name)
    return (*range(value("CFRU_FIRST_MOVE"), value("CFRU_LAST_MOVE") + 1),
            *range(value("CFRU_FIRST_Z_MOVE"), value("CFRU_LAST_GIMMICK_MOVE") + 1))


def read_catalog():
    symbols = {int(i): name for name, i in re.findall(
        r"^#define MOVE_(\w+) (\d+)$", (ROOT / "include/constants/cfru_data.h").read_text(), re.M)}
    with ZipFile(DATA / "catalog.zip") as archive:
        names = json.loads(archive.read("text588"))
        data = archive.read("anim")
    animations = {}
    offset = 0
    record = 501
    while offset < len(data):
        length, = struct.unpack_from("<I", data, offset)
        offset += 4
        animations[record] = data[offset:offset + length]
        offset += length
        record += 1
    assert offset == len(data)
    # The inherited HG placeholder has a stable program regardless of how many moves use it.
    shared_digest = "bfc4a40c27f804142ef9d637dbea5d8958f6c60bf74469bb5fd9c51a4681928c"
    palette_prefix = struct.pack("<7I", 45, 33, 5, 0, 1, 10, 0)
    result = {}
    for i in expanded_move_ids():
        display = names[i - 468]
        name = symbols.get(i) or re.sub(r"[^A-Z0-9]+", "_", display.upper()).strip("_")
        code = animations[i]
        baseline = "shared_hg_default" if hashlib.sha256(code).hexdigest() == shared_digest else (
            "diamond_plus_type_flash" if code.startswith(palette_prefix) else "hg_adaptation")
        row = result.setdefault(name, {"name": display, "ids": [], "baseline": baseline})
        assert row["baseline"] == baseline
        row["ids"].append(i)
    return result


def definitions(text):
    values = {}
    for raw in text.splitlines():
        line = raw.partition("@")[0].partition("//")[0].strip()
        m = re.match(r"(?i)\.(?:equ|set)\s+(\w+),\s*(.+)$", line)
        if not m:
            m = re.match(r"#define\s+(\w+)\s+(.+)$", line)
        if m:
            values[m[1]] = m[2].strip()
    return values


def enum_constants(text):
    """Read the simple source enums used by battler selectors, shake modes, types and terrains."""
    constants = {}
    uncommented = re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.S)
    for match in re.finditer(r"\benum[^{};]*\{([^{}#]+)\}", uncommented):
        previous = None
        for item in match[1].split(","):
            part = item.strip()
            if not part:
                continue
            name, eq, val = part.partition("=")
            name = name.strip()
            if not re.fullmatch(r"[A-Z][A-Z_0-9]*", name):
                break
            constants[name] = val.strip() if eq else "0" if previous is None else previous + " + 1"
            previous = name
    return constants


def move_bindings(text):
    starts = list(re.finditer(r"^\s*\[MOVE_(\w+)\]\s*=", text, re.M))
    table = {}
    for i, move in enumerate(starts):
        block = text[move.end():starts[i + 1].start() if i + 1 < len(starts) else len(text)]
        field = re.search(r"\.battleAnimScript\s*=\s*([^,;]+)", block)
        if field:
            table[symbol_key(move[1])] = re.findall(r"gBattleAnimMove_\w+", field[1])
    return table


class Macros:
    """Expand RHH convenience macros using the actual pinned macro definitions."""

    def __init__(self, text):
        self.macros = {}
        for m in re.finditer(r"^\s*\.macro (\w+)([^\n]*)\n(.*?)^\s*\.endm", text, re.M | re.S):
            name, params, body = m.groups()
            body = [ln.partition("@")[0].strip() for ln in body.splitlines()]
            if any(re.match(r"\.(?:byte|[24]byte)\b", ln) for ln in body):
                continue  # primitive VM instruction; keep its symbolic argument list
            if name in CONDITIONALS:
                continue  # retain the high-level conditional and both branches
            args = {}
            for param in params.split(","):
                key, _, default = param.strip().replace(":req", "").partition("=")
                if key:
                    args[key] = default
            self.macros[name.lower()] = (args, body)

    def expand(self, line):
        op, args = parse_op(line)
        if op not in self.macros:
            yield render_op(op, args)
            return
        defaults, lines = self.macros[op]
        params = dict(defaults)
        for i, arg in enumerate(args):
            key, eq, val = arg.partition("=")
            if eq:
                if key not in params:
                    raise ValueError(f"{op} has no parameter {key}")
                params[key] = val
            else:
                params[list(params)[i]] = arg
        active = [True]
        for ln in lines:
            if not ln:
                continue
            ln = re.sub(r"\\(\w+)", lambda m: params[m[1]], ln)
            if ln.startswith(".ifnb") or ln.startswith(".ifb"):
                has_value = bool(ln.partition(" ")[2].strip())
                active.append(has_value if ln.startswith(".ifnb") else not has_value)
            elif ln.startswith(".if "):
                # This conditional is the shake macro's argument validation, with
                # no emitted instructions in either arm.
                active.append(False)
            elif ln == ".else":
                active[-1] = not active[-1]
            elif ln == ".endif":
                active.pop()
            elif all(active) and not ln.startswith((".error", ".warning")):
                yield from self.expand(ln)


@dataclass
class Line:
    number: int
    instruction: str


class Assembly:
    def __init__(self, text):
        self.blocks = {}
        self.locations = {}
        self.credits = {}
        self.following = {}
        self.templates = {}
        previous = None
        credit = None
        for number, raw in enumerate(text.splitlines(), 1):
            if attribution := re.match(r"\s*@;?\s*Credits to\s+(.+)", raw, re.I):
                credit = attribution[1].strip()
            line = raw.partition("@")[0].strip().rstrip(";")
            if not line:
                continue
            if match := ASM_LABEL.match(line):
                label, line = match.groups()
                if previous is not None:
                    self.following[previous] = label
                self.blocks[label] = []
                self.locations[label] = number
                if credit and credit != "-":
                    self.credits[label] = credit
                credit = None
                previous = label
            if previous is not None and line:
                if line.startswith(("objtemplate ", "objtemplate\t")):
                    self.templates[previous] = parse_op(line)[1]
                self.blocks[previous].append(Line(number, line))


def firered_symbols(text):
    result = {}
    for line in text.splitlines():
        fields = line.split()
        if len(fields) == 4:
            address, _, _, name = fields
            if not name.startswith((".", "$")):
                result[int(address, 16)] = name
    return result


def firered_move_table(text, constants):
    records = []
    for line in text.split("gMoveAnimations:", 1)[1].split(".pool", 1)[0].splitlines():
        if m := re.match(r"\s*\.word\s+(\w+)", line):
            records.append(m[1])
    mapped = {}
    for name, value in constants.items():
        match = re.fullmatch(r"MOVE_(\w+?)(?:_[PS])?", name)
        if match and NUMBER.fullmatch(value) and int(value, 0) < len(records):
            key = symbol_key(match[1])
            record = records[int(value, 0)]
            if key in mapped and mapped[key] != record:
                raise ValueError(f"{name} has distinct physical and special animation pointers")
            mapped[key] = record
    return mapped


# Same animation bytecode operations with different assembler mnemonics.
CFRU_OPS = {
    "pause": "delay", "waitanimation": "waitforvisualfinish", "endanimation": "end",
    "playsound1": "playse", "playsound2": "playsewithpan", "soundcomplex": "loopsewithpan",
    "playsoundwait": "waitplaysewithpan", "playsoundpanchange": "panse",
    "playsoundpanchange2": "panse_adjustnone", "playsoundpanchange3": "panse_adjustall",
    "waitforsound": "waitsound", "pancontrol": "setpan", "stopmusic": "stopsound",
    "loadbg1": "fadetobg", "loadbg2": "changebg", "loaddefaultbg": "restorebg",
    "choosebg": "fadetobgfromset", "resetblends": "blendoff", "set_bldcnt": "setbldcnt",
    "pokespritetobg": "monbg", "pokespritefrombg": "clearmonbg",
    "pokespritetobg2": "monbg_static", "pokespritefrombg2": "clearmonbg_static",
    "leftbankbg_over_partnerbg": "splitbgprio", "bankbg_over_partnerbg": "splitbgprio_all",
    "leftopponentbankbg_over_partnerbg": "splitbgprio_foes",
    "makebankinvisible": "invisible", "makebankvisible": "visible",
    "jumpifargmatches": "jumpargeq", "jumpifnotinbattle": "jumpifcontest",
}
BATTLERS = {"bank_attacker":"ANIM_ATTACKER", "bank_target":"ANIM_TARGET",
            "attacker_partner":"ANIM_ATK_PARTNER", "target_partner":"ANIM_DEF_PARTNER",
            "side_attacker":"ANIM_ATK_PARTNER", "side_target":"ANIM_DEF_PARTNER"}


class Importer:
    def __init__(self, rhh, cfru, symbols):
        def read(folder, path):
            return pinned_file(folder, path, "rhh" if folder == rhh else "cfru")

        rhh_text = read(rhh, "data/battle_anim_scripts.s")
        cfru_text = read(cfru, "assembly/data/attack_anim_table.s")
        cfru_defs = read(cfru, "anim_defines.s")
        self.rhh = Assembly(rhh_text)
        self.cfru = Assembly(cfru_text)
        self.macros = Macros(read(rhh, "asm/macros/battle_anim_script.inc"))
        self.rhh_moves = move_bindings(read(rhh, "src/data/moves_info.h"))
        self.cfru_moves = firered_move_table(cfru_text, definitions(read(cfru, "include/constants/moves.h")))
        self.cfru_defs = definitions(read(cfru, "asm_defines.s")) | definitions(cfru_defs) | definitions(cfru_text)
        self.symbols = symbols
        self.rhh_constants = {}
        for header in ("include/constants/battle_anim_scripts.h", "include/constants/battle_anim.h",
                       "include/constants/battle.h", "include/constants/pokemon.h", "include/constants/rgb.h",
                       "include/constants/sound.h", "include/gba/defines.h"):
            header_text = read(rhh, header)
            self.rhh_constants.update(definitions(header_text))
            self.rhh_constants.update(enum_constants(header_text))
        self.blocks = {}
        self.fallthrough = {}
        self.templates = {}
        self.unsupported = defaultdict(set)
        self.used_constants = {}
        self.source_constants = {}

    def entry(self, name):
        # CFRU supplies distinct Max choreography, Court Change's switching balls,
        # Decorate's heart shower and the actual split animation for Shell Side Arm.
        if (name.startswith(("MAX_", "G_MAX_")) or
                name in {"COURT_CHANGE", "DECORATE", "SHELL_SIDE_ARM", "LEECH_FANG", "STEELY_HIT"}):
            ptr = self.cfru_moves[symbol_key(name)]
            if NUMBER.fullmatch(ptr):
                target = self.symbols[int(ptr, 0)]
                if not target.startswith("Move_"):
                    raise ValueError(f"unexpected FireRed animation {ptr} ({target})")
                label, = self.rhh_moves[symbol_key(target[5:])]
                return label, "firered_alias", target
            return "CFRU_" + ptr, "cfru", ""
        label, = self.rhh_moves[symbol_key(name)]
        return label, "rhh", ""

    def address_name(self, token):
        raw = self.cfru_defs.get(token, token)
        if not NUMBER.fullmatch(raw):
            return token
        address = int(raw, 0)
        return self.symbols.get(address, self.symbols.get(address & ~1, token))

    def branch_target(self, token):
        if token in self.cfru.blocks:
            return "CFRU_" + token
        name = self.address_name(token)
        if name.startswith("Move_") and symbol_key(name[5:]) in self.rhh_moves:
            target, = self.rhh_moves[symbol_key(name[5:])]
            return target
        if name == "UnsetPsychicBackground":
            # FireRed restores the background, sets register 7 to 0xffff and
            # waits for the fade. RHH renamed precisely that routine.
            return "UnsetBackground"
        if name in self.rhh.blocks:
            return name
        return None

    def convert_cfru(self, line, label):
        op, args = parse_op(line)
        if op == "unsetscrollingbg":
            yield from ("restorebg", "waitbgfadeout", "setarg 7, 65535", "waitbgfadein")
            return
        op = CFRU_OPS.get(op, op)
        if op in TRANSFERS:
            slots = range(len(args)) if op == "choosetwoturnanim" else [-1]
            for slot in slots:
                target = self.branch_target(args[slot])
                if target is None:
                    self.unsupported[label].add(f"{op} {args[slot]} ({self.address_name(args[slot])})")
                    yield render_op("external" + op, args)
                    if op == "goto":
                        yield "end"
                    return
                args[slot] = target
        if op == "launchtemplate":
            template, location, count, *parameters = args
            if int(count, 0) != len(parameters):
                raise ValueError(f"sprite argument count in {line}")
            bits = [s.strip() for s in location.split("|")]
            battler = "ANIM_TARGET" if "TEMPLATE_TARGET" in bits else "ANIM_ATTACKER"
            priority = [b for b in bits if b not in {"TEMPLATE_ATTACKER", "TEMPLATE_TARGET"}]
            template = self.address_name(template)
            if template in self.cfru.templates:
                fields = self.cfru.templates[template]
                if len(fields) != 7:
                    raise ValueError(f"malformed objtemplate {template}: {fields}")
                self.templates[template] = dict(zip(("tile", "palette", "oam", "anims", "images", "affine", "callback"), fields))
                for field in ("oam", "anims", "images", "affine", "callback"):
                    self.templates[template][field] = self.address_name(self.templates[template][field])
            args = [template, battler, " | ".join(priority) or "0", *parameters]
            op = "createsprite"
        elif op in {"launchtask", "launchsoundtask"}:
            sound_task = op == "launchsoundtask"
            task = self.address_name(args[0])
            count_at = 1 if sound_task else 2
            if int(args[count_at], 0) != len(args) - count_at - 1:
                raise ValueError(f"task argument count in {line}")
            args = [task, *args[1:count_at], *args[count_at + 1:]]
            op = "createsoundtask" if sound_task else "createvisualtask"
        elif op == "setblends":
            packed = int(args[0], 0)
            op, args = "setalpha", [str(packed & 255), str(packed >> 8)]
        elif op in {"playse", "playsewithpan", "panse", "panse_adjustnone", "panse_adjustall",
                    "waitplaysewithpan", "loopsewithpan"} and NUMBER.fullmatch(args[0]):
            # Song numbers differ across games. Resolve the *FireRed* symbol before a DS lookup.
            args[0] = self.firered_sounds.get(int(args[0], 0), "FR_SE_" + args[0])
        args = [BATTLERS.get(value.lower(), value) for value in args]
        yield render_op(op, args)

    def build_blocks(self, roots):
        pending = list(roots)
        while pending:
            label = pending.pop()
            if label in self.blocks:
                continue
            cfru = label.startswith("CFRU_")
            asm = self.cfru if cfru else self.rhh
            name = label[5:] if cfru else label
            code = []
            for line in asm.blocks[name]:
                if line.instruction.startswith("."):
                    raise ValueError(f"unexpected directive at {label}:{line.number}: {line.instruction}")
                try:
                    expanded = self.convert_cfru(line.instruction, label) if cfru else self.macros.expand(line.instruction)
                    for item in expanded:
                        op, args = parse_op(item)
                        code.append(item)
                        if op in TRANSFERS:
                            pending.extend(args if op == "choosetwoturnanim" else args[-1:])
                        if op in TERMINALS:
                            break
                except Exception as exc:
                    raise ValueError(f"{label}:{line.number}: {line.instruction}: {exc}") from exc
                if code and parse_op(code[-1])[0] in TERMINALS:
                    break
            if not code or parse_op(code[-1])[0] not in TERMINALS:
                successor = ("CFRU_" if cfru else "") + asm.following[name]
                self.fallthrough[label] = successor
                pending.append(successor)
            self.blocks[label] = code

    def collect_constants(self):
        for source, defs in (("rhh", self.rhh_constants), ("cfru", self.rhh_constants | self.cfru_defs)):
            result = {}
            pending = [name for block, commands in self.blocks.items() if block.startswith("CFRU_") == (source == "cfru")
                       for command in commands for name in WORD.findall(command) if name in defs]
            while pending:
                name = pending.pop()
                if name in result:
                    continue
                expression = defs[name]
                if NUMBER.fullmatch(expression) and int(expression, 0) >= 0x08000000:
                    continue  # code addresses must never enter the DS program
                result[name] = expression
                pending.extend(arg for arg in WORD.findall(expression) if arg in defs)
            self.source_constants[source] = dict(sorted(result.items()))
        # Keep a common lookup for source-independent consumers. Scripts that evaluate
        # engine-specific enum values should select the per-source map using the block name.
        self.used_constants = self.source_constants["cfru"] | self.source_constants["rhh"]


def json_map(values, indent=2):
    # One instruction per line for control flow blocks; one row per catalogue move.
    return json.dumps(values, ensure_ascii=False, indent=indent) + "\n"


def verify(catalog, programs):
    """Verify every entry, transfer and continuously executed block in the exported graph."""
    blocks, following = programs["blocks"], programs["fallthrough"]
    ids = [i for row in catalog.values() for i in row["ids"]]
    if set(ids) != set(expanded_move_ids()) or len(set(ids)) != len(ids):
        raise ValueError("expanded DS move catalogue is incomplete")
    pending = [r["entry"] for r in catalog.values()]
    reached = set()
    while pending:
        block = pending.pop()
        if block in reached:
            continue
        reached.add(block)
        if block not in blocks:
            raise ValueError(f"unresolved control flow target {block}")
        commands = blocks[block]
        for line in commands:
            opcode, operands = parse_op(line)
            if opcode in TRANSFERS:
                pending.extend(operands if opcode == "choosetwoturnanim" else operands[-1:])
        ends = bool(commands and parse_op(commands[-1])[0] in TERMINALS)
        if ends == (block in following):
            raise ValueError(f"missing or unreachable fallthrough for {block}")
        if not ends:
            pending.append(following[block])
    if reached != set(blocks):
        raise ValueError("generated animation graph contains orphan blocks")


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--rhh", type=Path, required=True)
    cli.add_argument("--cfru", type=Path, required=True)
    cli.add_argument("--firered-symbols", type=Path, required=True)
    cli.add_argument("--output", type=Path, default=OUTPUT)
    cli.add_argument("--check", action="store_true", help="verify that all generated files match the committed data")
    args = cli.parse_args()
    symbols = firered_symbols(pinned_file(args.firered_symbols.parent, args.firered_symbols.name, "firered"))
    importer = Importer(args.rhh, args.cfru, symbols)
    text = pinned_file(args.firered_symbols.parent, "fr_songs.h", "firered")
    importer.firered_sounds = {int(v, 0): k for k,v in definitions(text).items()
                              if k.startswith("SE_") and NUMBER.fullmatch(v)}
    catalog = read_catalog()
    for name, row in catalog.items():
        label, source, alias = importer.entry(name)
        asm = importer.cfru if source == "cfru" else importer.rhh
        row.update(entry=label, source=source, source_line=asm.locations[label.removeprefix("CFRU_")])
        if source == "cfru":
            row["credit"] = asm.credits.get(label.removeprefix("CFRU_"), "Skeli")
        if alias:
            row["alias"] = alias
    importer.build_blocks(row["entry"] for row in catalog.values())
    importer.collect_constants()
    programs = {"blocks":dict(sorted(importer.blocks.items())), "fallthrough":dict(sorted(importer.fallthrough.items())),
                "cfru_templates":dict(sorted(importer.templates.items())), "constants":dict(sorted(importer.used_constants.items())), "source_constants":importer.source_constants}
    if not args.check:
        args.output.mkdir(exist_ok=True, parents=True)
    verify(catalog, programs)
    for filename, value in (("catalog", catalog), ("programs", programs),
                            ("unsupported", {k:sorted(v) for k,v in sorted(importer.unsupported.items())})):
        path = args.output / (filename + ".json")
        rendered = json_map(value)
        if args.check:
            if not path.is_file() or path.read_text() != rendered:
                raise SystemExit(f"Outdated generated animation data: {path}")
        else:
            path.write_text(rendered)
    print(f"{len(catalog)} named moves, {len(importer.blocks)} blocks, "
          f"{len(importer.templates)} CFRU sprite templates, {len(importer.unsupported)} blocks with external code.")


if __name__ == "__main__":
    main()
