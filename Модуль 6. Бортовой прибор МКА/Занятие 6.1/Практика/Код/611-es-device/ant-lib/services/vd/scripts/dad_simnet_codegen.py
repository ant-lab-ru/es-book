"""
Device access driver over the simnet model bus: pdesc -> mnp-dad-simnet.h, .cpp

A DAD implements the interface that dpi_codegen declares. This one stands the
device on the model bus: a 'ro' parameter is read from its topic, a 'wo' one is
published to it. Everything the bus cannot carry honestly stays as it was in the
interface — inherited and answering DPI_ERR_Unsupported. Actions are calls with a response, and
the bus is pub/sub. A 'rw' parameter would have to read the topic it writes
itself, and simnet does not return a client its own publications.

The topic is the device name and the parameter name: 'mnp/nav_solution'. A
composite parameter is one JSON object with a key per field.

    python3 ../main.py devices/mnp/mnp-vd.json --dad-simnet
"""


from dpi_codegen import (
    INDENT,
    banner,
    bases,
    component_includes,
    component_libraries,
    doc,
    file_base,
    kebab,
    lib_stem,
    param_signatures,
    pascal,
    render_cmake,
    section,
    write_library,
)
from dpi_codegen import library_name as dpi_library_name

DAD_VERSION = "v0.1"

# Next to vd-dpi-autogen, not inside it: one directory per generator. The driver
# includes the interface by plain name, so both directories go on the include
# path — a relative '../vd-dpi-autogen/' would freeze this layout into the code.
OUT_DIR = "dad-simnet-autogen"

# The kind a device access driver reports to simnet unless the caller says
# otherwise. It stands in for a device, so it is an imitator, not a model.
DEFAULT_KIND = "MODEL_KIND_IMITATOR"

FLOAT_TYPES = ["float", "double"]

# What a method of the interface answers. Codes of the bus stop here: the
# caller works against the interface and has no way to know there is a bus.
RC_OK = "DPI_OK"

# The topic has brought nothing yet. Not a failure of anything — a model that
# has not started, or a subscription that has not caught its first sample.
RC_NO_DATA = "DPI_ERR_NoData"

# The sample is there and is not shaped like the description says. The model
# publishes one thing and the device is described as another, and no waiting
# will make them agree: it is the stand that is assembled wrong.
RC_SHAPE = "DPI_ERR_Incompatible"

# The bus refused to carry it.
RC_UNREACHABLE = "DPI_ERR_Unreachable"


#########################################################
#       Names
#########################################################


def dad_class_name(pdesc):
    """
    Dad, not DAD: it stands next to MnpDpi in the same file, and one class name
    reading as an abbreviation while its base does not is the kind of detail
    everyone has to look up twice.
    """
    return f"{pascal(pdesc.name)}DadSimnet"


def dad_file_base(pdesc):
    return f"{kebab(pdesc.name)}-dad-simnet"


def topic(pdesc, param):
    """
    By convention, and only by convention: there is no place to write a topic
    down. simnet accepts 'a-z A-Z 0-9 / _ - .', a device name and a parameter
    name are both inside that.
    """
    return f"{pdesc.name}/{param.name}"


def published(param):
    return param.attr == "wo"


def acquired(param):
    return param.attr == "ro"


def carried(pdesc):
    """Parameters this driver implements, in declaration order."""
    return [param for param in pdesc.params.values() if acquired(param) or published(param)]


#########################################################
#       Function body
#########################################################


class Body:
    """
    Lines of a function body. Names of temporaries are numbered from one
    counter, so a nested structure never shadows the variable of its parent.
    """

    def __init__(self):
        self.lines = []
        self.count = 0

    def add(self, depth, text=""):
        self.lines.append(f"{INDENT * depth}{text}" if text else "")

    def guard(self, depth, condition, rc):
        """Any failure returns before the output is touched — see read_param."""
        self.add(depth, f"if ({condition})")
        self.add(depth, "{")
        self.add(depth + 1, f"return -{rc};")
        self.add(depth, "}")

    def temp(self, stem):
        self.count += 1
        return f"{stem}{self.count}"

    def loop(self, depth, length):
        index = self.temp("i")
        self.add(depth, f"for (int {index} = 0; {index} < {length}; ++{index})")
        self.add(depth, "{")
        return index


