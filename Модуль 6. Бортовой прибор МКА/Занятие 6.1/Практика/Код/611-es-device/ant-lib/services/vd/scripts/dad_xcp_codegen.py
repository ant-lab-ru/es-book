"""
Device access driver over XCP: two pdesc -> tcu-vd-tcu-device-dad-xcp.h,
tcu-vd-tcu-device-dad-xcp.cpp

A DAD implements the interface that dpi_codegen declares. This one puts the
device at the other end of a socket. A parameter is read out of the cache that
telemetry fills, written with a request, and an action is a request with an
answer. The protocol itself is XcpClient's business; generated here is only what
this one device knows — which index, which hash, and how many bytes.

Two descriptions come in and they are not interchangeable. The first is ours:
the interface is generated from it, and it says what our software wants of the
device. The second is the device's own, and the indices and the hashes are
folded from it, because they have to come out the way the device folded them.
Where the two disagree the driver refuses to be generated; with --relaxed the
method is left unimplemented instead, exactly as the interface left it.

    python3 ../main.py devices/tcu/tcu-vd.json --dad-xcp devices/tcu/tcu-device.json
"""


import os

from description_parser import fail
from dpi_codegen import (
    INDENT,
    TIMEOUT_NAME,
    action_signature,
    banner,
    bases,
    component_includes,
    component_libraries,
    doc,
    file_base,
    kebab,
    lib_stem,
    message_literals,
    param_signatures,
    pascal,
    psig_macro,
    render_cmake,
    section,
    write_library,
)
from dpi_codegen import library_name as dpi_library_name
from psig import canon_action, canon_param, psig_action, psig_from, psig_param

DAD_VERSION = "v0.1"

# Next to vd-dpi-autogen, not inside it: one directory per generator.
#
# One name would not have been enough here. Every other generator writes what
# one description says, and writes it once; this one writes a driver per pair of
# a vd and a device, and whoever talks to several puts them next to each other.
# So the directory carries the names of both files, and no driver lands on top
# of another.
OUT_DIR_SUFFIX = "dad-xcp-autogen"


def out_dir_name(vd_path, device_path):
    """The directory one driver is written to: a driver is one vd over one device."""
    vd = kebab(os.path.splitext(os.path.basename(vd_path))[0])
    device = kebab(os.path.splitext(os.path.basename(device_path))[0])
    return f"{vd}-{device}-{OUT_DIR_SUFFIX}"

# A method of the interface answers in the words of the interface: the caller
# has no way to know there is XCP underneath, and must not have to. What the
# client answered is translated by xcp_to_dpi, which is written once and shared.
RC_OK = "DPI_OK"
RC_NOT_INITED = "-DPI_ERR_NotInited"
RC_NO_DATA = "-DPI_ERR_NoData"
TRANSLATE = "xcp_to_dpi"

# init() and handle() are not the interface, they are how the application drives
# this driver, so they keep the codes of the runtime they drive.
RC_CLIENT_OK = "XCP_OK"
RC_CLIENT_NOT_INITED = "-XCP_ERR_ClientNotInited"
RC_NULL_CLIENT = "-XCP_ERR_ClientInitNullPtr"

MAP_NAME = "TELEM_MAP"

# What a compiler prints when the interface a driver implements is not the one
# it was generated against. Written to the person who will read it in the middle
# of a build log and has to decide what to do, so it says all four things: what
# did not match, why that usually happens, how it is put right, and what they
# are about to touch if they go about it the other way.
CONTRACT_MISMATCH = [
    "The interface of {name} and the description it stands for have drifted apart.",
    "",
    "ant-lib/{header}.h was generated from a different {file} than the one read",
    "while generating this driver.",
    "",
    "Usually this means {file} was edited and the interface was never generated",
    "from it again.",
    "",
    "To fix: generate the interface of {name} again, then build this driver again.",
    "",
    "CAREFUL: an interface is included in more than this one place. Generating it",
    "again is safe; editing the description it comes from changes the contract for",
    "every device and every driver that reads it, and is not done in passing.",
]

# Next to every cached value, when it came. One field answers both questions a
# reader has — has anything arrived, and how long ago — where a bool answered
# only the first.
STAMP_TYPE = "uint32_t"
STAMP_SUFFIX = "_stamp"

