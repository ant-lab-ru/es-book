"""
The one way to run the device description tools.

A description is the single source of truth, and several different things are
generated from it. They are separate modules because they have nothing in
common beyond the description, and one entry point because an author should not
have to remember which module writes what.

Without a generation flag nothing is written: the description is parsed and a
brief is printed — that it is valid, and how much is in it. That is the safe
thing to do by default, and it is also how a description is checked before
anything is generated from it. The parsed description in full is behind --json,
for when a size is not the one that was expected and the layout has to be read.

    python3 main.py devices/tcu/tcu-vd.json
    python3 main.py devices/tcu/tcu-vd.json --json
    python3 main.py devices/tcu/tcu-vd.json --dpi
    python3 main.py devices/tcu/tcu-vd.json --docs
    python3 main.py devices/tcu/tcu-vd.json --dad-xcp devices/tcu/tcu-device.json
    python3 main.py devices/tcu/tcu-vd.json --dpi --dad-simnet -o /tmp/generated
    python3 main.py logic/sbk.json --dpi -I ant-lib/components
"""

import json
import os
import sys
from argparse import ArgumentParser
from dataclasses import asdict

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "scripts"))

import dad_simnet_codegen
import dad_xcp_codegen
import das_xcp_codegen
import docs_codegen
import dpi_codegen
from description_parser import DEFAULT_LANG, LANGS, DescriptionError, param_attrs, parse_file

VD_VERSION = "v0.1"

# The interface comes first: a driver includes it, so a reader of the output
# sees them written in the order they depend on each other. The document
# depends on nothing and is written last, next to what it describes.
GENERATORS = ["dpi", "dad-simnet", "dad-xcp", "das-xcp", "docs"]

# --dad-xcp takes the description of the device to talk to. It is written as an
# optional value only so that the flag given without one can be answered in
# words of our own instead of argparse's 'expected one argument'.
NO_DEVICE = object()

# What the command line itself refuses, as opposed to what the parser refuses.
# It follows --lang for the same reason the parser messages do: the person
# reading it is the person who wrote the description.
MESSAGES = {
    "needs_device": {
        "ru": "генерация dad-xcp требует описания прибора, к которому генерируется доступ",
        "en": "--dad-xcp needs the description of the device the driver will talk to",
    },
    "relaxed_alone": {
        "ru": "--relaxed работает только вместе с --dad-xcp",
        "en": "--relaxed works with --dad-xcp only",
    },
    "json_with_generator": {
        "ru": "--json работает только без флагов генерации",
        "en": "--json works without a generation flag only",
    },
}

# The brief says the same things the error messages do, so it follows the same
# flag. It lives here and not in the catalogue of VD-xxx codes: that catalogue
# is for what went wrong, and every code in it must be reachable by a test.
BRIEF = {
    "valid": {"ru": "описание прибора '{name}' валидно", "en": "the description of device '{name}' is valid"},
    "enums": {"ru": "перечисления", "en": "enums"},
    "structs": {"ru": "структуры", "en": "structs"},
    "params": {"ru": "параметры", "en": "params"},
    "actions": {"ru": "действия", "en": "actions"},
    "data": {"ru": "данные параметров", "en": "param data"},
    "readable": {"ru": "читаемые", "en": "readable"},
    "largest": {"ru": "самый большой", "en": "largest"},
    "bytes": {"ru": "байт", "en": "bytes"},
}

# The last two lines of every run: one line saying what happened, and one word
# saying whether it worked. Whoever reads this reads it at the end of a build
# log, looking for the reason the build stopped, and should not have to know
# which of the things below was being done to tell.
OUTCOME = {
    "written": {"ru": "записано файлов: {count}", "en": "{count} files written"},
    "unchanged": {"ru": "всё уже было сгенерировано", "en": "everything was already generated"},
    "checked": {"ru": "описание проверено", "en": "the description is checked"},
    "invalid": {"ru": "описание невалидно", "en": "the description is not valid"},
    "unreadable": {"ru": "описание не прочитано", "en": "the description could not be read"},
    "failed": {"ru": "генерация не удалась", "en": "generation failed"},
    "arguments": {"ru": "неверные аргументы", "en": "bad arguments"},
}

DONE = "done"
ERROR = "error"


def finish(key, lang, ok=True, **fields):
    print(OUTCOME[key][lang].format(**fields))
    print(DONE if ok else ERROR)
    sys.exit(0 if ok else 1)


#########################################################
#       The brief
#
#       What is printed when nothing is generated. It
#       answers two questions and no others: is the
#       description valid, and how much is in it.
#########################################################


def attrs(params):
    """Only the attributes that are actually there, in the order the rules list them."""
    counted = [(attr, len([p for p in params if p.attr == attr])) for attr in param_attrs]
    return ", ".join(f"{attr} {count}" for attr, count in counted if count != 0)


def message(key, lang):
    return MESSAGES[key][lang]


def brief(pdesc, lang):
    def word(key):
        return BRIEF[key][lang]

    params = list(pdesc.params.values())
    readable = [param for param in params if param.readable]

    rows = [
        (word("enums"), len(pdesc.enums), ""),
        (word("structs"), len(pdesc.structs), ""),
        (word("params"), len(params), attrs(params)),
        (word("actions"), len(pdesc.actions), ""),
    ]
    sizes = []
    if params:
        largest = max(params, key=lambda param: param.data_size)
        sizes = [
            (word("data"), sum(param.data_size for param in params), word("bytes")),
            (word("readable"), sum(param.data_size for param in readable), word("bytes")),
            (word("largest"), largest.data_size, f'{word("bytes")}   {largest.name}'),
        ]

    label = max(len(row[0]) for row in rows + sizes)
    number = max(len(str(row[1])) for row in rows + sizes)

    out = [word("valid").format(name=pdesc.name), ""]
    out += [f"  {name:<{label}}   {value:>{number}}   {note}".rstrip() for name, value, note in rows]
    if sizes:
        out.append("")
        out += [f"  {name:<{label}}   {value:>{number}}   {note}".rstrip() for name, value, note in sizes]
    return "\n".join(out)


