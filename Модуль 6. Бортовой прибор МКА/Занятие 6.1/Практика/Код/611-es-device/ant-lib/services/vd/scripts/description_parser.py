"""
Device description parser: mnp.json -> pdesc

pdesc lives only in memory. The description is the single source of truth,
generators import this module and parse it themselves. The command line prints
pdesc for diagnostics.

    python3 ../main.py devices/tcu/tcu-vd.json
"""

import difflib
import glob
import json
import os
from dataclasses import dataclass, replace

PDESC_VERSION = "v0.1"


#########################################################
#       Errors
#
#       Every message is a whole sentence in both
#       languages. Parameters carry only data: names,
#       numbers, characters. A word of a language never
#       goes into a parameter, because a phrase built
#       from pieces does not translate.
#########################################################

LANGS = ["ru", "en"]
DEFAULT_LANG = "ru"

messages = {
    # -------- description as a file --------
    "VD-100": {"ru": "Файл '{path}' не читается как UTF-8: {reason}. Описания читаются как UTF-8 на любой машине — сохраните файл в UTF-8",
               "en": "File '{path}' does not read as UTF-8: {reason}. Descriptions are read as UTF-8 on every machine — save the file as UTF-8"},
    "VD-101": {"ru": "Файл '{path}' пуст. Описание — это объект JSON с ключами 'structs', 'enums', 'params', 'actions'",
               "en": "File '{path}' is empty. A description is a JSON object with 'structs', 'enums', 'params' and 'actions'"},
    "VD-102": {"ru": "Файл '{path}' не является корректным JSON: {reason}, строка {line} колонка {column}",
               "en": "File '{path}' is not valid JSON: {reason}, line {line} column {column}"},
    "VD-103": {"ru": "Файл '{path}' должен содержать объект JSON, а содержит {got}",
               "en": "File '{path}' must contain a JSON object, got {got}"},
    "VD-104": {"ru": "Описание должно быть объектом JSON, а не {got}",
               "en": "Description must be a JSON object, got {got}"},
    "VD-105": {"ru": "Имя прибора должно быть строкой, а не {got}",
               "en": "Device name must be a string, got {got}"},
    "VD-106": {"ru": "Описание не должно содержать ключ 'name': имя прибора берётся из имени файла",
               "en": "Description must not contain 'name', the device name comes from the file name"},
    "VD-107": {"ru": "Неизвестный ключ '{key}' в описании. Допустимые ключи: {known}",
               "en": "Unknown key '{key}' in the description. Known keys: {known}"},
    "VD-108": {"ru": "Секция 'enums' должна быть словарём, а не {got}",
               "en": "'enums' must be a dict, got {got}"},
    "VD-109": {"ru": "Секция 'structs' должна быть словарём, а не {got}",
               "en": "'structs' must be a dict, got {got}"},
    "VD-110": {"ru": "Секция 'params' должна быть списком, а не {got}",
               "en": "'params' must be a list, got {got}"},
    "VD-111": {"ru": "Секция 'actions' должна быть списком, а не {got}",
               "en": "'actions' must be a list, got {got}"},
    "VD-112": {"ru": "Секция 'include' должна быть списком имён, а не {got}",
               "en": "'include' must be a list of names, got {got}"},
    "VD-113": {"ru": "Включение должно быть именем описания без пути и расширения, а не {got}",
               "en": "An include must be the name of a description, without a path or an extension, got {got}"},
    "VD-114": {"ru": "Включение '{name}' не найдено. Искали: {looked}",
               "en": "Include '{name}' was not found. Looked in: {looked}"},
    "VD-117": {"ru": "Шаблон поиска '{pattern}' не совпал ни с одним каталогом",
               "en": "Search pattern '{pattern}' matched no directory"},
    "VD-115": {"ru": "Включения зациклены: {chain}",
               "en": "Includes make a cycle: {chain}"},
    "VD-116": {"ru": "Имя '{name}' объявлено и в '{here}', и в '{there}'. Включённые описания делят одно пространство имён",
               "en": "'{name}' is declared both in '{here}' and in '{there}'. Included descriptions share one namespace"},

    # -------- enums --------
    "VD-201": {"ru": "Перечисление '{name}' должно быть словарём с ключами 'type' и 'values'",
               "en": "Enum '{name}' must be a dict with 'type' and 'values'"},
    "VD-202": {"ru": "Перечисление '{name}' должно содержать строку 'type'",
               "en": "Enum '{name}' must contain 'type' string"},
    "VD-203": {"ru": "Перечисление '{name}' должно содержать список 'values' хотя бы с одним значением",
               "en": "Enum '{name}' must contain 'values' list with at least one value"},
    "VD-204": {"ru": "Неизвестный ключ '{key}' в перечислении '{name}'. Допустимые ключи: {known}",
               "en": "Unknown key '{key}' in enum '{name}'. Known keys: {known}"},
    "VD-205": {"ru": "Недопустимый тип '{type}' перечисления '{name}'. Допустимы: {known}",
               "en": "Invalid type '{type}' of enum '{name}'. Must be one of: {known}"},
    "VD-206": {"ru": "Значение перечисления '{name}' должно быть строкой",
               "en": "Value of enum '{name}' must be a string"},
    "VD-207": {"ru": "У значения '{value_name}' перечисления '{name}' не указано число. Каждое значение пишется явно: {value_name} = <число>",
               "en": "Value '{value_name}' of enum '{name}' has no value. Every value must be written out: {value_name} = <number>"},
    "VD-208": {"ru": "Значение '{line}' перечисления '{name}' должно содержать не более одного '='",
               "en": "Value '{line}' of enum '{name}' must contain not more than one '='"},
    "VD-209": {"ru": "Недопустимое число '{text}' у '{name}.{value_name}'. Ожидается целое",
               "en": "Invalid value '{text}' of '{name}.{value_name}'. Expected an integer"},
    "VD-210": {"ru": "Число {value} у '{name}.{value_name}' не помещается в тип '{type}' ({low}..{high})",
               "en": "Value {value} of '{name}.{value_name}' does not fit into '{type}' ({low}..{high})"},
    "VD-211": {"ru": "Повторяющееся имя значения '{value_name}' в перечислении '{name}'",
               "en": "Duplicate value name '{value_name}' in enum '{name}'"},
    "VD-212": {"ru": "Повторяющееся число {value} в перечислении '{name}': '{value_name}' повторяет '{first}'",
               "en": "Duplicate value {value} in enum '{name}': '{value_name}' repeats '{first}'"},

    # -------- structs and layout --------
    "VD-301": {"ru": "Структура '{name}' должна быть непустым списком объявлений полей",
               "en": "Struct '{name}' must be a non empty list of field definitions"},
    "VD-302": {"ru": "Поле структуры '{name}' должно быть строкой, а не {got}",
               "en": "Field of struct '{name}' must be a string, got {got}"},
    "VD-303": {"ru": "Повторяющееся имя поля '{field}' в структуре '{name}'",
               "en": "Duplicate field name '{field}' in struct '{name}'"},
    "VD-311": {"ru": "Структура '{name}' не выровнена: компилятор вставит {padding} байт(а) набивки между полями:\n{layout}\n    Переставьте поля, широкие типы вперёд, или добавьте явные поля-заполнители.",
               "en": "Struct '{name}' is not naturally aligned, the compiler would insert {padding} padding byte(s) between the fields:\n{layout}\n    Reorder the fields, wider types first, or add explicit reserved fields."},
    "VD-312": {"ru": "Аргументы '{name}()' не выровнены: компилятор вставит {padding} байт(а) набивки между ними:\n{layout}\n    Переставьте аргументы, широкие типы вперёд, или добавьте явные заполнители.",
               "en": "Arguments of '{name}()' are not naturally aligned, the compiler would insert {padding} padding byte(s) between the fields:\n{layout}\n    Reorder the arguments, wider types first, or add explicit reserved fields."},
    "VD-313": {"ru": "Ответ '{name}()' не выровнен: компилятор вставит {padding} байт(а) набивки между полями:\n{layout}\n    Переставьте поля, широкие типы вперёд, или добавьте явные заполнители.",
               "en": "Response of '{name}()' is not naturally aligned, the compiler would insert {padding} padding byte(s) between the fields:\n{layout}\n    Reorder the fields, wider types first, or add explicit reserved fields."},
    "VD-321": {"ru": "У структуры '{name}' не добит хвост ({tail} байт), а она использована элементом массива в параметре '{where}'. Такую структуру можно использовать только типом скалярного параметра. Добавьте поле-заполнитель или используйте её только параметром.",
               "en": "Struct '{name}' has {tail} trailing padding byte(s) and is used as an array element in param '{where}'. A struct with an unpadded tail can only be a scalar parameter type. Add a reserved field, or use the struct as a parameter only."},
    "VD-322": {"ru": "У структуры '{name}' не добит хвост ({tail} байт), а она использована полем структуры '{where}'. Такую структуру можно использовать только типом скалярного параметра. Добавьте поле-заполнитель или используйте её только параметром.",
               "en": "Struct '{name}' has {tail} trailing padding byte(s) and is used as a field of struct '{where}'. A struct with an unpadded tail can only be a scalar parameter type. Add a reserved field, or use the struct as a parameter only."},
    "VD-324": {"ru": "У структуры '{name}' не добит хвост ({tail} байт), а она использована аргументом '{where}()'. Такую структуру можно использовать только типом скалярного параметра. Добавьте поле-заполнитель или используйте её только параметром.",
               "en": "Struct '{name}' has {tail} trailing padding byte(s) and is used in the arguments of '{where}()'. A struct with an unpadded tail can only be a scalar parameter type. Add a reserved field, or use the struct as a parameter only."},
    "VD-325": {"ru": "У структуры '{name}' не добит хвост ({tail} байт), а она использована полем ответа '{where}()'. Такую структуру можно использовать только типом скалярного параметра. Добавьте поле-заполнитель или используйте её только параметром.",
               "en": "Struct '{name}' has {tail} trailing padding byte(s) and is used in the response of '{where}()'. A struct with an unpadded tail can only be a scalar parameter type. Add a reserved field, or use the struct as a parameter only."},

    # -------- params --------
    "VD-401": {"ru": "Параметр '{item}' должен быть строкой вида 'атрибут тип имя[длина] // комментарий', например 'rw uint8_t counter'",
               "en": "Param '{item}' must be a string: 'attr type name[optional array] // comment', for example 'rw uint8_t counter'"},
    "VD-402": {"ru": "Параметр '{item}' должен содержать три слова до комментария: 'атрибут тип имя[длина]'",
               "en": "Param '{item}' must contain three words before the comment: 'attr type name[optional array]'"},
    "VD-403": {"ru": "Повторяющийся параметр '{item}'",
               "en": "Duplicate param '{item}'"},
    "VD-404": {"ru": "Недопустимый атрибут '{attr}'. Допустимы: {known}",
               "en": "Invalid attribute '{attr}'. Attribute must be one of: {known}"},

    # -------- actions --------
    "VD-501": {"ru": "Действие '{item}' должно быть строкой вида '{{ответ}} имя(аргументы) // комментарий', например 'reset()'",
               "en": "Action '{item}' must be a string: '{{resp}} name(args) // comment', for example 'reset()'"},
    "VD-502": {"ru": "Действие '{item}' должно содержать список аргументов в круглых скобках",
               "en": "Action '{item}' must contain the argument list in round brackets"},
    "VD-503": {"ru": "Действие '{item}': скобки в неверном порядке",
               "en": "Action '{item}': invalid brackets sequence"},
    "VD-504": {"ru": "Повторяющееся действие '{item}'",
               "en": "Duplicate action '{item}'"},
    "VD-506": {"ru": "Действие '{item}': ответ всегда пишется в фигурных скобках, например '{{uint8_t value}} name()'",
               "en": "Action '{item}': a response is always written in braces, for example '{{uint8_t value}} name()'"},
    "VD-507": {"ru": "Действие '{item}': ответ пишется один раз, как '{{uint8_t value}} name()'",
               "en": "Action '{item}': a response is written once as '{{uint8_t value}} name()'"},
    "VD-508": {"ru": "Действие '{item}': лишние символы перед '{{'",
               "en": "Action '{item}': unexpected symbols before '{{'"},
    "VD-509": {"ru": "Действие '{item}': в фигурных скобках должно быть хотя бы одно значение",
               "en": "Action '{item}': response braces must contain at least one value"},
    "VD-510": {"ru": "Действие '{item}': после ответа ожидается ровно одно имя",
               "en": "Action '{item}': exactly one name is expected after the response"},
    "VD-511": {"ru": "Повторяющееся имя аргумента '{field}' в '{name}()'",
               "en": "Duplicate argument name '{field}' in '{name}()'"},
    "VD-512": {"ru": "Повторяющееся имя поля ответа '{field}' в '{name}()'",
               "en": "Duplicate response value name '{field}' in '{name}()'"},

    # -------- two descriptions --------
    "VD-701": {"ru": "Параметр '{name}' есть в описании интерфейса, но у прибора '{device}' его нет",
               "en": "Param '{name}' is in the interface description, and the device '{device}' does not have it"},
    "VD-702": {"ru": "Параметр '{name}' объявлен по-разному:\n    интерфейс: {ours}\n    прибор:    {theirs}\n    Флаг --relaxed оставляет несовпавшее нереализованным вместо ошибки.",
               "en": "Param '{name}' is declared differently:\n    interface: {ours}\n    device:    {theirs}\n    The --relaxed flag leaves what does not match unimplemented instead of failing."},
    "VD-703": {"ru": "Действие '{name}()' есть в описании интерфейса, но у прибора '{device}' его нет",
               "en": "Action '{name}()' is in the interface description, and the device '{device}' does not have it"},
    "VD-704": {"ru": "Действие '{name}()' объявлено по-разному:\n    интерфейс: {ours}\n    прибор:    {theirs}\n    Флаг --relaxed оставляет несовпавшее нереализованным вместо ошибки.",
               "en": "Action '{name}()' is declared differently:\n    interface: {ours}\n    device:    {theirs}\n    The --relaxed flag leaves what does not match unimplemented instead of failing."},

    # -------- names, types, comments --------
    "VD-601": {"ru": "Имя прибора не может быть пустым",
               "en": "Device name must not be empty"},
    "VD-602": {"ru": "Недопустимый символ '{char}' в имени прибора '{name}'. Допустимы: a-z, A-Z, 0-9, _, -",
               "en": "Invalid character '{char}' in device name '{name}'. Allowed: a-z, A-Z, 0-9, _, -"},
    "VD-603": {"ru": "Недопустимый первый символ '{char}' в имени прибора '{name}'",
               "en": "Invalid first character '{char}' in device name '{name}'"},
    "VD-604": {"ru": "Имя не может быть пустым",
               "en": "Name must not be empty"},
    "VD-605": {"ru": "Недопустимый символ '{char}' в имени '{name}'. Имя должно быть идентификатором C",
               "en": "Invalid character '{char}' in name '{name}'. Name must be a c-style name"},
    "VD-606": {"ru": "Недопустимый первый символ '{char}' в имени '{name}'. Имя не может начинаться с цифры",
               "en": "Invalid first character '{char}' in name '{name}'. A name can not start with a numeral"},
    "VD-607": {"ru": "Неизвестный тип '{type}'. Нет ни среди базовых {base}, ни среди объявленных {declared}",
               "en": "Invalid type '{type}'. Not found in base types {base} and declared types {declared}"},
    "VD-608": {"ru": "Неверное объявление '{item}'. Например: 'uint8_t name' или 'uint16_t values[3]'",
               "en": "Invalid field definition '{item}'. Example: 'uint8_t name' or 'uint16_t values[3]'"},
    "VD-609": {"ru": "Неверное имя '{name}'. Ожидается 'var_name' или 'var_name[16]'",
               "en": "Invalid name '{name}'. Name must be 'var_name' or 'var_name[16]'"},
    "VD-610": {"ru": "Неверное имя '{name}'. Длина массива — число от 1",
               "en": "Invalid name '{name}'. Array length must be a number of 1 or more"},
    "VD-611": {"ru": "Имя '{name}' уже занято, повторно использовать его нельзя",
               "en": "Name '{name}' is already taken, it can not be used again"},
    "VD-612": {"ru": "Объявление '{item}' должно содержать не более одного комментария '//'",
               "en": "Item '{item}' must contain not more than one comment with '//'"},
    "VD-613": {"ru": "Неверный комментарий в '{item}'. Комментарий пишется один раз, как '/* текст */'",
               "en": "Invalid comment in '{item}'. A comment is written once as '/* text */'"},
    "VD-614": {"ru": "Имя '{name}' уже занято, а генератор объявит им структуру аргументов '{action}()'",
               "en": "Name '{name}' is already taken, and the generator declares the argument structure of '{action}()' with it"},
    "VD-615": {"ru": "Имя '{name}' уже занято, а генератор объявит им структуру ответа '{action}()'",
               "en": "Name '{name}' is already taken, and the generator declares the response structure of '{action}()' with it"},

    # -------- layout table --------
    "VD-951": {"ru": "смещение|размер|выравн.|поле",
               "en": "offset|size|align|field"},
    "VD-952": {"ru": "  <-- нужно смещение {offset}, перед ним {pad} байт(а) набивки",
               "en": "  <-- needs offset {offset}, {pad} padding byte(s) before it"},

    # -------- hints --------
    "VD-901": {"ru": "Возможно, имелось в виду '{close}'?",
               "en": "Did you mean '{close}'?"},
    "VD-902": {"ru": "Значения разделяются запятой.",
               "en": "Values are separated by ','."},
    "VD-903": {"ru": "Каждое поле структуры — отдельная строка.",
               "en": "Every field of a struct is a separate line."},
    "VD-904": {"ru": "Каждый параметр — отдельная строка.",
               "en": "Every param is a separate line."},
    "VD-905": {"ru": "Параметр комментируется через '//'.",
               "en": "A param is commented with '//'."},
    "VD-906": {"ru": "Аргумент комментируется через '/* текст */', а '//' съел бы остаток строки.",
               "en": "An argument is commented as '/* text */', '//' would swallow the rest of the line."},
    "VD-907": {"ru": "Флаг --relaxed оставляет несовпавшее нереализованным вместо ошибки.",
               "en": "The --relaxed flag leaves what does not match unimplemented instead of failing."},
}


