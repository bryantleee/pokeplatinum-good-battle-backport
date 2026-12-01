"""Translate the donor's extended Diamond battle bytecode to Platinum assembly."""

import re, struct, xml.etree.ElementTree as ET, json
from pathlib import Path
import os

d = Path(
    os.environ.get("DIAMOND_BACKPORT", "../pokediamond-good-battle-backport")
).resolve()
build = d / "build/diamond.us.cfru"


def narc(file):
    data = file.read_bytes()
    fat = data.index(b"BTAF")
    img = data.index(b"GMIF") + 8
    return [
        data[img + a : img + b]
        for a, b in struct.iter_unpack(
            "<II",
            data[fat + 12 : fat + 12 + 8 * struct.unpack_from("<H", data, fat + 8)[0]],
        )
    ]


def table(file):
    return Path("generated", file + ".txt").read_text().splitlines()


def norm(v):
    return re.sub(
        r"({STRVAR_[^}]+), 0}",
        r"\1}",
        v.replace("\\n", "\n").replace("\\r", "\r").replace("\\f", "\f"),
    )


def fix(v):
    return re.sub(
        r"({STRVAR_[^}]+)}",
        r"\1, 0}",
        v.replace("\\n", "\n").replace("\\r", "\r").replace("\\f", "\f"),
    )


bank = json.loads(Path("res/text/battle_strings.json").read_text())
byText = {norm("".join(m.get("en_US", []))): i for i, m in enumerate(bank["messages"])}
old = ET.parse(build / "messages/0324.gmm").getroot().findall("row")
base = ET.parse(d / "files/msgdata/msg/narc_0324.gmm").getroot().findall("row")


def message(i):
    v = old[i].find("language").text or ""
    if i < len(base):
        if i < len(bank["messages"]) and norm(
            "".join(bank["messages"][i].get("en_US", []))
        ) == v.replace("\\n", "\n").replace("\\r", "\r").replace("\\f", "\f"):
            return i
        match = byText.get(
            v.replace("\\n", "\n").replace("\\r", "\r").replace("\\f", "\f")
        )
        if match is not None:
            return match
    # One identical numeric translation is used for both immediate and dynamic IDs.
    new = 1300 + i - 1260 if i >= 1260 else 1510 + i
    while len(bank["messages"]) <= new:
        j = len(bank["messages"])
        bank["messages"].append(
            {"id": f"BattleStrings_Text_Expansion{j}", "en_US": ["-"]}
        )
    bank["messages"][new]["en_US"] = [fix(v) or "-"]
    return new


for i in range(1260, len(old)):
    message(i)
macs = Path("asm/macros/btlcmd.inc").read_text()
defs = {}
for name, args, body in re.findall(
    r"^    \.macro (\w+)([^\n]*)\n(.*?)^    \.endm", macs, re.M | re.S
):
    cmd = re.search(r"\.long (BTLCMD_\w+)", body)
    if cmd:
        defs[cmd[1]] = name, args.strip().split(", ") if args.strip() else [], body
cmds = [
    defs[name]
    for name in re.findall(
        r"^ScriptCommand\((\w+),",
        Path("include/data/scripts/btlcmd.h").read_text(),
        re.M,
    )
    if name in defs
]
assert len(cmds) == 223, len(cmds)
cmds[218] = cmds[222]
cmds[219] = ("CfruAction", ["action", "jump"], "")
tags = table("battle_message_tags")
vars = table("battle_script_vars")
ops = table("battle_script_opcodes")


