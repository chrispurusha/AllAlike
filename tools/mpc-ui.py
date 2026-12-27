#!/usr/bin/env python3
"""mpc-ui.py - a plug-in's MPC screen from its mpc/ui.json (Docs/mpc-screens.md).

    mpc-ui.py <product folder> --params build/mpc/params.json --out "<plug-in folder>/Plugin Skins" --sdk <the MPC SDK>

The SDK's own tools/gen_ui.py does the work and says what ui.json may hold. On top of it a page may have:
    "key", "sub"     which of the six function keys the page is on, and its place behind it (0-7)
    "headings"       [{"slot": 0-15, "text": "FILTER", "colour": "AARRGGBB"}], over the row the slot is in
and a control:
    "label"          the name shown, in place of the parameter's own
    "nth"            which one, where the MPC's 31 characters leave several parameters with one name
And at the top "knobs" and "shiftKnobs", [[parameter, label], ...]: an effect's knobs on the MPC Sample, for its plugin.json.
"""
import argparse
import copy
import json
import os
import shutil
import sys
import tempfile

ap = argparse.ArgumentParser()
ap.add_argument("product")
ap.add_argument("--params", required=True)
ap.add_argument("--out", required=True)
ap.add_argument("--sdk", required=True)
args = ap.parse_args()
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(args.sdk, "tools"))
import gen_ui as g  # noqa: E402

path = os.path.join(args.product, "mpc", "ui.json")
spec = json.load(open(path, encoding="utf-8"))
pages = spec["pages"]
knobs = {k: spec.pop(k) for k in ("knobs", "shiftKnobs") if k in spec}
extra = []                      # per page: key, sub, headings, labels by slot
for page in pages:
    labels = {}
    for i, c in enumerate(page["controls"]):
        if isinstance(c, dict):
            labels[i] = c.pop("label", None)
            nth = c.pop("nth", 1)
            if nth > 1:
                c["param"] += "\n%d" % nth
    extra.append({"key": page.pop("key"), "sub": page.pop("sub"), "headings": page.pop("headings", []), "labels": labels})

plain_lookup = g.ParamTable.lookup


def lookup(table, name, where):
    if "\n" in name:
        name, nth = name.split("\n")
        same = [p for p in table.params if p.name == name]
        if len(same) >= int(nth):
            return same[int(nth) - 1]
    return plain_lookup(table, name, where)


def value(o, key):
    return next(v for k, v in o if k == key)


def put(o, key, new):
    o[:] = [(k, new if k == key else v) for k, v in o]


plain_tui, plain_qlinks, plain_tab = g.build_tui, g.build_qlinks, g.tab_component


def tab_component(page, style, more=()):
    here = extra[page.at]
    shown = list(more)
    for h in here["headings"]:
        row, col = divmod(h["slot"], 4)
        shown.append(g.entry("heading %d" % h["slot"], "Label",
                             g.label_data("Text", h.get("colour", style["text"]), 22.0, "left", h["text"], "Regular"),
                             "%d %d %d 22" % (g.SLOT_X[col], g.SLOT_Y[row] - 33, h.get("width", 1) * 320 - 46), "No", "Show", "Always",
                             remap=[("Data", "Parameter 0")]))
    return plain_tab(page, style, shown)


def build_tui(pages, params, style, *rest, **named):
    for i, p in enumerate(pages):
        p.at = i
    tui = plain_tui(pages, params, style, *rest, **named)
    data = value(tui, "pageData")
    defs = value(value(data, "componentDefinitions"), "localComponentDefinitions")
    by_name = {value(d, "key"): value(d, "value") for d in defs}
    made = {}
    for page, tab in zip(pages, value(data, "tabs")):
        here = extra[page.at]
        put(tab, "fnKeyIndex", here["key"])
        put(tab, "fnKeySubIndex", here["sub"])
        entries = value(value(tab, "componentDefinition"), "componentsData")
        for slot, label in here["labels"].items():
            ctl = page.controls[slot]
            if not label or ctl.param is None:
                continue
            row, col = divmod(slot, 4)
            bounds = "%d %d %d %d" % (g.SLOT_X[col], g.SLOT_Y[row], g.SLOT_W, g.SLOT_H)
            mine = next(e for e in entries if named_type(e) == ctl.definition and at(e) == bounds)
            key = "%s: %s" % (ctl.definition, label)
            if key not in made:
                made[key] = relabelled(by_name[ctl.definition], label)
            set_type(mine, key)
    defs[0:0] = [g.obj(("key", k), ("value", v)) for k, v in made.items()]
    return tui


def named_type(e):
    return value(value(e, "componentData"), "type")


def set_type(e, name):
    put(value(e, "componentData"), "type", name)


def at(e):
    return value(value(e, "bounds"), "bounds")


def relabelled(component, label):
    c = copy.deepcopy(component)
    for e in value(c, "componentsData"):
        if value(value(e, "componentData"), "name") == "name":
            d = value(value(e, "componentData"), "data")
            put(d, "type", "Text")
            d.append(("text", label))
    return c


def build_qlinks(pages, params, *rest, **named):
    q = plain_qlinks(pages, params, *rest, **named)
    for page, entry in zip(pages, value(value(q, "Screen Mode Q-Links"), "map")):
        here = extra[page.at]
        put(entry, "Tab", here["key"] + 1)
        put(entry, "SubTab", here["sub"] + 1)
    first = [c.param.index for p in pages for c in p.controls if c.param is not None][:16]
    put(q, "Program Mode Q-Links", g.Obj(("Q-Link %d" % (i + 1), first[i] if i < len(first) else -1) for i in range(16)))
    return q


g.ParamTable.lookup, g.tab_component, g.build_tui, g.build_qlinks = lookup, tab_component, build_tui, build_qlinks
with tempfile.TemporaryDirectory() as tmp:
    plain = os.path.join(tmp, "ui.json")
    json.dump(spec, open(plain, "w", encoding="utf-8"))
    g.generate(args.params, plain, args.out, quiet=True, kit_cache=os.path.join(tmp, "kit"))
for name in ("TUI.json", "Q-Links.json"):   # without the indents: a third of the size. By line, not through json: keys may repeat
    path = os.path.join(args.out, name)
    lines = [line.strip() for line in open(path, encoding="utf-8")]
    open(path, "w", encoding="utf-8").write("".join(lines))
if knobs:
    listed = json.load(open(args.params, encoding="utf-8"))
    index = {p["name"]: p["index"] for p in listed.get("parameters") or listed["params"]}
    about = os.path.join(args.out, "..", "plugin.json")
    plugin = json.load(open(about, encoding="utf-8"))
    plugin.update({k: [{"parameter": index[name], "label": label} for name, label in v] for k, v in knobs.items()})
    json.dump(plugin, open(about, "w", encoding="utf-8"), indent=2)
images = os.path.join(args.product, "mpc", "browser_images")     # its tile in Sounds mode and its Track Edit icon
if os.path.isdir(images):
    shutil.copytree(images, os.path.join(args.out, "browser_images"), dirs_exist_ok=True)
print("==> screen: %d pages, %d controls" % (len(pages), sum(isinstance(c, dict) for p in pages for c in p["controls"])))