class DescriptionError(ValueError):
    """Carries a code and its data, the language is chosen when it is printed."""

    def __init__(self, code, hint=None, **params):
        self.code = code
        self.hint = hint
        self.params = params
        super().__init__(self.text())

    def text(self, lang=DEFAULT_LANG):
        params = dict(self.params)
        if "plan" in params:
            params["layout"] = format_layout(params.pop("plan"), lang)
        out = f"{self.code} " + messages[self.code][lang].format(**params)
        if self.hint is not None:
            out += " " + messages[self.hint][lang].format(**self.params)
        return out


def fail(code, hint=None, **params):
    raise DescriptionError(code, hint, **params)


#########################################################
#       Base types
#########################################################

# Natural alignment of a scalar equals its size
base_type_sizes = {
    "uint8_t": 1,
    "int8_t": 1,
    "uint16_t": 2,
    "int16_t": 2,
    "uint32_t": 4,
    "int32_t": 4,
    "uint64_t": 8,
    "int64_t": 8,
    "int": 4,
    "bool": 1,
    "char": 1,
    "float": 4,
    "double": 8,
}

base_types = list(base_type_sizes.keys())

param_attrs = ["ro", "wo", "rw", "rws"]

description_keys = ["include", "structs", "enums", "params", "actions"]
enum_keys = ["type", "values"]


