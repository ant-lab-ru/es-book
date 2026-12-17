"""
Device interface generator: pdesc -> mnp-dpi.h, mnp-dpi.cpp

The description is the single source of truth: this module imports the parser
and gets pdesc from it. Generated is only the interface — a class per device
with a method per parameter and per action. What is behind those methods, and
whether there is a protocol behind them at all, the interface does not know.

    python3 ../main.py devices/tcu/tcu-vd.json --dpi   # -> devices/tcu/vd-dpi-autogen/
"""

import os

from description_parser import action_args_type, action_resp_type, array_suffix, c_device_name
from psig import PSIG_VERSION, psig_from

DPI_VERSION = "v0.1"

# One directory per generator: a device has one interface and any number of
# drivers, and mixing them would make it unclear what a stale file belongs to.
OUT_DIR = "vd-dpi-autogen"

INDENT = "    "

# A method nobody overrode is a method this driver does not do. The codes
# themselves live in a header of their own: they are the same for every
# device, so there is nothing about them to generate.
RC_HEADER = "ant-lib/dpi-rc.h"
RC_LIBRARY = "ant-dpi"
STUB_RC = "-DPI_ERR_Unsupported"

# Only an action takes a timeout, and it takes it without a default.
#
# A parameter is answered out of what the driver already has and written by
# sending, so neither of its methods has anything to wait for: they are
# expected to return at once, whatever the device is doing. An action is the
# only call that asks a question, so it is the only one that has to say how
# long the question is worth keeping. There is no default because a question
# nobody bounded is a question whose answer is thrown away, and that is not
# something to fall into by leaving an argument out.
TIMEOUT_TYPE = "uint32_t"
TIMEOUT_NAME = "timeout_ms"


#########################################################
#       Names
#
#       The names of the argument and response structures
#       are minted by description_parser, which reserves
#       them, so both sides always mean the same type.
#########################################################


def kebab(device_name):
    return device_name.lower().replace("_", "-")


def pascal(device_name):
    return "".join(part.capitalize() for part in device_name.replace("-", " ").replace("_", " ").split())


def class_name(pdesc):
    return f"{pascal(pdesc.name)}Dpi"


def file_base(pdesc):
    return f"{kebab(pdesc.name)}-dpi"


def owner_of(pdesc, node):
    """
    Whose generator minted the names around this node. A node that came in
    from an include was declared there, and its structures carry that name.
    """
    return node.origin or pdesc.name


def args_type(pdesc, action):
    return action_args_type(owner_of(pdesc, action), action.name)


def resp_type(pdesc, action):
    return action_resp_type(owner_of(pdesc, action), action.name)


def bases(pdesc):
    """
    Every interface a device presents: its own, and one per description it
    included. A device that included nothing presents its own even when that
    one is empty — there is still a class, and a driver of a device with
    nothing to say is still a driver of that device.
    """
    nodes = list(pdesc.params.values()) + list(pdesc.actions.values())
    own_class = [class_name(pdesc)] if not pdesc.components or any(not node.origin for node in nodes) else []
    return own_class + [f"{pascal(name)}Dpi" for name in pdesc.components]


def component_includes(pdesc):
    return [f'#include "ant-lib/{kebab(name)}-dpi.h"' for name in pdesc.components]


#########################################################
#       Blocks
#########################################################


def banner(pdesc, what):
    return [
        "// clang-format off",
        "",
        "/* DO NOT CHANGE THIS FILE!",
        f" * This is autogen file that describes {pdesc.name.upper()} virtual device {what}",
        " */",
        "",
    ]


def section(title):
    rule = "//" + "=" * 78
    return [rule, f"// {title}", rule, ""]


def doc(comment, indent=""):
    """A comment from the description becomes a doxygen block above the method."""
    return [f"{indent}/** {comment} */"] if comment else []


def with_trailing_comments(lines, comments):
    """Trailing '///<' of a block are aligned by the widest line of that block."""
    if not any(comments):
        return lines
    width = max(len(line) for line in lines)
    return [f"{line:<{width}}  ///< {comment}" if comment else line for line, comment in zip(lines, comments)]


