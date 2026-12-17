"""
PSIG: the canonical signature of a declaration, and the number it folds into.

    pdesc -> canon -> uint32

A parameter or an action is found by an index and then checked by a number
folded from its declaration. The two sides never see each other's description
file, so both have to fold the same declaration into the same number, and what
is folded may therefore depend on the meaning of the declaration and on nothing
else. Formatting, comments and the notation of a number are dropped. The type is
expanded down to its fields, so that a change inside a structure is caught even
when the name of the structure and its size stay the same.

    ro mnp_nav_solution_t{double lat;double lon;float velocity[3];uint8_t sats} nav_solution
    rw mnp_mode_t:uint8_t{MNP_MODE_IDLE=0;MNP_MODE_TRACK=1;MNP_MODE_HOLD=16} mode
    rws uint16_t mask[10]
    {uint8_t value} echo(uint8_t value)
    reset()

Separators follow the description: ';' between the fields of an expanded type,
',' between the fields of a response and between arguments.

PSIG is a whole uint32 and knows nothing about any protocol. How many bits of it
travel is the protocol's decision — XCP has room for eight and takes the low
byte — and the truncation belongs on that side, never here.

The rules are the contract, and they are written out in docs/psig.md. Changing
them moves every number and so invalidates every device whose firmware is
already built: that is what PSIG_VERSION is for.
"""

import zlib

from description_parser import array_suffix

PSIG_VERSION = "1"

#########################################################
#       Canon
#########################################################

TYPE_SEPARATOR = ";"
LIST_SEPARATOR = ","

# A canon is one line by construction: names are C identifiers and the
# separators are punctuation, so no declaration can spell a newline. That is
# what makes it safe to close a node with one.
NODE_TERMINATOR = "\n"


def canon_type(pdesc, type_name):
    """
    A base type is its own name; a declared type is its name and its contents.
    The name is kept because two types with the same layout are still two
    different types, and the contents are spelled out because the same name can
    be given to different layouts.
    """
    enum = pdesc.enums.get(type_name)
    if enum is not None:
        # The number is written decimal whatever the description used: '0x10'
        # and '16' are the same value, and the signature must not tell them apart.
        values = TYPE_SEPARATOR.join(f"{value.name}={value.value}" for value in enum.values)
        return f"{enum.name}:{enum.type}{{{values}}}"

    struct = pdesc.structs.get(type_name)
    if struct is not None:
        fields = TYPE_SEPARATOR.join(canon_field(pdesc, field) for field in struct.fields)
        return f"{struct.name}{{{fields}}}"

    return type_name


def canon_field(pdesc, field):
    return f"{canon_type(pdesc, field.field_type)} {field.name}{array_suffix(field.array)}"


def canon_param(pdesc, param):
    """The attribute is part of the signature: 'ro' and 'rw' are different promises."""
    return f"{param.attr} {canon_type(pdesc, param.type)} {param.name}{array_suffix(param.array)}"


def canon_action(pdesc, action):
    args = LIST_SEPARATOR.join(canon_field(pdesc, field) for field in action.args)
    if not action.resp:
        return f"{action.name}({args})"
    resp = LIST_SEPARATOR.join(canon_field(pdesc, field) for field in action.resp)
    return f"{{{resp}}} {action.name}({args})"


def by_index(items):
    """Index order, and not the order a dictionary happens to keep."""
    return sorted(items.values(), key=lambda item: item.idx)


def canon_from(pdesc, origin=""):
    """
    The nodes one description contributed, and only those.

    A description that includes others holds their nodes next to its own, and
    the note of where each came from is flat: a node that travelled through two
    includes is still marked with the file that declared it. So asking for one
    origin gives exactly what that file declared, which is what the file itself
    folds when it is read alone.

    The empty origin is the description's own.
    """
    nodes = [canon_param(pdesc, param) for param in by_index(pdesc.params) if (param.origin or "") == origin]
    nodes += [canon_action(pdesc, action) for action in by_index(pdesc.actions) if (action.origin or "") == origin]
    return "".join(node + NODE_TERMINATOR for node in nodes)


def canon_desc(pdesc):
    """
    The whole description: every node in index order, parameters before
    actions, each closed by a newline.

    The name of the device is left out, exactly as it is left out of a node:
    the question being answered is 'the same nodes under the same indices?',
    and that has to survive one device described by two files under two names.
    """
    nodes = [canon_param(pdesc, param) for param in by_index(pdesc.params)]
    nodes += [canon_action(pdesc, action) for action in by_index(pdesc.actions)]
    return "".join(node + NODE_TERMINATOR for node in nodes)


#########################################################
#       Fold
#########################################################


def psig(canon):
    """
    CRC-32/ISO-HDLC of the canon, whole.

    ASCII and not UTF-8 on purpose: a canon is ASCII by construction, and
    saying so here turns anything else into a failure instead of into bytes a
    C++ implementation would never produce.

    Two different declarations may fold into the same number, and once a
    protocol cuts it down to a byte they will do so often. That is harmless: a
    node is found by its index and only then checked, so the number is a
    checksum of one declaration and never a key to find it by.
    """
    return zlib.crc32(canon.encode("ascii"))


def psig_param(pdesc, param):
    return psig(canon_param(pdesc, param))


def psig_action(pdesc, action):
    return psig(canon_action(pdesc, action))


def psig_from(pdesc, origin=""):
    """
    One number for what a single description declared.

    Read from the file itself with no origin, and from a file that included it
    with its name, this gives the same number — which is what lets a device say
    at build time that the interface it was handed came from the description it
    was generated against.
    """
    return psig(canon_from(pdesc, origin))


def psig_desc(pdesc):
    """
    One number for the description as a whole: the two sides can tell they mean
    the same device before the first request, and not by the first mismatch.
    """
    return psig(canon_desc(pdesc))