def quoted(items):
    return ", ".join(f"'{item}'" for item in items)


def check_keys(keys, known, code, **where):
    for key in keys:
        if key in known:
            continue
        close = difflib.get_close_matches(key, known, n=1)
        fail(code, hint="VD-901" if close else None,
             key=key, known=quoted(known), close=close[0] if close else "", **where)


enum_types = ["uint8_t", "int8_t", "uint16_t", "int16_t", "uint32_t", "int32_t", "uint64_t", "int64_t", "int"]


#########################################################
#       Generated names
#
#       An argument list and a response are unnamed in
#       the description, so a generator has to name the
#       structures itself. The names it picks land in the
#       same namespace as the declared types, so the rule
#       for them lives here, next to the check that keeps
#       the namespace free.
#########################################################


def c_device_name(device_name):
    """A device name may contain '-', a name in C++ may not."""
    return device_name.replace("-", "_")


def action_args_type(device_name, action_name):
    return f"{c_device_name(device_name)}_{action_name}_args_t"


def action_resp_type(device_name, action_name):
    return f"{c_device_name(device_name)}_{action_name}_resp_t"


def value_range(enum_type):
    bits = base_type_sizes[enum_type] * 8
    if enum_type.startswith("u"):
        return 0, (1 << bits) - 1
    return -(1 << (bits - 1)), (1 << (bits - 1)) - 1


