"""
Device access server over XCP: pdesc -> tcu-device-das-xcp.h, .cpp, .json, .zip

The mirror of dad_xcp_codegen. That one puts a device at the other end of a
socket and implements the interface; this one takes a device that is already
here and puts it on a socket, so that somebody else's driver can reach it.

Generated is the plumbing and nothing else: the two tables XcpServer walks, one
trampoline per method to get from a table row to the object that implements it,
and the description the device hands out when asked what it is. The device
itself is written by hand and implements the interface — it never learns that
XCP exists.

A device made of components has one object per component. The description says
which node came from where, so a trampoline knows whose method to call, and the
one generated function asks for one pointer per component in the order they were
included. It returns the device by value: there is no object for a project to
declare and no lifetime for it to get wrong.

    python3 ../main.py devices/tcu/tcu-device.json --das-xcp
"""

import io
import json
import os
import zipfile

from collections import namedtuple

from dad_xcp_codegen import xcp_hash
from description_parser import array_suffix, c_device_name
from dpi_codegen import (
    INDENT,
    component_libraries,
    args_type,
    banner,
    class_name,
    file_base,
    kebab,
    lib_stem,
    pascal,
    render_cmake,
    resp_type,
    section,
    write_bytes,
    write_library,
    write_text,
)
from dpi_codegen import library_name as dpi_library_name
from psig import psig_action, psig_param

DAS_VERSION = "v0.1"

# Next to the interface and the drivers, one directory per generator.
OUT_DIR = "das-xcp-autogen"

PARAMS_NAME = "PARAMS"
ACTIONS_NAME = "ACTIONS"
DESC_NAME = "DESCRIPTION"
API_NAME = "API"

# One union per direction: what the device is given, and what it produces.
IN_NAME = "IN"
OUT_NAME = "OUT"

# The description a device hands out when asked what it is. Zipped, because that
# is what travels: the device never opens it, it only sends the bytes.
DESC_SUFFIX = ".json"
ZIP_SUFFIX = ".zip"

# The archive ends up inside the generated source as bytes, so it has to come
# out the same on every run and on every machine. Left to itself an archive
# takes the date from the filesystem and the system code from the platform, and
# then the generated file differs from one generation to the next for no reason
# anyone can see.
ZIP_DATE = (1980, 1, 1, 0, 0, 0)
ZIP_SYSTEM = 3


#########################################################
#       Names
#########################################################


def das_function_name(pdesc):
    """The one name a project writes: it builds the device and hands it over."""
    return f"{c_device_name(pdesc.name)}_xcp"


def das_file_base(pdesc):
    return f"{kebab(pdesc.name)}-das-xcp"


def library_name(pdesc):
    return f"ant-{lib_stem(pdesc)}-das-xcp"


def own_member():
    """The device itself, as opposed to any of its components."""
    return "device"


def member_of(origin):
    """Which object a node is reached through: the device, or one of its components."""
    return c_device_name(origin) if origin else own_member()


def dpi_type(name):
    return f"{pascal(name)}Dpi"


def has_own(pdesc):
    """A device may be nothing but its components, and then it has no interface of its own."""
    return any(not node.origin for node in list(pdesc.params.values()) + list(pdesc.actions.values()))


def members(pdesc):
    """Every object the tables reach, the device first and the components in the order they came."""
    out = [(own_member(), dpi_type(pdesc.name))] if has_own(pdesc) else []
    return out + [(member_of(name), dpi_type(name)) for name in pdesc.components]


def built_name(pdesc):
    """
    What the generated function calls the device it is assembling.

    It cannot be one of the names it is assembling it from: those come from the
    description, and 'device' — the name of the device's own interface — is
    exactly the one a plain reading would reach for first.
    """
    taken = {name for name, _ in members(pdesc)}
    name = "built"
    while name in taken:
        name += "_"
    return name


#########################################################
#       Trampolines
#
#       A row of the table is a plain function pointer,
#       so the only thing it is given is the device the
#       server holds. Reaching into it for the right
#       implementation is what lets a generated table
#       call a hand written device.
#########################################################