def render_fields(fields):
    type_width = max(len(field.field_type) for field in fields)
    lines = [
        f"{INDENT}{field.field_type:<{type_width}} {field.name}{array_suffix(field.array)};" for field in fields
    ]
    return with_trailing_comments(lines, [field.comment for field in fields])


def render_struct(type_name, fields):
    return ["typedef struct", "{"] + render_fields(fields) + [f"}} {type_name};", ""]


def render_enum(enum):
    name_width = max(len(value.name) for value in enum.values)
    lines = [f"{INDENT}{value.name:<{name_width}} = {value.value}," for value in enum.values]
    body = with_trailing_comments(lines, [value.comment for value in enum.values])
    return [f"typedef enum : {enum.type}", "{"] + body + [f"}} {enum.name};", ""]


def render_layout_asserts(pdesc):
    """
    The description promises a layout: no padding between fields, sizeof equal
    to the size of the type. Nothing in C++ checks that promise, so the
    generator checks it.
    """
    structs = own(pdesc.structs)
    if not structs:
        return []
    width = max(len(f"sizeof({struct.name})") for struct in structs)
    lines = [
        f'static_assert({f"sizeof({struct.name})":<{width}} == {struct.mem_size}, "{struct.name} layout changed");'
        for struct in structs
    ]
    return section("Layout") + lines + [""]


#########################################################
#       Signatures
#########################################################


def argument(arg_type, name, array=()):
    """
    An argument is built as a pair: with a name for the declaration and without
    one for the stub definition, where none of the arguments is used and a name
    would only earn an 'unused parameter' warning.
    """
    suffix = array_suffix(array)
    return f"{arg_type} {name}{suffix}", f"{arg_type}{suffix}"


def param_value(param, const):
    """A scalar is passed by pointer, an array by itself: it is always whole."""
    prefix = "const " if const else ""
    if param.is_array:
        return argument(f"{prefix}{param.type}", "value", param.array)
    return argument(f"{prefix}{param.type}*", "value")


def param_signatures(param):
    """A 'wo' param has no getter, a 'ro' one has no setter."""
    out = []
    if param.readable:
        out.append(Method(param.comment, f"{param.name}_get", [param_value(param, const=False)]))
    if param.writable:
        out.append(Method(param.comment, f"{param.name}_set", [param_value(param, const=True)]))
    return out


def action_signature(pdesc, action):
    args = []
    if action.has_args:
        args.append(argument(f"const {args_type(pdesc, action)}*", "args"))
    if action.has_resp:
        args.append(argument(f"{resp_type(pdesc, action)}*", "resp"))
    return Method(action.comment, f"{action.name}_exec", args, timeout=True)


class Method:
    def __init__(self, comment, name, args, timeout=False):
        self.comment = comment
        self.name = name
        self.args = list(args) + ([argument(TIMEOUT_TYPE, TIMEOUT_NAME)] if timeout else [])

    def declaration(self):
        return f'{self.name}({", ".join(name for name, _ in self.args)})'

    def definition(self):
        return f'{self.name}({", ".join(unnamed for _, unnamed in self.args)})'


def own(nodes):
    """
    What this description declares itself. Everything included was already
    declared by whoever it came from, and is generated there: an interface that
    repeated it would collide with the one it included.
    """
    return [node for node in nodes.values() if not node.origin]


def method_groups(pdesc):
    """
    Signatures kept in the groups they belong to: the get and the set of one
    parameter are two halves of one declaration and are written as one, with
    nothing between them and the comment said once above both.
    """
    out = [param_signatures(param) for param in own(pdesc.params)]
    out += [[action_signature(pdesc, action)] for action in own(pdesc.actions)]
    return [group for group in out if group]


def methods(pdesc):
    return [method for group in method_groups(pdesc) for method in group]


#########################################################
#       Files
#########################################################


def psig_macro(name):
    return f"{c_device_name(name).upper()}_DPI_PSIG"


# What a compiler prints when the numbers disagree. Written to the person who
# will read it in the middle of a build log and has to decide what to do, so it
# says all four things: what did not match, why that usually happens, how it is
# put right, and what they are about to touch if they go about it the other way.
# In English, like everything else a generated file has to say.
MISMATCH = [
    "The interface of {name} and the description it stands for have drifted apart.",
    "",
    "ant-lib/{header}.h was generated from a different {name}.json than the one",
    "read while generating {device}.",
    "",
    "Usually this means {name}.json was edited and the interface was never",
    "generated from it again.",
    "",
    "To fix: generate {name} again, then rebuild {device}.",
    "",
    "CAREFUL: {name} lives in ant-lib and is included in more than this one place.",
    "Editing it changes the contract for every device and every driver that",
    "includes it, and is not something to do in passing.",
]