# What this device asks of the runtime it is handed. The client is built once
# and knows nothing about which devices will be put on it, so the numbers are
# published here and checked against its limits where the driver is compiled: a
# device that does not fit stops the build instead of failing on the wire.
NEEDS_PACKET = "PACKET_NEEDS"
NEEDS_RESP = "RESP_NEEDS"


#########################################################
#       The signature on the wire
#########################################################


def xcp_hash(signature):
    """
    The head has room for one byte of the signature, so one byte is what
    travels. PSIG is a whole uint32 and knows nothing about XCP: cutting it
    down is XCP's business, and it is done here and nowhere else.
    """
    return signature & 0xFF


#########################################################
#       Names
#########################################################


def dad_class_name(pdesc, device):
    return f"{pascal(pdesc.name)}{pascal(device.name)}DadXcp"


def dad_file_base(pdesc, device):
    return f"{kebab(pdesc.name)}-{kebab(device.name)}-dad-xcp"


def library_name(pdesc, device):
    return f"ant-{lib_stem(pdesc)}-{kebab(device.name)}-dad-xcp"


#########################################################
#       What the two descriptions agree about
#
#       The interface is ours, the wire is theirs. A
#       method can only be implemented where both say
#       the same thing, because the index and the hash
#       are taken from one description and the C++ type
#       from the other.
#########################################################


class Carried:
    """One item of ours, together with what the device calls it on the wire."""

    def __init__(self, item, indx, hash_value):
        self.item = item
        self.indx = indx
        self.hash = hash_value


def carried_params(pdesc, device, strict=True):
    out = []
    for param in pdesc.params.values():
        theirs = device.params.get(param.name)
        if theirs is None:
            if strict:
                fail("VD-701", hint="VD-907", name=param.name, device=device.name)
            continue

        ours_canon = canon_param(pdesc, param)
        theirs_canon = canon_param(device, theirs)
        if ours_canon != theirs_canon:
            if strict:
                fail("VD-702", name=param.name, ours=ours_canon, theirs=theirs_canon)
            continue

        out.append(Carried(param, theirs.idx, xcp_hash(psig_param(device, theirs))))
    return out


def carried_actions(pdesc, device, strict=True):
    out = []
    for action in pdesc.actions.values():
        theirs = device.actions.get(action.name)
        if theirs is None:
            if strict:
                fail("VD-703", hint="VD-907", name=action.name, device=device.name)
            continue

        ours_canon = canon_action(pdesc, action)
        theirs_canon = canon_action(device, theirs)
        if ours_canon != theirs_canon:
            if strict:
                fail("VD-704", name=action.name, ours=ours_canon, theirs=theirs_canon)
            continue

        out.append(Carried(action, theirs.idx, xcp_hash(psig_action(device, theirs))))
    return out


def cached(params):
    """Telemetry can only bring what can be read: a 'wo' parameter has no value to send."""
    return [carried for carried in params if carried.item.readable]


def param_methods(param):
    """
    The methods of one parameter, each with what it is. param_signatures builds
    the getter first and the setter second, and the pairing has to follow it:
    a parameter can have both, and they differ only by the name.
    """
    kinds = []
    if param.readable:
        kinds.append("get")
    if param.writable:
        kinds.append("set")
    return list(zip(kinds, param_signatures(param)))


#########################################################
#       Blocks
#########################################################


def carried_table(pdesc, params, actions):
    """
    What the driver carries and under which numbers. Nothing in C++ can check
    an index or a hash against a description, so the table is written down
    where a person will see it next to the code that uses it.
    """
    if not params and not actions:
        return []

    rows = []
    for carried in params:
        rows.append(
            (
                carried.item.name,
                carried.indx,
                carried.hash,
                carried.item.data_size,
                carried.item.attr,
                "cached" if carried.item.readable else "-",
            )
        )
    for carried in actions:
        rows.append(
            (
                f"{carried.item.name}()",
                carried.indx,
                carried.hash,
                carried.item.args_size,
                "exec",
                "-",
            )
        )

    width = max(len(row[0]) for row in rows)
    rule = "//" + "=" * 78
    out = [rule, "// What the driver carries", "//", f"//   {'name':<{width}}   indx   hash   size   attr   telemetry"]
    for name, indx, hash_value, size, attr, telemetry in rows:
        out.append(f"//   {name:<{width}}   {indx:>4}   {hash_value:#04x}   {size:>4}   {attr:<4}   {telemetry}")
    return out + [rule, ""]