def declaration(type_name, name, array):
    return f"{type_name} {name}" + "".join(f"[{length}]" for length in array)


#########################################################
#       Reading a value out of JSON
#########################################################


def read(body, depth, pdesc, reader, dst, type_name, array):
    """
    Emit the statements that put the value under the ModelJsonR expression
    'reader' into the lvalue 'dst'. Every getter of ModelJsonR is strict — 1
    when the field is there and of the right type — so every one of them is
    checked: a missing field must not look like a zero.
    """
    if len(array) != 0:
        read_array(body, depth, pdesc, reader, dst, type_name, array[0])
    elif type_name in pdesc.structs:
        # A plain name is already a ModelJsonR of its own, copying it would
        # only add a line. An expression has to be held: every field reads it.
        node = reader
        if not reader.isidentifier():
            node = body.temp("o")
            body.add(depth, f"ModelJsonR {node} = {reader};")
        for number, field in enumerate(pdesc.structs[type_name].fields):
            if number != 0:
                body.add(depth)
            read(body, depth, pdesc, f'{node}.at("{field.name}")', f"{dst}.{field.name}", field.field_type, field.array)
    elif type_name in pdesc.enums:
        value = body.temp("e")
        body.add(depth, f"int64_t {value};")
        body.guard(depth, f"{reader}.i64(&{value}) != 1", RC_SHAPE)
        body.add(depth, f"{dst} = ({type_name}){value};")
    elif type_name == "bool":
        value = body.temp("b")
        body.add(depth, f"bool {value};")
        body.guard(depth, f"{reader}.b(&{value}) != 1", RC_SHAPE)
        body.add(depth, f"{dst} = {value};")
    elif type_name in FLOAT_TYPES:
        value = body.temp("f")
        body.add(depth, f"double {value};")
        body.guard(depth, f"{reader}.f64(&{value}) != 1", RC_SHAPE)
        body.add(depth, f"{dst} = ({type_name}){value};")
    else:
        value = body.temp("n")
        body.add(depth, f"int64_t {value};")
        body.guard(depth, f"{reader}.i64(&{value}) != 1", RC_SHAPE)
        body.add(depth, f"{dst} = ({type_name}){value};")


def read_array(body, depth, pdesc, reader, dst, type_name, length):
    """
    A char array is a string, everything else is a JSON array. An array of
    doubles goes through vec() in one call; the rest element by element,
    because vec() reads doubles and only doubles.
    """
    if type_name == "char":
        body.guard(depth, f"{reader}.str({dst}, {length}) < 0", RC_SHAPE)
        return
    if type_name == "double":
        body.guard(depth, f"{reader}.vec({dst}, {length}) != {length}", RC_SHAPE)
        return
    if type_name == "float":
        buffer = body.temp("v")
        body.add(depth, f"double {buffer}[{length}];")
        body.guard(depth, f"{reader}.vec({buffer}, {length}) != {length}", RC_SHAPE)
        index = body.loop(depth, length)
        body.add(depth + 1, f"{dst}[{index}] = (float){buffer}[{index}];")
        body.add(depth, "}")
        return

    node = reader
    if not reader.isidentifier():
        node = body.temp("a")
        body.add(depth, f"ModelJsonR {node} = {reader};")
    body.guard(depth, f"{node}.count() != {length}", RC_SHAPE)
    index = body.loop(depth, length)
    read(body, depth + 1, pdesc, f"{node}.at({index})", f"{dst}[{index}]", type_name, ())
    body.add(depth, "}")


def read_param(body, pdesc, param):
    """
    Read into a local and copy at the end. A getter that failed halfway must
    leave the output alone, and the caller has no way to tell how far it got.
    """
    body.add(1, "model_sample_t sample;")
    body.guard(1, f'_bus.value("{topic(pdesc, param)}", &sample) != 1', RC_NO_DATA)
    body.add(1)
    body.add(1, f"{declaration(param.type, 'out', param.array)};")
    body.add(1, "ModelJsonR root(sample.json);")
    read(body, 1, pdesc, "root", "out", param.type, param.array)
    body.add(1)
    if param.is_array:
        index = body.loop(1, param.array[0])
        body.add(2, f"value[{index}] = out[{index}];")
        body.add(1, "}")
    else:
        body.add(1, "*value = out;")
    body.add(1, f"return {RC_OK};")