def message_literals(filled):
    """
    One C++ string literal per line: adjacent literals are joined by the
    compiler, and the newlines are what turn a message this long into something
    a person can read where they will meet it.

    Here and not next to one message: a static_assert is how the generated code
    says that two things were made from one description, and every generator
    that has two such things to compare says it the same way.
    """
    literals = ['"\\n"'] + [f'"  {line}\\n"' if line else '"\\n"' for line in filled]
    return literals[:-1] + [literals[-1] + ");"]


def mismatch_message(pdesc, name):
    return message_literals(
        [line.format(name=name, header=f"{kebab(name)}-dpi", device=pdesc.name) for line in MISMATCH]
    )


def render_contract(pdesc):
    """
    The number this interface was folded from, and the numbers it expects from
    the interfaces it was generated against.

    An include names a description; what arrives in the build is a header
    somebody generated from it earlier, somewhere else, and nothing in between
    says the two still agree. Here they do: an interface publishes what it was
    made from, and everyone generated against it says which number that was. A
    header left behind by its own description stops the build that leans on it,
    instead of quietly disagreeing about the wire.
    """
    out = section("Contract")
    out += [
        f"/* Folded from what this description declares, by the rules of PSIG {PSIG_VERSION}. */",
        f"#define {psig_macro(pdesc.name)} {psig_from(pdesc):#010x}u",
        "",
    ]
    for name in pdesc.components:
        out += [f"static_assert({psig_macro(name)} == {psig_from(pdesc, name):#010x}u,"]
        out += [f"{INDENT}{line}" for line in mismatch_message(pdesc, name)]
        out += [""]
    return out


def render_header(pdesc):
    out = banner(pdesc, "interface")
    out += ["#pragma once", "", "#include <stdint.h>", "", f'#include "{RC_HEADER}"']
    # What came in from an include was declared by the interface of whoever it
    # came from, and this one only needs to see it.
    out += [f'#include "ant-lib/{kebab(name)}-dpi.h"' for name in pdesc.components]
    out += [""]

    out += render_contract(pdesc)

    enums = own(pdesc.enums)
    if enums:
        out += section("Enums")
        for enum in enums:
            out += render_enum(enum)

    structs = own(pdesc.structs)
    if structs:
        out += section("Custom types")
        for struct in structs:
            out += render_struct(struct.name, struct.fields)

    args = [action for action in own(pdesc.actions) if action.has_args]
    if args:
        out += section("Action arguments")
        for action in args:
            out += render_struct(args_type(pdesc, action), action.args)

    resp = [action for action in own(pdesc.actions) if action.has_resp]
    if resp:
        out += section("Action responses")
        for action in resp:
            out += render_struct(resp_type(pdesc, action), action.resp)

    out += render_layout_asserts(pdesc)

    out += section(f"{class_name(pdesc)} definition")
    out += [f"class {class_name(pdesc)}", "{", "public:"]
    for group in method_groups(pdesc):
        out += doc(group[0].comment, INDENT)
        out += [f"{INDENT}virtual int {method.declaration()};" for method in group]
        out.append("")
    if out[-1] == "":
        out.pop()
    out += ["};", "", "// clang-format on", ""]
    return "\n".join(out)


def render_source(pdesc):
    out = banner(pdesc, "interface")
    out += [f'#include "ant-lib/{file_base(pdesc)}.h"', ""]
    if methods(pdesc):
        out += section("Stubs")
    for method in methods(pdesc):
        out += [
            f"int {class_name(pdesc)}::{method.definition()}",
            "{",
            f"{INDENT}return {STUB_RC};",
            "}",
            "",
        ]
    out += ["// clang-format on", ""]
    return "\n".join(out)