def stamp_name(param):
    return f"{param.name}{STAMP_SUFFIX}"


def cache_fields(pdesc, params):
    names = [carried.item.name for carried in params] + [stamp_name(carried.item) for carried in params]
    type_width = max([len(carried.item.type) for carried in params] + [len(STAMP_TYPE)])
    name_width = max(len(name) for name in names)

    lines = []
    for carried in params:
        param = carried.item
        suffix = "".join(f"[{length}]" for length in param.array)
        lines.append(f"{INDENT * 2}{param.type:<{type_width}} {param.name}{suffix};")
    lines.append("")
    for carried in params:
        name = stamp_name(carried.item)
        lines.append(f"{INDENT * 2}{STAMP_TYPE:<{type_width}} {name:<{name_width}} = 0;")
    return lines


def packet_needs(params, actions):
    """The largest thing that travels either way: a value, an argument list, a response."""
    sizes = [carried.item.data_size for carried in params]
    sizes += [carried.item.args_size for carried in actions]
    sizes += [carried.item.resp_size for carried in actions]
    return max(sizes) if sizes else 0


def resp_needs(actions):
    sizes = [carried.item.resp_size for carried in actions]
    return max(sizes) if sizes else 0


def render_needs(pdesc, params, actions):
    return [
        f"{INDENT}/* What this device asks of the client it is given. The client is built",
        f"{INDENT} * once, before anybody knows which devices will be put on it, so the",
        f"{INDENT} * asking is checked where this driver is compiled — see the asserts in",
        f"{INDENT} * the source. An application sizing its own buffers can read them too. */",
        f"{INDENT}static constexpr uint16_t {NEEDS_PACKET} = XCP_PACKET_HEAD_SIZE + {packet_needs(params, actions)};",
        f"{INDENT}static constexpr uint16_t {NEEDS_RESP}   = {resp_needs(actions)};",
        "",
    ]


def render_cache(pdesc, params):
    if not params:
        return []
    return [
        f"{INDENT}/* Telemetry arrives unasked and has to be put somewhere before anybody",
        f"{INDENT} * asks for it. A getter reads this and nothing else. The runtime writes",
        f"{INDENT} * into it by the offsets of the map, so the layout and the map are one",
        f"{INDENT} * thing and are generated together.",
        f"{INDENT} *",
        f"{INDENT} * Every value carries the reading of the clock at which it arrived: zero",
        f"{INDENT} * while nothing has come, and otherwise how old the value is, once the",
        f"{INDENT} * reader subtracts it from the clock now. */",
        f"{INDENT}struct cache_t",
        f"{INDENT}{{",
    ] + cache_fields(pdesc, params) + [f"{INDENT}}};", ""]


def contract_message(pdesc):
    filled = [
        line.format(name=pdesc.name, header=file_base(pdesc), file=f"{kebab(pdesc.name)}.json")
        for line in CONTRACT_MISMATCH
    ]
    return message_literals(filled)


def render_contract(pdesc):
    """
    The number the interface this driver implements was folded from.

    The interface is not generated here. It was generated from the same
    description, earlier and somewhere else, and what arrives in the build is a
    header — with nothing in between to say the two still agree. Here they do:
    the interface publishes what it was made from, the driver says which number
    that was, and a driver built on an interface its description has left behind
    stops the build instead of quietly disagreeing about the wire.

    This is the border an interface already guards against the interfaces it
    includes, and it is guarded here in the same words.
    """
    out = [f"static_assert({psig_macro(pdesc.name)} == {psig_from(pdesc):#010x}u,"]
    out += [f"{INDENT}{line}" for line in contract_message(pdesc)]
    return out + [""]


def render_asserts(pdesc, device):
    cls = dad_class_name(pdesc, device)
    width = max(len(f"{cls}::{NEEDS_PACKET}"), len(f"{cls}::{NEEDS_RESP}"))
    return [
        f'static_assert({f"{cls}::{NEEDS_PACKET}":<{width}} <= XCP_PACKET_MAX_SIZE, '
        f'"a packet of this device does not fit XCP_PACKET_MAX_SIZE");',
        f'static_assert({f"{cls}::{NEEDS_RESP}":<{width}} <= XCP_CLIENT_RESP_MAX, '
        f'"an answer of this device does not fit XCP_CLIENT_RESP_MAX");',
        "",
    ]