def trampoline_name(kind, node):
    return f"xcp_{node.name}_{kind}"


def impl_index(pdesc, origin):
    """Where in the array of implementations this node's own object sits."""
    return [name for name, _ in members(pdesc)].index(member_of(origin))


def cast(pdesc, node):
    index = impl_index(pdesc, node.origin)
    return f"(({members(pdesc)[index][1]}*)self->impl[{index}])"


def impl_guard(pdesc, node):
    """A slot the project left empty answers, it does not fault.

    The trampoline is the only place that knows which implementation a row
    stands on, so it is the only place that can tell an empty one from a
    working one. Without this the call goes through a null pointer to a virtual
    method and takes the whole device down — and the client, waiting for a
    packet that will never be sent, sees a timeout and no reason for it."""
    index = impl_index(pdesc, node.origin)
    return [
        f"{INDENT}if (!self->impl[{index}])",
        f"{INDENT}{{",
        f"{INDENT}{INDENT}return -DPI_ERR_NotAssigned;",
        f"{INDENT}}}",
        "",
    ]


Bounced = namedtuple("Bounced", "member type array size")


def bounced(pdesc, direction):
    """
    What this direction serves through its union, by the key of the node.

    A payload lands wherever the sizes before it put it: at byte three of a
    packet, and at any offset at all inside a pack. A type that asks for more
    than byte alignment cannot be read or written there — on ARMv6-M it faults,
    and everywhere else the compiler is free to pick an instruction that does.
    So a node whose type asks for alignment is served through a union of its
    own, and the bytes move with memcpy, which has nothing to satisfy.

    A node that asks for byte alignment is left alone: any address will do for
    it, and a copy would buy nothing. It is the byte-wide types that grow large
    — blobs and strings — so leaving them out is also what keeps the unions
    small.
    """
    found = []
    for param in pdesc.params.values():
        wanted = param.writable if direction == IN_NAME else param.readable
        if wanted and param.align > 1:
            found.append((("param", param.name), param.name, param.type, param.array, param.data_size))
    for action in pdesc.actions.values():
        key = ("action", action.name)
        if direction == IN_NAME and action.has_args and action.args_align > 1:
            found.append((key, action.name, args_type(pdesc, action), (), action.args_size))
        if direction == OUT_NAME and action.has_resp and action.resp_align > 1:
            found.append((key, action.name, resp_type(pdesc, action), (), action.resp_size))

    # A parameter and an action may be called the same: they are told apart by
    # where they are declared, and inside a union they would not be.
    taken = set()
    out = {}
    for key, member, type_name, array, size in found:
        while member in taken:
            member += "_"
        taken.add(member)
        out[key] = Bounced(member, type_name, array, size)
    return out


def member_ref(union, one):
    """A scalar is passed by pointer, an array is one already."""
    return f"{union}.{one.member}" if one.array else f"&{union}.{one.member}"


def render_union(name, members):
    """
    A union, and not a buffer of bytes, so that the size and the alignment of
    what is served through it are the compiler's arithmetic and not the
    generator's, and so that a value is written and read as its own type.

    The server serves one node at a time and never from inside another, so
    there is nothing here to share and no state to keep between calls.
    """
    if not members:
        return []

    width = max(len(one.type) for one in members.values())
    rows = [f"{INDENT}{one.type:<{width}} {one.member}{array_suffix(one.array)};" for one in members.values()]
    return ["union", "{"] + rows + [f"}} {name};", ""]


def render_unions(pdesc):
    ins = bounced(pdesc, IN_NAME)
    outs = bounced(pdesc, OUT_NAME)
    if not ins and not outs:
        return []

    out = [
        "/* Where a value that needs alignment is served. Two unions and not one:",
        " * an action has both of its sides live at the same time.",
        " *",
        " * What travels is the size the description gives, never sizeof: the tail a",
        " * compiler pads a type with is not on the wire, and writing it would go past",
        " * what the server set aside for the value. */",
    ]
    return out + render_union(IN_NAME, ins) + render_union(OUT_NAME, outs)