#########################################################
#       Writing a value into JSON
#########################################################


def write(body, depth, pdesc, builder, src, type_name, array):
    """
    Emit the statements that build the value of 'src' into the ModelJson
    'builder'. An error in ModelJson is sticky and publish() checks it, so
    nothing here is checked on the spot.
    """
    if len(array) != 0:
        write_array(body, depth, pdesc, builder, src, type_name, array[0])
    elif type_name in pdesc.structs:
        body.add(depth, f"{builder}.obj();")
        for field in pdesc.structs[type_name].fields:
            body.add(depth, f'{builder}.key("{field.name}");')
            write(body, depth, pdesc, builder, f"{src}.{field.name}", field.field_type, field.array)
        body.add(depth, f"{builder}.end();")
    elif type_name == "bool":
        body.add(depth, f"{builder}.val({src});")
    elif type_name in FLOAT_TYPES:
        body.add(depth, f"{builder}.val((double){src});")
    else:
        body.add(depth, f"{builder}.val((int64_t){src});")


def write_array(body, depth, pdesc, builder, src, type_name, length):
    if type_name == "char":
        # str() wants a C string, and a full char[N] carries no terminator.
        # Copying into a buffer one byte longer is the only way to publish it
        # without reading past the end of the parameter.
        buffer = body.temp("s")
        body.add(depth, f"char {buffer}[{length} + 1];")
        index = body.loop(depth, length)
        body.add(depth + 1, f"{buffer}[{index}] = {src}[{index}];")
        body.add(depth, "}")
        body.add(depth, f"{buffer}[{length}] = '\\0';")
        body.add(depth, f"{builder}.str({buffer});")
        return
    if type_name == "double":
        body.add(depth, f"{builder}.vec({src}, {length});")
        return

    body.add(depth, f"{builder}.arr();")
    index = body.loop(depth, length)
    write(body, depth + 1, pdesc, builder, f"{src}[{index}]", type_name, ())
    body.add(depth, "}")
    body.add(depth, f"{builder}.end();")


def write_param(body, pdesc, param):
    body.add(1, "ModelJson j;")
    # An array parameter is already a pointer; a scalar one has to be
    # dereferenced, and in brackets: '*value.field' means '*(value.field)'.
    write(body, 1, pdesc, "j", "value" if param.is_array else "(*value)", param.type, param.array)
    body.add(1)
    body.guard(1, f'_bus.publish("{topic(pdesc, param)}", j) != 0', RC_UNREACHABLE)
    body.add(1, f"return {RC_OK};")


#########################################################
#       Files
#########################################################


def methods(pdesc):
    """One method per implemented parameter: 'ro' has only a getter, 'wo' only a setter."""
    return [(param, method) for param in carried(pdesc) for method in param_signatures(param)]


def topic_table(pdesc):
    if not carried(pdesc):
        return []
    width = max(len(topic(pdesc, param)) for param in carried(pdesc))
    rows = [
        f"//   {topic(pdesc, param):<{width}}   {param.attr}   " + ("acquired" if acquired(param) else "published")
        for param in carried(pdesc)
    ]
    rule = "//" + "=" * 78
    return [rule, "// Topics", "//"] + rows + [rule, ""]