#########################################################
#       Running one generator
#########################################################


def out_root(args):
    """
    Without -o every generator writes next to the description, as it always
    has. With -o the same directories are made under one root, so asking for
    several at once still puts each one in a place of its own.
    """
    return args.out or os.path.dirname(os.path.abspath(args.description))


def out_dir(args, module):
    return os.path.join(out_root(args), module.OUT_DIR)


def run(name, args, pdesc, device):
    if name == "dpi":
        return dpi_codegen.generate(pdesc, out_dir(args, dpi_codegen))
    if name == "dad-simnet":
        return dad_simnet_codegen.generate(pdesc, out_dir(args, dad_simnet_codegen))
    if name == "das-xcp":
        return das_xcp_codegen.generate(pdesc, out_dir(args, das_xcp_codegen))
    if name == "docs":
        return docs_codegen.generate(pdesc, out_dir(args, docs_codegen))
    # The one generator whose directory is not a name it knows on its own: it
    # writes a driver per pair of a vd and a device, and the two together say
    # which directory that driver goes in.
    dad_dir = os.path.join(out_root(args), dad_xcp_codegen.out_dir_name(args.description, args.dad_xcp))
    return dad_xcp_codegen.generate(pdesc, device, dad_dir, strict=not args.relaxed)


#########################################################
#       Entry point
#########################################################


class Parser(ArgumentParser):
    """Argparse ends a run too, and a run ends the same way whatever ended it."""

    def error(self, message):
        self.print_usage()
        print(f"error: {message}")
        finish("arguments", DEFAULT_LANG, ok=False)


def parse_arguments():
    argparser = Parser(prog="vd", description=f"Virtual device tools {VD_VERSION}")
    argparser.add_argument("description", help="device description in JSON format")

    generators = argparser.add_argument_group("what to generate, nothing by default")
    generators.add_argument("--dpi", action="store_true", help="the device interface")
    generators.add_argument("--docs", action="store_true", help="the device document, for a person to read")
    generators.add_argument("--dad-simnet", action="store_true", help="the driver over the simnet model bus")
    generators.add_argument("--das-xcp", action="store_true", help="the server side: this device answering over XCP")
    generators.add_argument(
        "--dad-xcp",
        metavar="DEVICE",
        nargs="?",
        const=NO_DEVICE,
        help="the driver over XCP; DEVICE is the description of the device to talk to",
    )

    xcp = argparser.add_argument_group("the XCP driver only")
    xcp.add_argument("--relaxed", action="store_true", help="leave what the two descriptions disagree about unimplemented")

    argparser.add_argument("--json", action="store_true", help="print the parsed description in full instead of the brief")
    argparser.add_argument("-o", "--out", help="root for the generated directories, next to the description by default")
    argparser.add_argument(
        "-I",
        dest="include_path",
        action="append",
        default=[],
        metavar="PATTERN",
        help="where to look for included descriptions: a pattern standing for every directory it matches, "
             "such as 'devices/*'; the directory of the file that asks comes first anyway",
    )
    argparser.add_argument("--lang", choices=LANGS, default=DEFAULT_LANG, help="language of error messages")
    return argparser, argparser.parse_args()


def wanted(args):
    asked = {
        "dpi": args.dpi,
        "dad-simnet": args.dad_simnet,
        "dad-xcp": args.dad_xcp is not None,
        "das-xcp": args.das_xcp,
        "docs": args.docs,
    }
    return [name for name in GENERATORS if asked[name]]


def read(path, lang, search=()):
    try:
        return parse_file(path, search)
    except DescriptionError as err:
        print(f"error: {err.text(lang)}")
        finish("invalid", lang, ok=False)
    except OSError as err:
        print(f"error: {err}")
        finish("unreadable", lang, ok=False)


def main():
    argparser, args = parse_arguments()

    if args.dad_xcp is NO_DEVICE:
        argparser.error(message("needs_device", args.lang))

    asked = wanted(args)
    if "dad-xcp" not in asked and args.relaxed:
        argparser.error(message("relaxed_alone", args.lang))

    if asked and args.json:
        argparser.error(message("json_with_generator", args.lang))

    pdesc = read(args.description, args.lang, args.include_path)

    if not asked:
        print(json.dumps(asdict(pdesc), indent=2, ensure_ascii=False) if args.json else brief(pdesc, args.lang))
        finish("checked", args.lang)

    # The device is never assumed: talking to a device is talking to something
    # that has a description of its own, and which one it is has to be said.
    device = read(args.dad_xcp, args.lang, args.include_path) if args.dad_xcp else None

    count = 0
    for name in asked:
        try:
            written = run(name, args, pdesc, device)
        except DescriptionError as err:
            print(f"error: {err.text(args.lang)}")
            finish("failed", args.lang, ok=False)
        for path in written:
            print(path)
        count += len(written)

    finish("written", args.lang, count=count) if count else finish("unchanged", args.lang)


if __name__ == "__main__":
    main()