def render_getter(pdesc, param, outs):
    head = [f"int {trampoline_name('get', param)}(const xcp_device_t* self, void* value)", "{"]
    head += impl_guard(pdesc, param)
    call = f"{cast(pdesc, param)}->{param.name}_get"

    one = outs.get(("param", param.name))
    if one is None:
        return head + [f"{INDENT}return {call}(({param.type}*)value);", "}", ""]

    ref = member_ref(OUT_NAME, one)
    return head + [
        f"{INDENT}int rc = {call}({ref});",
        f"{INDENT}if (rc == DPI_OK)",
        f"{INDENT}{{",
        f"{INDENT * 2}memcpy(value, {ref}, {one.size});",
        f"{INDENT}}}",
        "",
        f"{INDENT}return rc;",
        "}",
        "",
    ]


def render_setter(pdesc, param, ins):
    head = [f"int {trampoline_name('set', param)}(const xcp_device_t* self, const void* value)", "{"]
    head += impl_guard(pdesc, param)
    call = f"{cast(pdesc, param)}->{param.name}_set"

    one = ins.get(("param", param.name))
    if one is None:
        return head + [f"{INDENT}return {call}((const {param.type}*)value);", "}", ""]

    ref = member_ref(IN_NAME, one)
    return head + [
        f"{INDENT}memcpy({ref}, value, {one.size});",
        f"{INDENT}return {call}({ref});",
        "}",
        "",
    ]


def render_exec(pdesc, action, ins, outs):
    into = ins.get(("action", action.name))
    outof = outs.get(("action", action.name))

    args = resp = None
    if action.has_args:
        args = member_ref(IN_NAME, into) if into else f"(const {args_type(pdesc, action)}*)args"
    if action.has_resp:
        resp = member_ref(OUT_NAME, outof) if outof else f"({resp_type(pdesc, action)}*)resp"

    passed = ", ".join(value for value in [args, resp] if value)
    unused = [name for name, used in [("args", args), ("resp", resp)] if not used]
    call = f"{cast(pdesc, action)}->{action.name}_exec({passed}{', ' if passed else ''}0)"

    out = [f"int {trampoline_name('exec', action)}(const xcp_device_t* self, const void* args, void* resp)", "{"]
    out += [f"{INDENT}(void){name};" for name in unused]
    if unused:
        out.append("")
    out += impl_guard(pdesc, action)

    if into:
        out += [f"{INDENT}memcpy({member_ref(IN_NAME, into)}, args, {into.size});", ""]

    if outof:
        out += [
            f"{INDENT}int rc = {call};",
            f"{INDENT}if (rc == DPI_OK)",
            f"{INDENT}{{",
            f"{INDENT * 2}memcpy(resp, {member_ref(OUT_NAME, outof)}, {outof.size});",
            f"{INDENT}}}",
            "",
            f"{INDENT}return rc;",
        ]
    else:
        out += [f"{INDENT}return {call};"]

    return out + ["}", ""]


def render_trampolines(pdesc):
    ins = bounced(pdesc, IN_NAME)
    outs = bounced(pdesc, OUT_NAME)

    out = render_unions(pdesc)
    for param in pdesc.params.values():
        if param.readable:
            out += render_getter(pdesc, param, outs)
        if param.writable:
            out += render_setter(pdesc, param, ins)
    for action in pdesc.actions.values():
        out += render_exec(pdesc, action, ins, outs)
    return out


#########################################################
#       Tables
#########################################################


def render_params(pdesc):
    if not pdesc.params:
        return []

    rows = []
    for param in pdesc.params.values():
        rows.append(
            (
                f'"{param.name}",',
                f"{trampoline_name('get', param)}," if param.readable else "nullptr,",
                f"{trampoline_name('set', param)}," if param.writable else "nullptr,",
                f"{param.data_size},",
                f"XCPP_ATTR_{param.attr.upper()},",
                f"{xcp_hash(psig_param(pdesc, param)):#04x}",
            )
        )
    head = "// name, get, set, size, attr, hash"
    return [head, f"const xcpp_item_t {PARAMS_NAME}[] = {{"] + aligned(rows) + ["};", ""]