def render_header(pdesc):
    out = banner(pdesc, "simnet DAD")
    out += [
        "#pragma once",
        "",
        f'#include "ant-lib/{file_base(pdesc)}.h"',
        "",
        '#include "ant-lib/mif-time.h"',
        '#include "ant-lib/mim-model-simnet.h"',
    ]
    out += component_includes(pdesc)
    out += [""]
    out += topic_table(pdesc)

    out += section(f"{dad_class_name(pdesc)} definition")
    inherits = ", ".join(f"public {base}" for base in bases(pdesc) + ["ITime"])
    out += [f"class {dad_class_name(pdesc)} : {inherits}", "{", "public:"]
    out += [
        f'{INDENT}/* url without a path: "ws://127.0.0.1:9000". Does not block: the bus comes up in the background. */',
        f"{INDENT}int  init(const char* simnet_url, const char* name, const char* kind = {DEFAULT_KIND});",
        "",
        f"{INDENT}/* Without it the bus is dead: one line in every iteration of the loop. */",
        f"{INDENT}int  handle();",
        f"{INDENT}void close();",
        "",
        f"{INDENT}/* ITime: the monotonic clock of the run, ticking at the rate simnet sets.",
        f"{INDENT} * The device measures its intervals by the same clock the model does, so",
        f"{INDENT} * nothing has to be converted between them. */",
        f"{INDENT}uint32_t   get_ms() override;",
        f"{INDENT}uint64_t   get_micros() override;",
        f"{INDENT}time_ccs_t get_ccs_time() override;",
        "",
    ]
    for param, method in methods(pdesc):
        out += doc(param.comment, INDENT)
        out.append(f"{INDENT}int {method.declaration()} override;")
        out.append("")
    if out[-1] == "":
        out.pop()
    out += ["", "private:", f"{INDENT}MimModelSimnet _bus;", "};", "", "// clang-format on", ""]
    return "\n".join(out)


def render_source(pdesc):
    cls = dad_class_name(pdesc)
    out = banner(pdesc, "simnet DAD")
    out += [f'#include "ant-lib/{dad_file_base(pdesc)}.h"', ""]

    out += section("Bus")
    out += [
        f"int {cls}::init(const char* simnet_url, const char* name, const char* kind)",
        "{",
        f"{INDENT}int rc = _bus.init(simnet_url, name, kind);",
        f"{INDENT}if (rc != MIM_MODEL_SIMNET_OK)",
        f"{INDENT}{{",
        f"{INDENT * 2}return rc;",
        f"{INDENT}}}",
    ]
    subscribed = [param for param in carried(pdesc) if acquired(param)]
    if subscribed:
        out.append("")
        for param in subscribed:
            out += [
                f'{INDENT}rc = _bus.subscribe("{topic(pdesc, param)}");',
                f"{INDENT}if (rc != MIM_MODEL_SIMNET_OK)",
                f"{INDENT}{{",
                f"{INDENT * 2}return rc;",
                f"{INDENT}}}",
            ]
    out += [f"{INDENT}return 0;", "}", ""]
    out += [f"int {cls}::handle()", "{", f"{INDENT}return _bus.handle();", "}", ""]
    out += [f"void {cls}::close()", "{", f"{INDENT}_bus.close();", "}", ""]

    out += section("Time")
    for signature, call in [
        ("uint32_t   get_ms()", "get_ms"),
        ("uint64_t   get_micros()", "get_micros"),
        ("time_ccs_t get_ccs_time()", "get_ccs_time"),
    ]:
        returned, name = signature.split(maxsplit=1)
        out += [f"{returned} {cls}::{name}", "{", f"{INDENT}return _bus.{call}();", "}", ""]

    if methods(pdesc):
        out += section("Parameters")
    for param, method in methods(pdesc):
        body = Body()
        if acquired(param):
            read_param(body, pdesc, param)
        else:
            write_param(body, pdesc, param)
        out += [f"int {cls}::{method.declaration()}", "{"] + body.lines + ["}", ""]

    out += ["// clang-format on", ""]
    return "\n".join(out)


def library_name(pdesc):
    return f"ant-{lib_stem(pdesc)}-dad-simnet"


def generate(pdesc, out_dir):
    return write_library(
        out_dir,
        dad_file_base(pdesc),
        render_header(pdesc),
        render_source(pdesc),
        render_cmake(
            pdesc,
            library_name(pdesc),
            dad_file_base(pdesc),
            "simnet DAD",
            links=[dpi_library_name(pdesc)] + component_libraries(pdesc) + ["ant-mim-model-simnet"],
        ),
    )