#########################################################
#       pdesc
#########################################################


@dataclass(frozen=True)
class Field:
    name: str
    field_type: str
    array: tuple
    comment: str


@dataclass(frozen=True)
class EnumValue:
    name: str
    value: int
    comment: str


@dataclass(frozen=True)
class Enum:
    name: str
    type: str
    values: tuple
    data_size: int
    mem_size: int
    align: int
    origin: str = ""  # the include that declared it, empty when the device did


@dataclass(frozen=True)
class Struct:
    name: str
    fields: tuple
    data_size: int
    mem_size: int
    align: int
    origin: str = ""  # the include that declared it, empty when the device did

    @property
    def tail_free(self):
        return self.data_size != self.mem_size


@dataclass(frozen=True)
class Param:
    name: str
    idx: int
    attr: str
    type: str
    array: tuple
    data_size: int
    mem_size: int
    align: int
    comment: str
    origin: str = ""  # the include it came from, empty when the device declares it itself

    @property
    def readable(self):
        return self.attr in ["ro", "rw", "rws"]

    @property
    def writable(self):
        return self.attr in ["wo", "rw", "rws"]

    @property
    def savable(self):
        return self.attr == "rws"

    @property
    def is_array(self):
        return len(self.array) > 0


@dataclass(frozen=True)
class Action:
    name: str
    idx: int
    args: tuple
    resp: tuple
    args_size: int
    resp_size: int
    args_mem_size: int
    resp_mem_size: int
    args_align: int
    resp_align: int
    comment: str
    origin: str = ""  # the include it came from, empty when the device declares it itself

    @property
    def has_args(self):
        return len(self.args) > 0

    @property
    def has_resp(self):
        return len(self.resp) > 0


