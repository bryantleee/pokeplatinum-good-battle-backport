"""Append enhanced text to Platinum's original bank and preserve its cipher key."""
import json
import sys
from pathlib import Path

base, *additions, output = map(Path, sys.argv[1:])
bank = json.loads(base.read_text())
for source in additions:
    by_id = {message["id"]: i for i, message in enumerate(bank["messages"])}
    for message in json.loads(source.read_text()):
        if message["id"] in by_id:
            bank["messages"][by_id[message["id"]]].update(message)
        else:
            bank["messages"].append(message)
output.write_text(json.dumps(bank, ensure_ascii=False, indent=2) + "\n")