def render_map(pdesc, device, params):
    """The map lives in the source with internal linkage: nobody outside needs it."""
    if not params:
        return []

    cache = f"{dad_class_name(pdesc, device)}::cache_t"
    out = [
        "namespace",
        "{",
        "",
        "// indx, size on the wire, where the value goes, where its stamp goes, hash",
        f"const xcp_client_telem_item_t {MAP_NAME}[] = {{",
    ]
    rows = [
        (
            f"{carried.indx},",
            f"{carried.item.data_size},",
            f"(uint16_t)offsetof({cache}, {carried.item.name}),",
            f"(uint16_t)offsetof({cache}, {stamp_name(carried.item)}),",
            f"{carried.hash:#04x}",
        )
        for carried in params
    ]
    widths = [max(len(row[column]) for row in rows) for column in range(len(rows[0]))]
    for row in rows:
        cells = " ".join(f"{cell:<{width}}" for cell, width in zip(row[:-1], widths[:-1]))
        out.append(f"{INDENT}{{{cells} {row[-1]}}},")
    out += ["};", "", "} // namespace", ""]
    return out


#########################################################
#       Bodies
#########################################################


def guard_runtime(out, rc=RC_NOT_INITED):
    out += [
        f"{INDENT}if (_xcp == nullptr)",
        f"{INDENT}{{",
        f"{INDENT * 2}return {rc};",
        f"{INDENT}}}",
        "",
    ]


def render_getter(pdesc, device, carried, method):
    param = carried.item
    source = f"_cache.{param.name}" if param.is_array else f"&_cache.{param.name}"
    return [
        f"int {dad_class_name(pdesc, device)}::{method.declaration()}",
        "{",
        f"{INDENT}if (_cache.{stamp_name(param)} == 0)",
        f"{INDENT}{{",
        f"{INDENT * 2}return {RC_NO_DATA};",
        f"{INDENT}}}",
        "",
        # data_size, not sizeof: the tail padding of a type never travels, so
        # it was never written into the cache either.
        f"{INDENT}memcpy(value, {source}, {param.data_size});",
        f"{INDENT}return {RC_OK};",
        "}",
        "",
    ]


def render_setter(pdesc, device, carried, method):
    param = carried.item
    out = [f"int {dad_class_name(pdesc, device)}::{method.declaration()}", "{"]
    guard_runtime(out)
    out += [
        # Zero, and not a timeout of the caller's: a set is a send. The value
        # comes back in telemetry, which confirms that the device applied it
        # and not merely that a packet was acknowledged.
        f"{INDENT}return {TRANSLATE}(_xcp->pset(_device, {carried.indx}, {carried.hash:#04x}, value, "
        f"{param.data_size}, 0));",
        "}",
        "",
    ]
    return out


def render_action(pdesc, device, carried, method):
    action = carried.item
    args = "args, " + str(action.args_size) if action.has_args else "nullptr, 0"
    resp = "resp, " + str(action.resp_size) if action.has_resp else "nullptr, 0"
    out = [f"int {dad_class_name(pdesc, device)}::{method.declaration()}", "{"]
    guard_runtime(out)
    out += [
        f"{INDENT}return {TRANSLATE}(_xcp->exec(_device, {carried.indx}, {carried.hash:#04x}, {args}, {resp}, "
        f"{TIMEOUT_NAME}));",
        "}",
        "",
    ]
    return out


#########################################################
#       Files
#########################################################


def methods(pdesc, device, params, actions):
    """Every method the driver overrides, in the order the interface declares them."""
    out = []
    for carried in params:
        for kind, method in param_methods(carried.item):
            out.append((carried, kind, method))
    for carried in actions:
        out.append((carried, "exec", action_signature(pdesc, carried.item)))
    return out