def render_actions(pdesc):
    if not pdesc.actions:
        return []

    rows = []
    for action in pdesc.actions.values():
        rows.append(
            (
                f'"{action.name}",',
                f"{trampoline_name('exec', action)},",
                f"{action.args_size},",
                f"{action.resp_size},",
                f"{xcp_hash(psig_action(pdesc, action)):#04x},",
                # The three the table keeps for whatever comes next; a row must
                # name every field of the struct or the build says so.
                "0, 0, 0",
            )
        )
    head = "// name, exec, args size, response size, hash, reserved"
    return [head, f"const xcpa_item_t {ACTIONS_NAME}[] = {{"] + aligned(rows) + ["};", ""]


def aligned(rows):
    widths = [max(len(row[column]) for row in rows) for column in range(len(rows[0]))]
    out = []
    for row in rows:
        cells = " ".join(f"{cell:<{width}}" for cell, width in zip(row[:-1], widths[:-1]))
        out.append(f"{INDENT}{{{cells} {row[-1]}}},")
    return out


def count(pdesc, nodes, name):
    return f"sizeof({name}) / sizeof({name}[0])" if nodes else "0"


def table(pdesc, nodes, name):
    return name if nodes else "nullptr"


def render_api(pdesc):
    return [
        f"const xcp_api_t {API_NAME} = {{",
        f"{INDENT}{count(pdesc, pdesc.params, PARAMS_NAME)},",
        f"{INDENT}{count(pdesc, pdesc.actions, ACTIONS_NAME)},",
        f"{INDENT}{table(pdesc, pdesc.params, PARAMS_NAME)},",
        f"{INDENT}{table(pdesc, pdesc.actions, ACTIONS_NAME)},",
        f"{INDENT}{DESC_NAME},",
        f"{INDENT}sizeof({DESC_NAME}),",
        "};",
        "",
    ]


#########################################################
#       The description the device hands out
#########################################################


def zipped(pdesc, out_dir):
    """
    Written as three things on purpose: the merged description as text, so a
    person can read what the device will say about itself; the archive, because
    that is what travels; and the bytes, because that is what the compiler can
    put in flash.
    """
    os.makedirs(out_dir, exist_ok=True)
    json_path = os.path.join(out_dir, f"{kebab(pdesc.name)}{DESC_SUFFIX}")
    zip_path = os.path.join(out_dir, f"{kebab(pdesc.name)}{ZIP_SUFFIX}")

    written = []
    text = json.dumps(pdesc.source, indent=2, ensure_ascii=False)
    if write_text(json_path, text):
        written.append(json_path)

    buffer = io.BytesIO()
    with zipfile.ZipFile(buffer, "w", zipfile.ZIP_DEFLATED) as archive:
        entry = zipfile.ZipInfo(os.path.basename(json_path), ZIP_DATE)
        entry.compress_type = zipfile.ZIP_DEFLATED
        entry.create_system = ZIP_SYSTEM
        archive.writestr(entry, text)
    data = buffer.getvalue()

    if write_bytes(zip_path, data):
        written.append(zip_path)
    return data, written


def render_description(data):
    rows = [
        INDENT + " ".join(f"{byte:#04x}," for byte in data[start : start + 12])
        for start in range(0, len(data), 12)
    ]
    return [
        "/* The description of this device, zipped, as it is handed out over the",
        " * system commands. The device never opens it: it only sends the bytes. */",
        f"const uint8_t {DESC_NAME}[] = {{",
    ] + rows + ["};", ""]


#########################################################
#       Files
#########################################################


