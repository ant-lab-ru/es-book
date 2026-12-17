"""
Device document generator: pdesc -> tcu-vd.md

The same source as every other generator, read by a person instead of a
compiler. Nothing is written here that pdesc does not already hold: this module
lays the description out, it does not describe anything of its own.

The order follows the generated header — enums, structs, params, actions — so
that a reader who has both in front of them walks them the same way.

    python3 ../main.py devices/tcu/tcu-vd.json --docs   # -> devices/tcu/vd-docs-autogen/
"""

import os

from description_parser import array_suffix
from dpi_codegen import kebab, write_text

DOCS_VERSION = "v0.1"

OUT_DIR = "vd-docs-autogen"


#########################################################
#       Tables
#########################################################


def cell(text):
    """A comment is written by a person and may hold the separator itself."""
    return str(text).replace("|", "\\|")


def table(head, rows):
    if not rows:
        return []
    out = ["| " + " | ".join(head) + " |", "|" + "|".join("---" for _ in head) + "|"]
    out += ["| " + " | ".join(cell(value) for value in row) + " |" for row in rows]
    return out + [""]


def field_list(fields):
    """Arguments and response values, as the description writes them in one line."""
    if not fields:
        return "—"
    return ", ".join(f"`{field.field_type} {field.name}{array_suffix(field.array)}`" for field in fields)


def declared_type(pdesc, type_name):
    """A declared type is a link to its own section, a base type is just itself."""
    if type_name in pdesc.enums or type_name in pdesc.structs:
        return f"[`{type_name}`](#{type_name.replace('_', '-')})"
    return f"`{type_name}`"


#########################################################
#       Sections
#########################################################


def render_enums(pdesc):
    if not pdesc.enums:
        return []
    out = ["## Перечисления", ""]
    for enum in pdesc.enums.values():
        out += [f"### {enum.name}", "", f"Базовый тип `{enum.type}`, размер {enum.data_size} байт.", ""]
        out += table(["значение", "число", "комментарий"],
                     [(f"`{value.name}`", value.value, value.comment) for value in enum.values])
    return out


def render_structs(pdesc):
    if not pdesc.structs:
        return []
    out = ["## Структуры", ""]
    for struct in pdesc.structs.values():
        size = f"Размер данных {struct.data_size} байт, `sizeof` {struct.mem_size}."
        if struct.tail_free:
            size += " Хвост не добит: тип годится только типом скалярного параметра."
        out += [f"### {struct.name}", "", size, ""]
        out += table(["поле", "тип", "комментарий"],
                     [(f"`{field.name}{array_suffix(field.array)}`",
                       declared_type(pdesc, field.field_type),
                       field.comment) for field in struct.fields])
    return out


def render_params(pdesc):
    if not pdesc.params:
        return []
    rows = [
        (param.idx,
         f"`{param.name}{array_suffix(param.array)}`",
         f"`{param.attr}`",
         declared_type(pdesc, param.type),
         param.data_size,
         param.comment)
        for param in pdesc.params.values()
    ]
    return ["## Параметры", ""] + table(["индекс", "имя", "атрибут", "тип", "байт", "комментарий"], rows)


def render_actions(pdesc):
    if not pdesc.actions:
        return []
    rows = [
        (action.idx,
         f"`{action.name}`",
         field_list(action.args),
         field_list(action.resp),
         action.comment)
        for action in pdesc.actions.values()
    ]
    return ["## Действия", ""] + table(["индекс", "имя", "аргументы", "ответ", "комментарий"], rows)


def render_summary(pdesc):
    params = list(pdesc.params.values())
    rows = [
        ("перечисления", len(pdesc.enums)),
        ("структуры", len(pdesc.structs)),
        ("параметры", len(params)),
        ("действия", len(pdesc.actions)),
        ("данные параметров, байт", sum(param.data_size for param in params)),
    ]
    return table(["", "сколько"], rows)


#########################################################
#       File
#########################################################


def file_name(pdesc):
    return f"{kebab(pdesc.name)}.md"


def render_doc(pdesc):
    out = [f"# Прибор {pdesc.name}", "", "Файл сгенерирован из описания прибора. Не редактировать.", ""]
    out += render_summary(pdesc)
    out += render_enums(pdesc)
    out += render_structs(pdesc)
    out += render_params(pdesc)
    out += render_actions(pdesc)
    return "\n".join(out)


def generate(pdesc, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    path = os.path.join(out_dir, file_name(pdesc))
    return [path] if write_text(path, render_doc(pdesc)) else []