def render_header(pdesc, device, strict=True):
    params = carried_params(pdesc, device, strict)
    actions = carried_actions(pdesc, device, strict)
    telemetry = cached(params)

    out = banner(pdesc, "XCP DAD")
    out += [
        "#pragma once",
        "",
        f'#include "ant-lib/{file_base(pdesc)}.h"',
    ]
    out += component_includes(pdesc)
    out += [
        "",
        '#include "ant-lib/xcp-client.h"',
        "",
    ]
    out += carried_table(pdesc, params, actions)

    out += section(f"{dad_class_name(pdesc, device)} definition")
    inherits = ", ".join(f"public {base}" for base in bases(pdesc))
    out += [f"class {dad_class_name(pdesc, device)} : {inherits}", "{", "public:"]
    out += render_needs(pdesc, params, actions)
    out += render_cache(pdesc, telemetry)
    out += [
        f"{INDENT}/* The runtime is the application's, not the driver's: one client can serve",
        f"{INDENT} * several devices, or every device can be given a client of its own. Either",
        f"{INDENT} * way the socket is expected open and bound before this is called. */",
        f"{INDENT}int init(XcpClient* client, sock_addr_t device);",
        "",
        f"{INDENT}/* Only needed when this device has a client to itself: with a shared one",
        f"{INDENT} * the application drives it directly. */",
        f"{INDENT}int handle();",
        "",
    ]
    for carried, _, method in methods(pdesc, device, params, actions):
        out += doc(carried.item.comment, INDENT)
        out.append(f"{INDENT}int {method.declaration()} override;")
        out.append("")
    if out[-1] == "":
        out.pop()

    members = [("XcpClient*", "_xcp", "nullptr"), ("sock_addr_t", "_device", "{}")]
    if telemetry:
        members.append(("cache_t", "_cache", "{}"))
    type_width = max(len(member[0]) for member in members)
    name_width = max(len(member[1]) for member in members)

    out += ["", "private:"]
    out += [
        f"{INDENT}{member_type:<{type_width}} {name:<{name_width}} = {value};" for member_type, name, value in members
    ]
    out += ["};", "", "// clang-format on", ""]
    return "\n".join(out)


def render_source(pdesc, device, strict=True):
    params = carried_params(pdesc, device, strict)
    actions = carried_actions(pdesc, device, strict)
    telemetry = cached(params)

    out = banner(pdesc, "XCP DAD")
    out += [
        f'#include "ant-lib/{dad_file_base(pdesc, device)}.h"',
        "",
        '#include "ant-lib/xcp-to-dpi.h"',
        "",
        '#include "stddef.h"',
        '#include "string.h"',
        "",
    ]
    out += render_contract(pdesc)
    out += render_asserts(pdesc, device)
    out += render_map(pdesc, device, telemetry)

    out += section("Runtime")
    out += [f"int {dad_class_name(pdesc, device)}::init(XcpClient* client, sock_addr_t device)", "{"]
    out += [
        f"{INDENT}if (client == nullptr)",
        f"{INDENT}{{",
        f"{INDENT * 2}return {RC_NULL_CLIENT};",
        f"{INDENT}}}",
        "",
        f"{INDENT}_xcp    = client;",
        f"{INDENT}_device = device;",
        "",
    ]
    if telemetry:
        out.append(
            f"{INDENT}return _xcp->add_device(device, &_cache, {MAP_NAME}, "
            f"sizeof({MAP_NAME}) / sizeof({MAP_NAME}[0]));"
        )
    else:
        # Nothing to cache, so there is no cache to register. The device is
        # still perfectly usable: a request carries its address itself.
        out.append(f"{INDENT}return {RC_CLIENT_OK};")
    out += ["}", ""]

    out += [f"int {dad_class_name(pdesc, device)}::handle()", "{"]
    guard_runtime(out, RC_CLIENT_NOT_INITED)
    out += [f"{INDENT}return _xcp->handle();", "}", ""]

    if params:
        out += section("Parameters")
    for carried in params:
        for kind, method in param_methods(carried.item):
            if kind == "get":
                out += render_getter(pdesc, device, carried, method)
            else:
                out += render_setter(pdesc, device, carried, method)

    if actions:
        out += section("Actions")
    for carried in actions:
        out += render_action(pdesc, device, carried, action_signature(pdesc, carried.item))

    out += ["// clang-format on", ""]
    return "\n".join(out)


def generate(pdesc, device, out_dir, strict=True):
    return write_library(
        out_dir,
        dad_file_base(pdesc, device),
        render_header(pdesc, device, strict),
        render_source(pdesc, device, strict),
        render_cmake(
            pdesc,
            library_name(pdesc, device),
            dad_file_base(pdesc, device),
            "XCP DAD",
            links=[dpi_library_name(pdesc)] + component_libraries(pdesc) + ["ant-xcp-client", "ant-xcp-to-dpi"],
        ),
    )