def carried_table(pdesc):
    """What the server will find under which numbers, next to the code that says so."""
    rows = [
        (param.name, param.idx, xcp_hash(psig_param(pdesc, param)), param.data_size, param.attr, param.origin or "-")
        for param in pdesc.params.values()
    ]
    rows += [
        (f"{action.name}()", action.idx, xcp_hash(psig_action(pdesc, action)), action.args_size, "exec",
         action.origin or "-")
        for action in pdesc.actions.values()
    ]
    if not rows:
        return []

    width = max(len(row[0]) for row in rows)
    rule = "//" + "=" * 78
    out = [rule, "// What the device answers for", "//", f"//   {'name':<{width}}   indx   hash   size   attr   from"]
    for name, indx, hash_value, size, attr, origin in rows:
        out.append(f"//   {name:<{width}}   {indx:>4}   {hash_value:#04x}   {size:>4}   {attr:<4}   {origin}")
    return out + [rule, ""]


def render_header(pdesc):
    out = banner(pdesc, "XCP DAS")
    out += ["#pragma once", ""]
    out += [f'#include "ant-lib/{file_base(pdesc)}.h"']
    out += [f'#include "ant-lib/{kebab(name)}-dpi.h"' for name in pdesc.components]
    out += ["", '#include "ant-lib/xcp-types.h"', ""]
    out += carried_table(pdesc)

    out += section(f"{das_function_name(pdesc)} definition")

    taken = members(pdesc)
    arguments = ", ".join(f"{member_type}* {name}" for name, member_type in taken)
    out += [
        "/* The device as the server takes it, built from what implements it: its own",
        " * interface, and one object for every description it included, in the order",
        " * they were included.",
        " *",
        " * What comes back is a value, so there is nothing here for anyone to declare,",
        " * own or keep alive — the server holds the copy, and the pointers inside point",
        " * at what was going to outlive it anyway. */",
        f"xcp_device_t {das_function_name(pdesc)}({arguments});",
        "",
        "// clang-format on",
        "",
    ]
    return "\n".join(out)


def render_source(pdesc, out_dir):
    data, written = zipped(pdesc, out_dir)

    out = banner(pdesc, "XCP DAS")
    out += [f'#include "ant-lib/{das_file_base(pdesc)}.h"', ""]

    # Only when something is served through a union: a device of byte-wide
    # types alone copies nothing and has no call to make.
    if bounced(pdesc, IN_NAME) or bounced(pdesc, OUT_NAME):
        out += ['#include "string.h"', ""]

    out += section("What the device says about itself")
    out += ["namespace", "{", ""]
    out += render_description(data)
    out += ["} // namespace", ""]

    out += section("The device behind the tables")
    out += ["namespace", "{", ""]
    out += render_trampolines(pdesc)
    out += render_params(pdesc)
    out += render_actions(pdesc)
    out += render_api(pdesc)
    out += ["} // namespace", ""]

    out += section("Runtime")

    taken = members(pdesc)
    arguments = ", ".join(f"{member_type}* {name}" for name, member_type in taken)
    out += [
        f"static_assert({len(taken)} <= XCP_DEVICE_IMPL_MAX,",
        f'{INDENT}"{pdesc.name.upper()} is made of {len(taken)} implementations, more than '
        f'XCP_DEVICE_IMPL_MAX allows: raise XCP_DEVICE_IMPL_MAX in the project");',
        "",
        f"xcp_device_t {das_function_name(pdesc)}({arguments})",
        "{",
        f"{INDENT}xcp_device_t {built_name(pdesc)} = {{}};",
        "",
        f"{INDENT}{built_name(pdesc)}.api = &{API_NAME};",
    ]
    out += [f"{INDENT}{built_name(pdesc)}.impl[{index}] = {name};" for index, (name, _) in enumerate(taken)]
    out += [
        "",
        f"{INDENT}return {built_name(pdesc)};",
        "}",
        "",
        "// clang-format on",
        "",
    ]
    return "\n".join(out), written


def generate(pdesc, out_dir):
    source, written = render_source(pdesc, out_dir)
    links = [dpi_library_name(pdesc)] + component_libraries(pdesc) + ["ant-xcp-server"]
    return written + write_library(
        out_dir,
        das_file_base(pdesc),
        render_header(pdesc),
        source,
        render_cmake(pdesc, library_name(pdesc), das_file_base(pdesc), "XCP DAS", links=links),
    )