def decode(raw):
    words = struct.unpack("<" + "i" * (len(raw) // 4), raw)
    rows = []
    labels = set()
    i = 0
    while i < len(words):
        start = i
        op = words[i]
        i += 1
        assert 0 <= op <= 219, (op, start)
        name, args, body = cmds[op]
        if op in (18, 19, 21, 22):
            tag = words[i + 1]
            args = args[
                : 2 + (tag > 0) + (tag > 8) + (tag > 30) + (tag > 51) + 2 * (tag > 59)
            ]
        n = len(args)
        values = words[i : i + n]
        assert len(values) == n, (start, name)
        i += n
        result = []
        for a, v in zip(args, values):
            if a.startswith("jump"):
                target = i + v
                labels.add(target)
                value = f"_{target:03d}"
            elif a == "subscript" and v >= 293:
                value = str(v + 4)
            elif name == "CheckItemHoldEffect" and a == "effect" and v >= 512:
                value = str(v + 3)
            elif a == "msg_id":
                value = bank["messages"][message(v)]["id"]
            elif a == "tag" and v < len(tags):
                value = tags[v]
            elif (
                a == "op"
                and name
                in (
                    "CompareVarToValue",
                    "CompareMonDataToValue",
                    "UpdateVar",
                    "UpdateMonData",
                    "UpdateVarFromVar",
                    "UpdateMonDataFromVar",
                    "CompareVarToVar",
                    "CompareMonDataToVar",
                )
                and 0 <= v < len(ops)
            ):
                value = ops[v]
            elif (
                a in ("var", "src", "dst", "lhs", "rhs")
                and "Var" in name
                and "MonData" not in name
                and 0 <= v < len(vars)
            ):
                value = vars[v]
            elif v > 65535:
                value = hex(v)
            else:
                value = str(v)
            result.append(value)
        rows.append(
            (start, "    " + name + (" " + ", ".join(result) if result else ""))
        )
    assert labels <= {p for p, _ in rows}, labels - {p for p, _ in rows}
    return (
        '#include "macros/btlcmd.inc"\n\n'
        + "\n".join((f"_{p:03d}:\n" if p in labels else "") + line for p, line in rows)
        + "\n"
    )


def write_banks():
    for bankname, local in [("be_seq", "effects"), ("sub_seq", "subscripts")]:
        origdir = d / "files/battle/skill" / bankname
        modern = narc(build / "files/battle/skill" / f"{bankname}.narc")
        original = [p.read_bytes() for p in sorted(origdir.glob("*.bin"))]
        home = Path("res/battle/scripts") / local
        out = home / "cfru"
        out.mkdir(exist_ok=True)
        if local == "subscripts":
            names = (home / "sub_seq.order").read_text().splitlines()
        else:
            names = [f"effect_script_{j:04d}" for j in range(277)]
        use = names.copy()
        base_len = len(original)
        print(local, len(original), len(modern))
        srcs = {
            int(p.stem[:4]): p.stem
            for p in (d / "backport/scripts" / bankname).glob("*.s")
        }
        for j, data in enumerate(modern):
            if j < base_len and data == original[j]:
                continue
            name = (
                names[j]
                if j < base_len
                else f"effect_script_{j:04d}"
                if local == "effects"
                else "subscript_cfru_" + srcs.get(j, f"{j:04d}_unused")
            )
            try:
                s = decode(data)
            except Exception as e:
                raise RuntimeError((bankname, j, srcs.get(j))) from e
            (out / (name + ".s")).write_text(s)
            if j < base_len:
                use[j] = "cfru/" + name
            else:
                use.append("cfru/" + name)
        if local == "subscripts":
            (out / "sub_seq.order").write_text(
                "\n".join(n.split("/")[-1] for n in use) + "\n"
            )
        var = "effect_script_files" if local == "effects" else "subscript_files"
        (home / "cfru/meson.build").write_text(
            var
            + " = files(\n"
            + "".join(
                "    '" + ("" if "/" in n else "../") + n.split("/")[-1] + ".s',\n"
                for n in use
            )
            + ")\n"
            + (
                "sub_seq_narc_order = files('sub_seq.order')\n"
                if local == "subscripts"
                else ""
            )
        )
    for script in ("effects", "subscripts"):
        p = Path("res/battle/scripts", script, "meson.build")
        if "get_option" not in p.read_text():
            p.write_text(
                p.read_text() + "\nif get_option('cfru')\n    subdir('cfru')\nendif\n"
            )
    for j, v in json.loads(
        (d / "backport/messages/0558_trainer_slides.json").read_text()
    ).items():
        dest = 3000 + int(j) - 2386
        while len(bank["messages"]) <= dest:
            bank["messages"].append(
                {
                    "id": f"BattleStrings_Text_Expansion{len(bank['messages'])}",
                    "en_US": ["-"],
                }
            )
        bank["messages"][dest]["en_US"] = [fix(v)]
    p = Path("res/text/cfru/battle_strings.json")
    p.parent.mkdir(exist_ok=True, parents=True)
    p.write_text(json.dumps(bank, ensure_ascii=False, indent=2) + "\n")


if __name__ == "__main__":
    write_banks()