@dataclass(frozen=True)
class Pdesc:
    name: str
    version: str
    enums: dict
    structs: dict
    params: dict
    actions: dict
    components: tuple = ()  # what was included, in the order the nodes were taken
    source: dict = None  # the description as written, includes already resolved


#########################################################
#       Layout
#########################################################


def array_suffix(array):
    return "".join([f"[{length}]" for length in array])


def type_mem_size(declared, type_name):
    """sizeof: the data size rounded up to the alignment of the type."""
    if type_name in base_types:
        return base_type_sizes[type_name]
    return declared[type_name].mem_size


def type_data_size(declared, type_name):
    """Size of the data itself: no trailing padding."""
    if type_name in base_types:
        return base_type_sizes[type_name]
    return declared[type_name].data_size


def type_align(declared, type_name):
    if type_name in base_types:
        return base_type_sizes[type_name]
    return declared[type_name].align  # an enum is laid out as its type


def field_mem_size(declared, field_type, array):
    size = type_mem_size(declared, field_type)
    for dimension in array:
        size *= dimension
    return size


def round_up(size, align):
    return ((size + align - 1) // align) * align


def layout(declared, fields):
    offset = 0
    align = 1
    rows = []
    for field in fields:
        size = field_mem_size(declared, field.field_type, field.array)
        field_align = type_align(declared, field.field_type)  # an array is aligned as its element
        align = max(align, field_align)
        pad_before = (-offset) % field_align
        offset += pad_before
        rows.append({"field": field, "offset": offset, "size": size, "align": field_align, "pad": pad_before})
        offset += size
    return {"rows": rows, "data_size": offset, "align": align, "mem_size": round_up(offset, align)}


def format_layout(plan, lang=None):
    """Column widths follow the header, so the table stays aligned in any language."""
    lang = lang or DEFAULT_LANG
    head = messages["VD-951"][lang].split("|")
    width = [max(len(head[0]), 6), max(len(head[1]), 4), max(len(head[2]), 5)]

    out = [f"    {head[0]:>{width[0]}}  {head[1]:>{width[1]}}  {head[2]:>{width[2]}}  {head[3]}"]
    for row in plan["rows"]:
        field = row["field"]
        decl = f"{field.field_type} {field.name}{array_suffix(field.array)}"
        note = messages["VD-952"][lang].format(offset=row["offset"], pad=row["pad"]) if row["pad"] else ""
        out.append(
            f'    {row["offset"]:>{width[0]}}  {row["size"]:>{width[1]}}  '
            f'{row["align"]:>{width[2]}}  {decl}{note}'
        )
    return "\n".join(out)


def check_unique_names(fields, code, **where):
    seen = []
    for field in fields:
        if field.name in seen:
            fail(code, field=field.name, **where)
        seen.append(field.name)


def check_no_inner_padding(declared, name, fields, code="VD-311"):
    """
    Padding between fields shifts every following field, so the layout would
    stop matching the description. Trailing padding is allowed: nothing follows
    it, so it changes nothing.
    """
    plan = layout(declared, fields)
    padding = sum(row["pad"] for row in plan["rows"])
    if padding != 0:
        fail(code, name=name, padding=padding, plan=plan)
    return plan


#########################################################
#       Parser
#########################################################


class DescriptionParser:

    def __init__(self, json_desc, device_name, origins=None, components=()):
        if type(json_desc) != dict:
            fail("VD-104", got=type(json_desc).__name__)
        if type(device_name) != str:
            fail("VD-105", got=type(device_name).__name__)

        # Where each node came from: the name of the included description, or
        # an empty string for a node the device declared itself. Kept parallel
        # to the lists, because a merged description is written as one.
        self.origins = origins or {}
        self.type_origins = (origins or {}).get("types", {})
        self.components = tuple(components)
        self.number = 0

        self.enums = {}
        self.structs = {}
        self.params = {}
        self.actions = {}
        self.declared = {}  # enums and structs together, this is what a type name resolves through
        self.taken = {}  # every name that reaches C++ at file scope: structs, enums, enum values

        enums = json_desc.get("enums")
        structs = json_desc.get("structs")
        params = json_desc.get("params")
        actions = json_desc.get("actions")

        if "name" in json_desc:
            fail("VD-106")
        check_keys(json_desc, description_keys, "VD-107")
        if enums is not None and type(enums) != dict:
            fail("VD-108", got=type(enums).__name__)
        if structs is not None and type(structs) != dict:
            fail("VD-109", got=type(structs).__name__)
        if params is not None and type(params) != list:
            fail("VD-110", got=type(params).__name__)
        if actions is not None and type(actions) != list:
            fail("VD-111", got=type(actions).__name__)

        self.device_name = self.check_device_name(device_name)
        self.process_enums(enums)
        self.process_structs(structs)
        self.process_params(params)
        self.process_actions(actions)

    def get_pdesc(self):
        return Pdesc(
            name=self.device_name,
            version=PDESC_VERSION,
            enums=self.enums,
            structs=self.structs,
            params=self.params,
            actions=self.actions,
            components=self.components,
        )

    #################################################
    #           Enums
    #################################################
    def process_enums(self, enums):
        if enums is None or len(enums) == 0:
            return
        for enum_name, body in enums.items():
            self.process_enum(enum_name, body)

    def process_enum(self, enum_name, body):
        self.check_c_cpp_name(enum_name)
        self.take_name(enum_name)
        if type(body) != dict:
            fail("VD-201", name=enum_name)

        check_keys(body, enum_keys, "VD-204", name=enum_name)
        enum_type = body.get("type")
        values_body = body.get("values")
        if type(enum_type) != str:
            fail("VD-202", name=enum_name)
        if type(values_body) != list or len(values_body) == 0:
            fail("VD-203", name=enum_name)
        if enum_type not in enum_types:
            fail("VD-205", type=enum_type, name=enum_name, known=quoted(enum_types))

        low, high = value_range(enum_type)
        values = []
        used_names = []
        used_values = {}
        for line in values_body:
            if type(line) != str:
                fail("VD-206", name=enum_name)
            value_name, value, comment = self.split_enum_value(enum_name, line)
            if value < low or value > high:
                fail("VD-210", value=value, name=enum_name, value_name=value_name, type=enum_type, low=low, high=high)
            if value_name in used_names:
                fail("VD-211", value_name=value_name, name=enum_name)
            if value in used_values:
                fail("VD-212", value=value, name=enum_name, value_name=value_name, first=used_values[value])
            self.take_name(value_name)
            used_names.append(value_name)
            used_values[value] = value_name
            values.append(EnumValue(name=value_name, value=value, comment=comment))

        size = base_type_sizes[enum_type]
        enum = Enum(name=enum_name, type=enum_type, values=tuple(values), data_size=size, mem_size=size, align=size,
                    origin=self.type_origins.get(enum_name, ""))
        self.enums[enum_name] = enum
        self.declared[enum_name] = enum

    def split_enum_value(self, enum_name, line):
        declaration, comment = self.split_comment(line)
        halfs = declaration.split("=")
        if len(halfs) > 2:
            fail("VD-208", line=line, name=enum_name)
        value_name = self.check_c_cpp_name(halfs[0].strip())
        if len(halfs) == 1:
            fail("VD-207", value_name=value_name, name=enum_name)
        text = halfs[1].strip()
        try:
            return value_name, int(text, 0), comment
        except ValueError:
            fail("VD-209", text=text, name=enum_name, value_name=value_name)

    #################################################
    #           Structs
    #################################################
    def process_structs(self, structs):
        if structs is None or len(structs) == 0:
            return
        for struct_name, struct in structs.items():
            self.process_struct(struct_name, struct)

    def process_struct(self, type_name, struct):
        self.check_c_cpp_name(type_name)
        self.take_name(type_name)
        if type(struct) != list or len(struct) == 0:
            fail("VD-301", name=type_name)

        for field in struct:
            if type(field) != str:
                fail("VD-302", name=type_name, got=type(field).__name__)
        fields = tuple(self.check_field(*self.split_comment(field), inline=False) for field in struct)
        check_unique_names(fields, "VD-303", name=type_name)
        for field in fields:
            self.check_tail_free_usage(field.field_type, "VD-322", type_name)
        plan = check_no_inner_padding(self.declared, type_name, fields)
        declared_type = Struct(
            name=type_name,
            fields=fields,
            data_size=plan["data_size"],
            mem_size=plan["mem_size"],
            align=plan["align"],
            origin=self.type_origins.get(type_name, ""),
        )
        self.structs[type_name] = declared_type
        self.declared[type_name] = declared_type

    #################################################
    #           Params
    #################################################
    def origin_of(self, key):
        """The include a node came from, by its place in the merged list."""
        origins = self.origins.get(key, ())
        return origins[self.number] if self.number < len(origins) else ""

    def process_params(self, params):
        if params is None or len(params) == 0:
            return
        for self.number, p in enumerate(params):
            if type(p) != str:
                fail("VD-401", item=p)
            self.process_param(p)

    def process_param(self, p):
        declaration, comment = self.split_comment(p)

        words = declaration.split()
        if len(words) != 3:
            hint = None
            if ";" in declaration:
                hint = "VD-904"
            elif "/*" in p:
                hint = "VD-905"
            fail("VD-402", hint=hint, item=p)

        attr = self.check_attr(words[0])
        param_type = self.check_type(words[1])
        param_name, array = self.split_var_name(words[2])

        if param_name in self.params:
            fail("VD-403", item=p)
        self.params[param_name] = Param(
            name=param_name,
            idx=len(self.params),
            attr=attr,
            type=param_type,
            array=array,
            data_size=self.param_data_size(param_type, array, param_name),
            mem_size=field_mem_size(self.declared, param_type, array),
            align=type_align(self.declared, param_type),  # an array is aligned as its element
            comment=comment,
            origin=self.origin_of("params"),
        )

    #################################################
    #           Actions
    #################################################
    def process_actions(self, actions):
        if actions is None or len(actions) == 0:
            return
        for self.number, a in enumerate(actions):
            if type(a) != str:
                fail("VD-501", item=a)
            self.process_action(a)

    def process_action(self, a):
        declaration, comment = self.split_comment(a)

        if declaration.count("(") != 1 or declaration.count(")") != 1:
            hint = "VD-906" if "(" in a and "//" in a and a.index("(") < a.index("//") else None
            fail("VD-502", hint=hint, item=a)
        left = declaration.index("(")
        right = declaration.index(")")
        if left >= right or left == 0:
            fail("VD-503", item=a)

        resp, action_name = self.split_resp_and_name(declaration[:left])
        args = self.split_args(declaration[left + 1 : right])

        check_unique_names(args, "VD-511", name=action_name)
        check_unique_names(resp, "VD-512", name=action_name)
        for field in args:
            self.check_tail_free_usage(field.field_type, "VD-324", action_name)
        for field in resp:
            self.check_tail_free_usage(field.field_type, "VD-325", action_name)
        args_plan = check_no_inner_padding(self.declared, action_name, args, "VD-312")
        resp_plan = check_no_inner_padding(self.declared, action_name, resp, "VD-313")

        if action_name in self.actions:
            fail("VD-504", item=a)
        if len(args) != 0:
            self.take_generated_name(action_args_type(self.device_name, action_name), "VD-614", action_name)
        if len(resp) != 0:
            self.take_generated_name(action_resp_type(self.device_name, action_name), "VD-615", action_name)
        self.actions[action_name] = Action(
            name=action_name,
            idx=len(self.actions),
            args=args,
            resp=resp,
            args_size=args_plan["data_size"],
            resp_size=resp_plan["data_size"],
            args_mem_size=args_plan["mem_size"],
            resp_mem_size=resp_plan["mem_size"],
            args_align=args_plan["align"],
            resp_align=resp_plan["align"],
            comment=comment,
            origin=self.origin_of("actions"),
        )

    def split_resp_and_name(self, s):
        s = s.strip()

        if "{" not in s and "}" not in s:
            words = s.split()
            if len(words) == 1:
                return (), self.check_c_cpp_name(words[0])
            fail("VD-506", item=s)

        if s.count("{") != 1 or s.count("}") != 1 or s.index("{") > s.index("}"):
            fail("VD-507", item=s)
        if len(s.split("{")[0].strip()) != 0:
            fail("VD-508", item=s)

        head, tail = s.split("}")
        body = head[head.index("{") + 1 :]
        if len(body.strip()) == 0:
            fail("VD-509", item=s)
        resp = tuple(self.check_field(*self.split_block_comment(one)) for one in self.split_outside_comments(body, ","))

        tail_words = tail.split()
        if len(tail_words) != 1:
            fail("VD-510", item=s)
        return resp, self.check_c_cpp_name(tail_words[0])

    def split_args(self, s):
        if len(s.strip()) == 0:
            return ()
        return tuple(self.check_field(*self.split_block_comment(word)) for word in self.split_outside_comments(s, ","))

    #################################################
    #           Checks
    #################################################
    def take_name(self, name):
        if name in self.taken:
            fail("VD-611", name=name)
        self.taken[name] = True

    def take_generated_name(self, name, code, action_name):
        """
        A name the description never writes but a generator does. It reaches
        C++ at file scope like any declared type, so the description must not
        have spent it on something else.
        """
        if name in self.taken:
            fail(code, name=name, action=action_name)
        self.taken[name] = True

    def check_tail_free_usage(self, type_name, code, where):
        declared_type = self.declared.get(type_name)
        if declared_type is None or not getattr(declared_type, "tail_free", False):
            return
        fail(code, name=type_name, tail=declared_type.mem_size - declared_type.data_size, where=where)

    def param_data_size(self, param_type, array, param_name):
        if len(array) == 0:
            return type_data_size(self.declared, param_type)
        self.check_tail_free_usage(param_type, "VD-321", param_name)
        return field_mem_size(self.declared, param_type, array)

    def split_comment(self, s):
        halfs = s.split("//")
        if len(halfs) > 2:
            fail("VD-612", item=s)
        if len(halfs) == 2:
            return halfs[0].strip(), halfs[1].strip()
        return halfs[0].strip(), ""

    def split_block_comment(self, s):
        if "/*" not in s and "*/" not in s:
            return s.strip(), ""
        if s.count("/*") != 1 or s.count("*/") != 1 or s.index("/*") > s.index("*/"):
            fail("VD-613", item=s.strip())
        left = s.index("/*")
        right = s.index("*/")
        return (s[:left] + s[right + 2 :]).strip(), s[left + 2 : right].strip()

    def split_outside_comments(self, s, separator):
        parts = []
        current = ""
        inside = False
        i = 0
        while i < len(s):
            if s[i : i + 2] == "/*":
                inside, current, i = True, current + "/*", i + 2
                continue
            if s[i : i + 2] == "*/":
                inside, current, i = False, current + "*/", i + 2
                continue
            if s[i] == separator and not inside:
                parts.append(current)
                current = ""
                i += 1
                continue
            current += s[i]
            i += 1
        parts.append(current)
        return parts


    def check_device_name(self, name):
        if len(name) == 0:
            fail("VD-601")
        for i, c in enumerate(name):
            if not ("a" <= c <= "z" or "A" <= c <= "Z" or "0" <= c <= "9" or c in "_-"):
                fail("VD-602", char=c, name=name)
            if i == 0 and ("0" <= c <= "9" or c == "-"):
                fail("VD-603", char=c, name=name)
        return name

    def check_c_cpp_name(self, name):
        if len(name) == 0:
            fail("VD-604")
        for i, c in enumerate(name):
            if not ("a" <= c <= "z" or "A" <= c <= "Z" or "0" <= c <= "9" or c == "_"):
                fail("VD-605", char=c, name=name)
            if i == 0 and "0" <= c <= "9":
                fail("VD-606", char=c, name=name)
        return name

    def check_attr(self, attr):
        if attr not in param_attrs:
            fail("VD-404", attr=attr, known=quoted(param_attrs))
        return attr

    def check_type(self, type_name):
        if type_name in self.declared or type_name in base_types:
            return type_name
        fail("VD-607", type=type_name, base=quoted(base_types), declared=quoted(self.declared.keys()))

    def check_field(self, s, comment="", inline=True):
        words = s.split()
        if len(words) != 2:
            hint = None
            if ";" in s:
                hint = "VD-902" if inline else "VD-903"
            fail("VD-608", hint=hint, item=s)
        field_type = self.check_type(words[0])
        name, array = self.split_var_name(words[1])
        return Field(name=name, field_type=field_type, array=array, comment=comment)

    def split_var_name(self, name):
        if name.count("[") == 0 and name.count("]") == 0:
            return self.check_c_cpp_name(name), ()
        if name.count("[") != 1 or name.count("]") != 1:
            fail("VD-609", name=name)
        left = name.index("[")
        right = name.index("]")
        if left >= right or left == 0 or right != len(name) - 1:
            fail("VD-609", name=name)
        length = name[left + 1 : right]
        if not length.isdigit() or int(length) < 1:
            fail("VD-610", name=name)
        return self.check_c_cpp_name(name[:left]), (int(length),)


#########################################################
#       Entry points
#########################################################


def parse(json_desc, device_name, origins=None, components=(), source=None):
    parser = DescriptionParser(json_desc, device_name, origins, components)
    return replace(parser.get_pdesc(), source=source if source is not None else json_desc)


def name_of(path):
    return os.path.splitext(os.path.basename(path))[0]


def read_json(path):
    """A description as it is written, without a word about what it means."""
    # UTF-8, and never what the machine happens to prefer. Without this Python
    # asks the locale, and then a description reads as one thing where it was
    # written and as another where it is generated from: on a Russian Windows
    # every comment of every device comes out of the generator as rubbish, and
    # nothing downstream notices, because a comment is not part of what PSIG
    # folds. Everything written is already written as UTF-8, deliberately and
    # with a docstring saying why; reading has to hold the same line.
    try:
        with open(path, encoding="utf-8") as description_file:
            text = description_file.read()
    except UnicodeDecodeError as err:
        raise DescriptionError("VD-100", path=path, reason=err.reason) from None

    if len(text.strip()) == 0:
        fail("VD-101", path=path)
    try:
        json_desc = json.loads(text)
    except json.JSONDecodeError as err:
        raise DescriptionError(
            "VD-102", path=path, reason=err.msg, line=err.lineno, column=err.colno
        ) from None
    if type(json_desc) != dict:
        fail("VD-103", path=path, got=type(json_desc).__name__)
    return json_desc


#########################################################
#       Includes
#
#       A description may be built of others. What comes
#       in is not a text substitution but a set of
#       declarations, and the set is walked as a graph:
#       the same description reached by two roads is one
#       description, and a road back to where it started
#       is an error.
#
#       Everything included lands before everything of
#       one's own, in the order the includes are written.
#       So a device that gains a component moves the
#       indices of what follows it, and never the indices
#       of what it already had.
#########################################################

INCLUDE_KEY = "include"

MERGED_DICTS = ["enums", "structs"]
MERGED_LISTS = ["params", "actions"]


def expand_search(patterns):
    """
    A search path is written as a pattern and stands for every directory it
    matches: 'devices/*' is one level down, 'devices' is that one directory,
    'devices/**' is all of them. What shape a tree has is known to whoever runs
    the tool, so the tool holds no rule of its own about it and expands what it
    was given, in the order it was given.
    """
    out = []
    for pattern in patterns:
        matched = [path for path in sorted(glob.glob(pattern, recursive=True)) if os.path.isdir(path)]
        if not matched:
            fail("VD-117", pattern=pattern)
        out += matched
    return out


def find_include(name, here, search):
    """
    The directory of the file that asks comes first, then the search path in
    the order it was given, and the first match wins. A name and not a path:
    where a description lives is the business of whoever builds, not of whoever
    writes the description.
    """
    if type(name) != str:
        fail("VD-113", got=type(name).__name__)
    if os.path.basename(name) != name or name.endswith(".json"):
        fail("VD-113", got=f"'{name}'")

    looked = []
    for directory in [here] + list(search):
        path = os.path.join(directory, f"{name}.json")
        looked.append(f"'{path}'")
        if os.path.isfile(path):
            return path

    fail("VD-114", name=name, looked=", ".join(looked))


SECTION_TYPES = {"enums": (dict, "VD-108"), "structs": (dict, "VD-109"),
                 "params": (list, "VD-110"), "actions": (list, "VD-111")}


def check_sections(json_desc):
    for key, (wanted, code) in SECTION_TYPES.items():
        section = json_desc.get(key)
        if section is not None and type(section) != wanted:
            fail(code, got=type(section).__name__)


class Assembly:
    """
    One description gathered out of many: the declarations of everything
    included, then one's own, and a note of where each node came from.
    """

    def __init__(self):
        self.desc = {key: {} for key in MERGED_DICTS}
        self.desc.update({key: [] for key in MERGED_LISTS})
        self.origins = {key: [] for key in MERGED_LISTS}
        self.declared_in = {}  # name of a type -> description that declared it, for the message
        self.type_origin = {}  # name of a type -> the include it came from, empty for the device
        self.components = []
        self.seen = {}

    def take(self, path, json_desc, origin):
        for key in MERGED_DICTS:
            for name, body in (json_desc.get(key) or {}).items():
                there = self.declared_in.get(name)
                if there is not None and there != name_of(path):
                    fail("VD-116", name=name, here=name_of(path), there=there)
                self.declared_in[name] = name_of(path)
                self.type_origin[name] = origin
                self.desc[key][name] = body

        for key in MERGED_LISTS:
            section = json_desc.get(key) or []
            self.desc[key] += section
            self.origins[key] += [origin] * len(section)


def gather(path, search, into, stack, origin):
    real = os.path.realpath(path)
    if real in stack:
        chain = " -> ".join(name_of(one) for one in stack + [real])
        fail("VD-115", chain=chain)
    if real in into.seen:
        return  # the same description reached by another road
    into.seen[real] = True

    json_desc = read_json(path)
    if "name" in json_desc:
        fail("VD-106")
    check_keys(json_desc, description_keys, "VD-107")
    check_sections(json_desc)

    includes = json_desc.get(INCLUDE_KEY)
    if includes is not None and type(includes) != list:
        fail("VD-112", got=type(includes).__name__)

    for name in includes or []:
        included = find_include(name, os.path.dirname(os.path.abspath(path)), search)
        gather(included, search, into, stack + [real], name_of(included))

    into.take(path, json_desc, origin)
    if origin:
        into.components.append(origin)


def parse_file(path, search=()):
    assembly = Assembly()
    gather(path, expand_search(search), assembly, [], "")
    assembly.origins["types"] = assembly.type_origin
    return parse(assembly.desc, name_of(path), assembly.origins, tuple(assembly.components), assembly.desc)