def render_cmake(pdesc, project, name, what, links=()):
    """
    A library laid out the way every other component of ant-lib is: headers
    under include/ant-lib, sources under src, so an including file writes
    "ant-lib/mnp-dpi.h" and does not care where the device lives.
    """
    out = [
        "# DO NOT CHANGE THIS FILE!",
        f"# This is autogen file that builds the {pdesc.name.upper()} virtual device {what}",
        "",
        "cmake_minimum_required(VERSION 3.14)",
        "",
        f"project({project})",
        "",
        "add_library(${PROJECT_NAME} STATIC)",
        "",
        # PRIVATE, not PUBLIC: a PUBLIC source is inherited by everyone who
        # links the library, and the driver links the interface — its .cpp
        # would be compiled into both archives.
        "target_sources(${PROJECT_NAME} PRIVATE",
        f'    "${{PROJECT_SOURCE_DIR}}/src/{name}.cpp"',
        ")",
        "",
        "target_include_directories(${PROJECT_NAME} PUBLIC",
        '    "${PROJECT_SOURCE_DIR}/include"',
        ")",
        "",
    ]
    if links:
        out += ["target_link_libraries(${PROJECT_NAME} PUBLIC"] + [f"    {link}" for link in links] + [")", ""]
    return "\n".join(out)


#########################################################
#       Writing
#
#       Generation runs before every build, so a file
#       whose text has not changed must not be touched:
#       a new timestamp alone is enough to make the
#       compiler redo the library and everything that
#       includes it.
#########################################################


def write_text(path, text):
    """
    Write, unless the file already says the same thing.

    Written with '\\n' and compared as if what is there had been too. Both
    halves matter, and for different reasons.

    Writing: text mode would end lines the way the machine that ran the
    generator does, and then the same description generated on Windows and on
    macOS differs in every line.

    Comparing: git can be told to check files out with CRLF, and by default on
    Windows it is. A file that only differs in that is the same file, and
    rewriting it every build — with everything that includes it recompiled
    after — buys nothing. Normalising here means no repository has to be
    configured for any of this to hold.
    """
    data = text.encode("utf-8")
    try:
        with open(path, "rb") as existing:
            if existing.read().replace(b"\r\n", b"\n") == data:
                return False
    except OSError:
        pass
    with open(path, "wb") as out_file:
        out_file.write(data)
    return True


def write_bytes(path, data):
    """
    The same for what is already bytes: the archive a device hands out. Byte
    for byte, because there are no lines in it to end.
    """
    try:
        with open(path, "rb") as existing:
            if existing.read() == data:
                return False
    except OSError:
        pass
    with open(path, "wb") as out_file:
        out_file.write(data)
    return True


def write_library(out_dir, name, header, source, cmake):
    header_dir = os.path.join(out_dir, "include", "ant-lib")
    source_dir = os.path.join(out_dir, "src")
    os.makedirs(header_dir, exist_ok=True)
    os.makedirs(source_dir, exist_ok=True)

    # Only what actually changed is reported: generation runs before every
    # build, and a list of nine unchanged paths in the log of every build is
    # nine lines nobody reads.
    written = []
    for path, text in [
        (os.path.join(header_dir, f"{name}.h"), header),
        (os.path.join(source_dir, f"{name}.cpp"), source),
        (os.path.join(out_dir, "CMakeLists.txt"), cmake),
    ]:
        if write_text(path, text):
            written.append(path)
    return written


# A device is called what its description file is called, and that name is
# carried through everything generated from it without exception: the library,
# the class, the header, the topic. A name that is spelled one way in an
# #include and another in a target_link_libraries is a name a person has to
# remember twice, and the '-vd' of a file name is not worth that.
def lib_stem_of(name):
    return kebab(name)


def lib_stem(pdesc):
    return lib_stem_of(pdesc.name)


def component_libraries(pdesc):
    """The interfaces a composed device leans on, by the names their own CMake gives them."""
    return [f"ant-{lib_stem_of(name)}-dpi" for name in pdesc.components]


def library_name(pdesc):
    return f"ant-{lib_stem(pdesc)}-dpi"


def generate(pdesc, out_dir):
    return write_library(
        out_dir,
        file_base(pdesc),
        render_header(pdesc),
        render_source(pdesc),
        render_cmake(
            pdesc,
            library_name(pdesc),
            file_base(pdesc),
            "interface",
            links=[RC_LIBRARY] + component_libraries(pdesc),
        ),
    )
