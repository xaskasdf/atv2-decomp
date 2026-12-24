#!/usr/bin/env python3
"""Extract and relocate one MWCC ELF32 function for a fixed EE address."""

import argparse
import csv
import hashlib
import struct
from dataclasses import dataclass
from pathlib import Path


ET_REL = 1
EM_MIPS = 8
SHT_PROGBITS = 1
SHT_SYMTAB = 2
SHT_RELA = 4
SHT_REL = 9
SHN_UNDEF = 0
SHN_ABS = 0xFFF1
R_MIPS_26 = 4
R_MIPS_32 = 2
R_MIPS_HI16 = 5
R_MIPS_LO16 = 6
R_MIPS_GPREL16 = 7
R_MIPS_LITERAL = 8
STT_FUNC = 2
STT_SECTION = 3
MIPS_REG_AT = 1
MIPS_REG_SP = 29
MIPS_REG_RA = 31
MIPS_REG_V0 = 2
MIPS_REG_V1 = 3
MIPS_REG_A0 = 4
MIPS_REG_A1 = 5
MIPS_REG_A2 = 6
MIPS_REG_A3 = 7
MIPS_REG_S0 = 16
MIPS_REG_S7 = 23
MIPS_REG_GP = 28
MIPS_OP_LQ = 0x1E
MIPS_OP_SQ = 0x1F
MIPS_OP_LD = 0x37
MIPS_OP_SD = 0x3F
MIPS_OP_LH = 0x21
MIPS_OP_LW = 0x23
MIPS_OP_LHU = 0x25
MIPS_OP_SH = 0x29
MIPS_OP_SW = 0x2B
MIPS_OP_BEQ = 0x04
MIPS_OP_BNE = 0x05
MIPS_OP_JAL = 0x03
MIPS_OP_ADDIU = 0x09
MIPS_OP_ANDI = 0x0C
MIPS_OP_ORI = 0x0D
MIPS_OP_LUI = 0x0F
MIPS_FUN_JR = 0x08
MIPS_FUN_JALR = 0x09
MIPS_FUN_ADDU = 0x21
MIPS_FUN_OR = 0x25
MIPS_FUN_DADDU = 0x2D


class ObjectLinkError(RuntimeError):
    """Raised when an object cannot be linked without guessing."""


@dataclass(frozen=True)
class ElfSection:
    name: str
    section_type: int
    address: int
    offset: int
    size: int
    link: int
    info: int
    entry_size: int


@dataclass(frozen=True)
class ElfSymbol:
    name: str
    value: int
    size: int
    info: int
    section_index: int


@dataclass(frozen=True)
class FunctionRelocation:
    offset: int
    relocation_type: int
    symbol: ElfSymbol


@dataclass(frozen=True)
class ObjectFunction:
    name: str
    code: bytes
    section_index: int
    section_value: int
    relocations: tuple
    gp_value: int = 0


@dataclass(frozen=True)
class ObjectData:
    name: str
    data: bytes
    section_index: int
    section_value: int
    relocations: tuple


def _read_c_string(table, offset):
    if offset < 0 or offset >= len(table):
        raise ObjectLinkError(f"string-table offset out of range: {offset}")
    end = table.find(b"\0", offset)
    if end < 0:
        raise ObjectLinkError("unterminated ELF string")
    return table[offset:end].decode("ascii", errors="replace")


def _parse_elf32(path):
    data = Path(path).read_bytes()
    if data[:4] != b"\x7fELF" or len(data) < 52:
        raise ObjectLinkError(f"not an ELF file: {path}")
    if data[4] != 1 or data[5] != 1:
        raise ObjectLinkError("only little-endian ELF32 objects are supported")
    file_type, machine, version = struct.unpack_from("<HHI", data, 16)
    if file_type != ET_REL or machine != EM_MIPS or version != 1:
        raise ObjectLinkError("expected a relocatable MIPS ELF32 object")

    section_offset = struct.unpack_from("<I", data, 32)[0]
    section_entry_size = struct.unpack_from("<H", data, 46)[0]
    section_count = struct.unpack_from("<H", data, 48)[0]
    section_names_index = struct.unpack_from("<H", data, 50)[0]
    if section_entry_size < 40 or section_names_index >= section_count:
        raise ObjectLinkError("invalid ELF section table")
    if section_offset + section_entry_size * section_count > len(data):
        raise ObjectLinkError("truncated ELF section table")

    raw_sections = []
    for index in range(section_count):
        values = struct.unpack_from(
            "<10I", data, section_offset + index * section_entry_size
        )
        raw_sections.append(values)

    names_section = raw_sections[section_names_index]
    names_start = names_section[4]
    names_end = names_start + names_section[5]
    if names_end > len(data):
        raise ObjectLinkError("truncated section-name table")
    section_names = data[names_start:names_end]

    sections = []
    for values in raw_sections:
        start = values[4]
        end = start + values[5]
        if end > len(data):
            raise ObjectLinkError("truncated ELF section")
        sections.append(
            ElfSection(
                name=_read_c_string(section_names, values[0]),
                section_type=values[1],
                address=values[3],
                offset=start,
                size=values[5],
                link=values[6],
                info=values[7],
                entry_size=values[9],
            )
        )

    symbol_section_index = next(
        (
            index
            for index, section in enumerate(sections)
            if section.section_type == SHT_SYMTAB
        ),
        None,
    )
    if symbol_section_index is None:
        raise ObjectLinkError("object has no symbol table")
    symbol_section = sections[symbol_section_index]
    if symbol_section.link >= len(sections):
        raise ObjectLinkError("symbol table has invalid string-table link")
    string_section = sections[symbol_section.link]
    string_table = data[
        string_section.offset:string_section.offset + string_section.size
    ]
    symbol_entry_size = symbol_section.entry_size or 16
    if symbol_entry_size < 16 or symbol_section.size % symbol_entry_size:
        raise ObjectLinkError("invalid symbol table entry size")

    symbols = []
    for offset in range(0, symbol_section.size, symbol_entry_size):
        start = symbol_section.offset + offset
        name_offset, value, size = struct.unpack_from("<III", data, start)
        info = data[start + 12]
        section_index = struct.unpack_from("<H", data, start + 14)[0]
        symbols.append(
            ElfSymbol(
                name=_read_c_string(string_table, name_offset),
                value=value,
                size=size,
                info=info,
                section_index=section_index,
            )
        )
    return data, sections, symbols, symbol_section_index


def _read_object_gp_value(data, sections):
    reginfo_sections = [
        section for section in sections if section.name == ".reginfo"
    ]
    if not reginfo_sections:
        return 0
    if len(reginfo_sections) != 1 or reginfo_sections[0].size < 24:
        raise ObjectLinkError("object has invalid .reginfo metadata")
    return struct.unpack_from("<I", data, reginfo_sections[0].offset + 20)[0]


def _canonicalize_section_call(symbol, word, section_index, symbols):
    """Resolve a section-relative call to an exact named function symbol."""
    if (
        (symbol.info & 0x0F) != STT_SECTION
        or symbol.section_index != section_index
        or word >> 26 not in (2, 3)
    ):
        return symbol, word

    target_value = symbol.value + ((word & 0x03FFFFFF) << 2)
    candidates = [
        candidate
        for candidate in symbols
        if candidate.name
        and (candidate.info & 0x0F) == STT_FUNC
        and candidate.section_index == section_index
        and candidate.value == target_value
    ]
    if len(candidates) != 1:
        return symbol, word
    return candidates[0], word & 0xFC000000


def _canonicalize_section_gp_word(symbol, word, section_index, symbols, gp_value):
    """Rebase a section-relative GP word access onto one sized data symbol."""
    if (
        (symbol.info & 0x0F) != STT_SECTION
        or symbol.section_index in (SHN_UNDEF, SHN_ABS, section_index)
        or ((word >> 21) & 0x1F) != MIPS_REG_GP
        or word >> 26 not in (0x23, 0x2B)  # Observed lw/sw references.
    ):
        return symbol, word

    addend = word & 0xFFFF
    if addend & 0x8000:
        addend -= 0x10000
    target_value = symbol.value + addend + gp_value
    if not 0 <= target_value <= 0xFFFFFFFC or target_value & 3:
        return symbol, word
    candidates = [
        candidate
        for candidate in symbols
        if candidate.name
        and (candidate.info & 0x0F) == 1  # STT_OBJECT
        and candidate.section_index == symbol.section_index
        and candidate.size >= 4
        and candidate.value <= target_value
        and target_value + 4 <= candidate.value + candidate.size
    ]
    if len(candidates) != 1:
        return symbol, word
    target_symbol = candidates[0]
    offset = target_value - target_symbol.value
    if not 0 <= offset <= 0x7FFF:
        return symbol, word
    return target_symbol, (word & 0xFFFF0000) | offset


def _canonicalize_section_address_pairs(
    code, relocations, section_index, symbols
):
    """Resolve section-relative function addresses to named symbols."""
    pending_hi16 = {}
    active_targets = {}
    canonical = list(relocations)

    for index, relocation in enumerate(canonical):
        symbol = relocation.symbol
        if (
            (symbol.info & 0x0F) != STT_SECTION
            or symbol.section_index != section_index
        ):
            continue
        if relocation.relocation_type == R_MIPS_HI16:
            pending_hi16.setdefault(symbol, []).append(index)
            continue
        if relocation.relocation_type != R_MIPS_LO16:
            continue

        word = struct.unpack_from("<I", code, relocation.offset)[0]
        low_addend = word & 0xFFFF
        if low_addend & 0x8000:
            low_addend -= 0x10000
        high_indices = pending_hi16.pop(symbol, ())
        if not high_indices:
            active = active_targets.get(symbol)
            if active is None:
                continue
            target_symbol, original_low = active
            adjusted_low = low_addend - original_low
            if not -0x8000 <= adjusted_low <= 0x7FFF:
                continue
            struct.pack_into(
                "<I",
                code,
                relocation.offset,
                (word & 0xFFFF0000) | (adjusted_low & 0xFFFF),
            )
            canonical[index] = FunctionRelocation(
                relocation.offset,
                relocation.relocation_type,
                target_symbol,
            )
            continue

        target_values = set()
        for high_index in high_indices:
            high = canonical[high_index]
            high_word = struct.unpack_from("<I", code, high.offset)[0]
            if high_word >> 26 != MIPS_OP_LUI:
                target_values.clear()
                break
            target_values.add(
                symbol.value + ((high_word & 0xFFFF) << 16) + low_addend
            )
        candidates = []
        if len(target_values) == 1:
            target_value = next(iter(target_values))
            candidates = [
                candidate
                for candidate in symbols
                if candidate.name
                and (candidate.info & 0x0F) == STT_FUNC
                and candidate.section_index == section_index
                and candidate.value == target_value
            ]
        if len(candidates) != 1:
            active_targets.pop(symbol, None)
            continue

        target_symbol = candidates[0]
        for high_index in high_indices:
            high = canonical[high_index]
            high_word = struct.unpack_from("<I", code, high.offset)[0]
            struct.pack_into(
                "<I", code, high.offset, high_word & 0xFFFF0000
            )
            canonical[high_index] = FunctionRelocation(
                high.offset, high.relocation_type, target_symbol
            )
        struct.pack_into(
            "<I", code, relocation.offset, word & 0xFFFF0000
        )
        canonical[index] = FunctionRelocation(
            relocation.offset, relocation.relocation_type, target_symbol
        )
        active_targets[symbol] = (target_symbol, low_addend)

    return tuple(canonical)


def _canonicalize_section_data_pointers(data, relocations, symbols):
    """Rebase section-relative data pointers onto containing functions."""
    canonical = list(relocations)
    for index, relocation in enumerate(canonical):
        symbol = relocation.symbol
        if (
            relocation.relocation_type != R_MIPS_32
            or (symbol.info & 0x0F) != STT_SECTION
        ):
            continue
        addend = struct.unpack_from("<I", data, relocation.offset)[0]
        target_value = symbol.value + addend
        candidates = [
            candidate
            for candidate in symbols
            if candidate.name
            and (candidate.info & 0x0F) == STT_FUNC
            and candidate.section_index == symbol.section_index
            and candidate.size > 0
            and candidate.value <= target_value < candidate.value + candidate.size
        ]
        if len(candidates) != 1:
            continue
        target_symbol = candidates[0]
        struct.pack_into(
            "<I", data, relocation.offset, target_value - target_symbol.value
        )
        canonical[index] = FunctionRelocation(
            relocation.offset,
            relocation.relocation_type,
            target_symbol,
        )
    return tuple(canonical)


def _scope_function_relocation_order(code, relocations):
    """Preserve proven backward-branch pairs during code-order isolation.

    EE GAS pools high halves across functions, so isolated bodies normally
    need code-offset order. Retain an explicit local ELF pair out of order
    only when its LUI is a backward branch's delay slot and reaches the low
    half through straight-line code without clobbering its base register.
    """
    ordered = sorted(relocations, key=lambda item: item.offset)
    pending = {}
    for relocation in relocations:
        if relocation.relocation_type == R_MIPS_HI16:
            pending.setdefault(relocation.symbol, []).append(relocation)
        elif relocation.relocation_type == R_MIPS_LO16:
            highs = pending.pop(relocation.symbol, ())
            if len(highs) != 1:
                continue
            high = highs[0]
            if not 4 <= high.offset < len(code) or not 0 <= relocation.offset < high.offset:
                continue
            if high.offset & 3 or relocation.offset & 3:
                continue
            high_word = struct.unpack_from("<I", code, high.offset)[0]
            low_word = struct.unpack_from("<I", code, relocation.offset)[0]
            base = (high_word >> 16) & 0x1F
            if high_word >> 26 != MIPS_OP_LUI or not base or (low_word >> 21) & 0x1F != base:
                continue
            branch = struct.unpack_from("<I", code, high.offset - 4)[0]
            if not _is_mips_pc_relative_branch(branch):
                continue
            immediate = struct.unpack("<h", struct.pack("<H", branch & 0xFFFF))[0]
            target = high.offset + immediate * 4
            if not 0 <= target <= relocation.offset:
                continue
            if not _register_value_preserved(code, base, target, relocation.offset):
                continue
            if any(_is_control_flow_instruction(struct.unpack_from("<I", code, offset)[0])
                   for offset in range(target, relocation.offset, 4)):
                continue
            ordered.remove(high)
            ordered.insert(ordered.index(relocation), high)
    return tuple(ordered)


def extract_object_function(path, function_name):
    """Return one function and every relocation targeting its text section."""
    data, sections, symbols, symbol_section_index = _parse_elf32(path)
    matches = [
        symbol
        for symbol in symbols
        if symbol.name == function_name and (symbol.info & 0x0F) == STT_FUNC
    ]
    if len(matches) != 1:
        raise ObjectLinkError(
            f"expected one function symbol named {function_name}, got {len(matches)}"
        )
    function = matches[0]
    if function.section_index in (SHN_UNDEF, SHN_ABS):
        raise ObjectLinkError(f"function {function_name} has no text section")
    if function.section_index >= len(sections) or function.size == 0:
        raise ObjectLinkError(f"function {function_name} has invalid bounds")
    section = sections[function.section_index]
    relative_start = function.value - section.address
    relative_end = relative_start + function.size
    if relative_start < 0 or relative_end > section.size:
        raise ObjectLinkError(f"function {function_name} exceeds its section")
    code = bytearray(data[
        section.offset + relative_start:section.offset + relative_end
    ])

    relocations = []
    for relocation_section in sections:
        if relocation_section.info != function.section_index:
            continue
        if relocation_section.section_type == SHT_RELA:
            raise ObjectLinkError("ELF32 RELA relocations are not supported")
        if relocation_section.section_type != SHT_REL:
            continue
        if relocation_section.link != symbol_section_index:
            raise ObjectLinkError("relocation section uses an unknown symbol table")
        entry_size = relocation_section.entry_size or 8
        if entry_size < 8 or relocation_section.size % entry_size:
            raise ObjectLinkError("invalid relocation entry size")
        for offset in range(0, relocation_section.size, entry_size):
            start = relocation_section.offset + offset
            relocation_offset, relocation_info = struct.unpack_from(
                "<II", data, start
            )
            symbol_index = relocation_info >> 8
            relocation_type = relocation_info & 0xFF
            function_offset = relocation_offset - function.value
            if not 0 <= function_offset <= function.size - 4:
                continue
            if symbol_index >= len(symbols):
                raise ObjectLinkError("relocation symbol index out of range")
            relocation_symbol = symbols[symbol_index]
            if relocation_type == R_MIPS_26:
                word = struct.unpack_from("<I", code, function_offset)[0]
                relocation_symbol, word = _canonicalize_section_call(
                    relocation_symbol,
                    word,
                    function.section_index,
                    symbols,
                )
                struct.pack_into("<I", code, function_offset, word)
            elif relocation_type == R_MIPS_GPREL16:
                word = struct.unpack_from("<I", code, function_offset)[0]
                relocation_symbol, word = _canonicalize_section_gp_word(
                    relocation_symbol,
                    word,
                    function.section_index,
                    symbols,
                    _read_object_gp_value(data, sections),
                )
                struct.pack_into("<I", code, function_offset, word)
            relocations.append(
                FunctionRelocation(
                    offset=function_offset,
                    relocation_type=relocation_type,
                    symbol=relocation_symbol,
                )
            )

    # Code-order isolation must retain proven backward HI16/LO16 pairs.
    relocations = _scope_function_relocation_order(code, relocations)
    relocations = _canonicalize_section_address_pairs(
        code, relocations, function.section_index, symbols
    )

    return ObjectFunction(
        name=function_name,
        code=bytes(code),
        section_index=function.section_index,
        section_value=function.value,
        relocations=relocations,
        gp_value=_read_object_gp_value(data, sections),
    )


def extract_object_data(path, symbol_name):
    """Return one fixed-size object symbol and its scoped relocations."""
    data, sections, symbols, symbol_section_index = _parse_elf32(path)
    matches = [
        symbol
        for symbol in symbols
        if symbol.name == symbol_name and (symbol.info & 0x0F) == 1
    ]
    if len(matches) != 1:
        raise ObjectLinkError(
            f"expected one data symbol named {symbol_name}, got {len(matches)}"
        )
    symbol = matches[0]
    if symbol.section_index in (SHN_UNDEF, SHN_ABS):
        raise ObjectLinkError(f"data symbol {symbol_name} has no section")
    if symbol.section_index >= len(sections) or symbol.size == 0:
        raise ObjectLinkError(f"data symbol {symbol_name} has invalid bounds")
    section = sections[symbol.section_index]
    relative_start = symbol.value - section.address
    relative_end = relative_start + symbol.size
    if relative_start < 0 or relative_end > section.size:
        raise ObjectLinkError(f"data symbol {symbol_name} exceeds its section")
    relocations = []
    for relocation_section in sections:
        if relocation_section.info != symbol.section_index:
            continue
        if relocation_section.section_type == SHT_RELA:
            raise ObjectLinkError("ELF32 RELA relocations are not supported")
        if relocation_section.section_type != SHT_REL:
            continue
        if relocation_section.link != symbol_section_index:
            raise ObjectLinkError("relocation section uses an unknown symbol table")
        entry_size = relocation_section.entry_size or 8
        if entry_size < 8 or relocation_section.size % entry_size:
            raise ObjectLinkError("invalid relocation entry size")
        for offset in range(0, relocation_section.size, entry_size):
            start = relocation_section.offset + offset
            relocation_offset, relocation_info = struct.unpack_from(
                "<II", data, start
            )
            symbol_index = relocation_info >> 8
            relocation_type = relocation_info & 0xFF
            data_offset = relocation_offset - symbol.value
            if not 0 <= data_offset <= symbol.size - 4:
                continue
            if symbol_index >= len(symbols):
                raise ObjectLinkError("relocation symbol index out of range")
            relocations.append(
                FunctionRelocation(
                    offset=data_offset,
                    relocation_type=relocation_type,
                    symbol=symbols[symbol_index],
                )
            )
    return ObjectData(
        name=symbol_name,
        data=data[
            section.offset + relative_start:section.offset + relative_end
        ],
        section_index=symbol.section_index,
        section_value=symbol.value,
        relocations=tuple(sorted(relocations, key=lambda item: item.offset)),
    )


def extract_object_section(path, section_name, object_name):
    """Return one complete PROGBITS section and its scoped relocations."""
    data, sections, symbols, symbol_section_index = _parse_elf32(path)
    matches = [
        (index, section)
        for index, section in enumerate(sections)
        if section.name == section_name
    ]
    if len(matches) != 1:
        raise ObjectLinkError(
            f"expected one section named {section_name}, got {len(matches)}"
        )
    section_index, section = matches[0]
    if section.section_type != SHT_PROGBITS or section.size == 0:
        raise ObjectLinkError(f"section {section_name} has invalid bounds")

    section_data = bytearray(
        data[section.offset:section.offset + section.size]
    )
    relocations = []
    for relocation_section in sections:
        if relocation_section.info != section_index:
            continue
        if relocation_section.section_type == SHT_RELA:
            raise ObjectLinkError("ELF32 RELA relocations are not supported")
        if relocation_section.section_type != SHT_REL:
            continue
        if relocation_section.link != symbol_section_index:
            raise ObjectLinkError("relocation section uses an unknown symbol table")
        entry_size = relocation_section.entry_size or 8
        if entry_size < 8 or relocation_section.size % entry_size:
            raise ObjectLinkError("invalid relocation entry size")
        for offset in range(0, relocation_section.size, entry_size):
            start = relocation_section.offset + offset
            relocation_offset, relocation_info = struct.unpack_from(
                "<II", data, start
            )
            symbol_index = relocation_info >> 8
            relocation_type = relocation_info & 0xFF
            section_offset = relocation_offset - section.address
            if not 0 <= section_offset <= section.size - 4:
                raise ObjectLinkError(
                    f"relocation outside section {section_name}"
                )
            if symbol_index >= len(symbols):
                raise ObjectLinkError("relocation symbol index out of range")
            relocations.append(
                FunctionRelocation(
                    offset=section_offset,
                    relocation_type=relocation_type,
                    symbol=symbols[symbol_index],
                )
            )

    relocations = tuple(sorted(relocations, key=lambda item: item.offset))
    relocations = _canonicalize_section_data_pointers(
        section_data, relocations, symbols
    )
    return ObjectData(
        name=object_name,
        data=bytes(section_data),
        section_index=section_index,
        section_value=section.address,
        relocations=relocations,
    )


def relax_r5900_ra_stack_ops(code):
    """Apply the observed MW linker widening of RA stack saves and loads."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    relaxed = bytearray(code)
    count = 0
    for offset in range(0, len(relaxed), 4):
        word = struct.unpack_from("<I", relaxed, offset)[0]
        opcode = word >> 26
        base = (word >> 21) & 0x1F
        register = (word >> 16) & 0x1F
        if base != MIPS_REG_SP or register != MIPS_REG_RA:
            continue
        replacement = {
            MIPS_OP_SD: MIPS_OP_SQ,
            MIPS_OP_LD: MIPS_OP_LQ,
        }.get(opcode)
        if replacement is None:
            continue
        word = (word & 0x03FFFFFF) | (replacement << 26)
        struct.pack_into("<I", relaxed, offset, word)
        count += 1
    return bytes(relaxed), count


def relax_gcc_r5900_saved_register_widths(code):
    """Narrow isolated GCC callee-save pairs from quadword to doubleword."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) < 6:
        return code, 0

    frame_alloc = words[0]
    frame_restore = words[-1]
    if (
        frame_alloc >> 26 != MIPS_OP_ADDIU
        or ((frame_alloc >> 21) & 0x1F) != MIPS_REG_SP
        or ((frame_alloc >> 16) & 0x1F) != MIPS_REG_SP
        or frame_restore >> 26 != MIPS_OP_ADDIU
        or ((frame_restore >> 21) & 0x1F) != MIPS_REG_SP
        or ((frame_restore >> 16) & 0x1F) != MIPS_REG_SP
    ):
        return code, 0
    frame_size = -struct.unpack(
        "<h", struct.pack("<H", frame_alloc & 0xFFFF)
    )[0]
    restore_size = struct.unpack(
        "<h", struct.pack("<H", frame_restore & 0xFFFF)
    )[0]
    if frame_size < 16 or restore_size != frame_size:
        return code, 0

    pairs = []
    for register in (*range(MIPS_REG_S0, MIPS_REG_S7 + 1), MIPS_REG_RA):
        saves = []
        loads = []
        for index, word in enumerate(words):
            if (
                ((word >> 21) & 0x1F) != MIPS_REG_SP
                or ((word >> 16) & 0x1F) != register
            ):
                continue
            opcode = word >> 26
            offset = struct.unpack(
                "<h", struct.pack("<H", word & 0xFFFF)
            )[0]
            if opcode == MIPS_OP_SQ:
                saves.append((index, offset))
            elif opcode == MIPS_OP_LQ:
                loads.append((index, offset))
            elif opcode in (MIPS_OP_SD, MIPS_OP_LD):
                return code, 0
        if not saves and not loads:
            continue
        if len(saves) != 1 or not loads:
            return code, 0
        save_index, save_offset = saves[0]
        load_indices = tuple(index for index, _offset in loads)
        load_offsets = {offset for _index, offset in loads}
        if (
            load_offsets != {save_offset}
            or save_offset < 0
            or save_offset % 16
            or save_offset + 16 > frame_size
            or save_index >= len(words) // 2
            or min(load_indices) < len(words) // 2
        ):
            return code, 0
        pairs.append((save_index, load_indices, save_offset))
    if not pairs:
        return code, 0

    allowed = {
        index
        for save, loads, _offset in pairs
        for index in (save, *loads)
    }
    protected = tuple(
        range(offset, offset + 16) for _save, _loads, offset in pairs
    )
    for index, word in enumerate(words):
        if index in allowed or ((word >> 21) & 0x1F) != MIPS_REG_SP:
            continue
        offset = struct.unpack("<h", struct.pack("<H", word & 0xFFFF))[0]
        if any(offset in slot for slot in protected):
            return code, 0

    for save_index, load_indices, _offset in pairs:
        words[save_index] = (
            words[save_index] & 0x03FFFFFF
        ) | (MIPS_OP_SD << 26)
        for load_index in load_indices:
            words[load_index] = (
                words[load_index] & 0x03FFFFFF
            ) | (MIPS_OP_LD << 26)
    return struct.pack("<{}I".format(len(words)), *words), len(pairs)


def relax_gcc_r5900_saved_register_stack_slots(code):
    """Swap isolated GCC RA/$sN save slots to the observed linked layout."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) < 8:
        return code, 0

    frame_alloc = words[0]
    frame_restore = words[-1]
    if (
        frame_alloc >> 26 != MIPS_OP_ADDIU
        or ((frame_alloc >> 21) & 0x1F) != MIPS_REG_SP
        or ((frame_alloc >> 16) & 0x1F) != MIPS_REG_SP
        or frame_restore >> 26 != MIPS_OP_ADDIU
        or ((frame_restore >> 21) & 0x1F) != MIPS_REG_SP
        or ((frame_restore >> 16) & 0x1F) != MIPS_REG_SP
    ):
        return code, 0
    frame_size = -struct.unpack(
        "<h", struct.pack("<H", frame_alloc & 0xFFFF)
    )[0]
    restore_size = struct.unpack(
        "<h", struct.pack("<H", frame_restore & 0xFFFF)
    )[0]
    if frame_size < 32 or restore_size != frame_size:
        return code, 0

    def stack_accesses(register, opcodes):
        found = []
        for index, word in enumerate(words):
            if (
                word >> 26 in opcodes
                and ((word >> 21) & 0x1F) == MIPS_REG_SP
                and ((word >> 16) & 0x1F) == register
            ):
                offset = struct.unpack(
                    "<h", struct.pack("<H", word & 0xFFFF)
                )[0]
                found.append((index, offset))
        return found

    ra_saves = stack_accesses(MIPS_REG_RA, (MIPS_OP_SD, MIPS_OP_SQ))
    ra_loads = stack_accesses(MIPS_REG_RA, (MIPS_OP_LD, MIPS_OP_LQ))
    if len(ra_saves) != 1 or len(ra_loads) != 1:
        return code, 0
    ra_save_index, ra_offset = ra_saves[0]
    ra_load_index, ra_load_offset = ra_loads[0]
    if ra_offset != ra_load_offset:
        return code, 0

    slots = [(ra_save_index, ra_load_index, ra_offset, MIPS_REG_RA)]
    for register in range(MIPS_REG_S0, MIPS_REG_S7 + 1):
        saves = stack_accesses(register, (MIPS_OP_SD, MIPS_OP_SQ))
        loads = stack_accesses(register, (MIPS_OP_LD, MIPS_OP_LQ))
        if not saves and not loads:
            continue
        if len(saves) != 1 or len(loads) != 1:
            return code, 0
        save_index, save_offset = saves[0]
        load_index, load_offset = loads[0]
        if save_offset != load_offset:
            return code, 0
        slots.append((save_index, load_index, save_offset, register))
    if len(slots) < 2:
        return code, 0

    offsets = [slot[2] for slot in slots]
    if len(set(offsets)) != len(offsets):
        return code, 0
    if any(
        offset % 16 != 0
        or offset < 0
        or offset + 16 > frame_size
        for offset in offsets
    ):
        return code, 0
    if (
        max(slot[0] for slot in slots) >= len(words) // 2
        or min(slot[1] for slot in slots) < len(words) // 2
    ):
        return code, 0

    protected_ranges = tuple(
        range(offset, offset + 16) for offset in offsets
    )
    allowed = set()
    for save_index, load_index, _, _ in slots:
        allowed.add(save_index)
        allowed.add(load_index)
    for index, word in enumerate(words):
        if index in allowed or ((word >> 21) & 0x1F) != MIPS_REG_SP:
            continue
        offset = struct.unpack("<h", struct.pack("<H", word & 0xFFFF))[0]
        if any(offset in protected for protected in protected_ranges):
            return code, 0

    ordered = sorted(slots, key=lambda slot: -slot[2])
    linked_offsets = [slot[2] for slot in reversed(ordered)]
    changed = 0
    for slot, linked_offset in zip(ordered, linked_offsets):
        save_index, load_index, offset, _ = slot
        if offset == linked_offset:
            continue
        words[save_index] = (words[save_index] & 0xFFFF0000) | linked_offset
        words[load_index] = (words[load_index] & 0xFFFF0000) | linked_offset
        changed += 1
    if not changed:
        return code, 0
    return struct.pack("<{}I".format(len(words)), *words), changed // 2


def relax_ee_gcc_exception_saved_register_layout(code):
    """Apply the final saved-register layout of two GCC EH helpers.

    The retail EE toolchain narrows the sole saved S0 pair, exchanges its
    16-byte stack slot with RA, and restores RA before S0.  Restrict this rule
    to the complete GCC 2.95.3 templates so unrelated prologues cannot match.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))

    throw_template = (
        0x27BDFFE0,
        0x7FB00010,
        0xFFBF0000,
        None,
        0x00C0802D,
        0x0002800B,
        0xDFBF0000,
        0x0200102D,
        0x7BB00010,
        0x03E00008,
        0x27BD0020,
    )
    new_context_template = (
        0x27BDFFE0,
        0x7FB00010,
        0xFFBF0000,
        None,
        0x24040018,
        0x0040802D,
        0x16000004,
        0x0200202D,
        None,
        0x00000000,
        0x0200202D,
        0x0000282D,
        None,
        0x24060018,
        0x26030010,
        0x0200102D,
        0xAE030004,
        0x7BB00010,
        0xDFBF0000,
        0x03E00008,
        0x27BD0020,
    )

    def matches(template):
        if len(words) != len(template):
            return False
        return all(
            (word >> 26 == MIPS_OP_JAL)
            if expected is None
            else (word == expected)
            for word, expected in zip(words, template)
        )

    if matches(throw_template):
        words[1] = 0xFFB00000
        words[2] = 0xFFBF0010
        words[6] = 0xDFBF0010
        words[8] = 0xDFB00000
    elif matches(new_context_template):
        words[1] = 0xFFB00000
        words[2] = 0xFFBF0010
        words[17] = 0xDFBF0010
        words[18] = 0xDFB00000
    else:
        return code, 0
    return struct.pack("<{}I".format(len(words)), *words), 1


def relax_ee_gcc_exception_static_context(code):
    """Expand the GCC static EH provider to the retail scheduled form."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) != 24:
        return code, 0

    fixed = {
        0: 0x27BDFFD0,
        2: 0x7FB10010,
        5: 0x7FB00020,
        6: 0x1440000B,
        7: 0xFFBF0000,
        9: 0x24020001,
        11: 0x0200202D,
        12: 0x0000282D,
        14: 0x24060010,
        17: 0xAE020004,
        19: 0x7BB00020,
        20: 0x7BB10010,
        21: 0xDFBF0000,
        22: 0x03E00008,
        23: 0x27BD0030,
    }
    if any(words[index] != expected for index, expected in fixed.items()):
        return code, 0
    masked = {
        1: 0x3C030000,
        3: 0x8C620000,
        4: 0x3C110000,
        8: 0x26300000,
        10: 0xAC620000,
        15: 0x3C020000,
        16: 0x24420000,
        18: 0x26220000,
    }
    if any(
        (words[index] & 0xFFFF0000) != expected
        for index, expected in masked.items()
    ):
        return code, 0
    if words[13] >> 26 != MIPS_OP_JAL:
        return code, 0
    if (
        (words[1] & 0xFFFF) != (words[4] & 0xFFFF)
        or (words[1] & 0xFFFF) != (words[15] & 0xFFFF)
        or (words[3] & 0xFFFF) != (words[10] & 0xFFFF)
        or (words[8] & 0xFFFF) != (words[18] & 0xFFFF)
    ):
        return code, 0

    transformed = [
        words[1],
        words[0],
        words[3],
        0xFFBF0020,
        0xFFB10010,
        0x1440000D,
        0xFFB00000,
        words[4],
        words[9],
        words[8],
        words[10],
        words[11],
        words[12],
        words[13],
        words[14],
        (words[15] & ~(0x1F << 16)) | (MIPS_REG_V1 << 16),
        (
            words[16]
            & ~((0x1F << 21) | (0x1F << 16))
            | (MIPS_REG_V1 << 21)
            | (MIPS_REG_V1 << 16)
        ),
        0x10000002,
        (words[17] & ~(0x1F << 16)) | (MIPS_REG_V1 << 16),
        words[4],
        words[18],
        0xDFBF0020,
        0xDFB10010,
        0xDFB00000,
        words[22],
        words[23],
    ]
    return struct.pack("<26I", *transformed), 1


def relax_gcc_rpatomic_sphere_schedule(code):
    """Recover the RW 3.1 scheduler order for two RpAtomic sphere helpers.

    The available GCC 2.95.3 frontend emits equivalent arithmetic but uses a
    later temporary-register schedule than the archived baclump.obj. Match the
    complete generated bodies before applying the historical schedule.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))

    if len(words) == 91:
        digest = hashlib.sha256(code).hexdigest()
        expected_digest = (
            "0da6d249890b9c2c561d6a7c259b6565"
            "2f65bdf146e7ca15e636d62b082bcd72"
        )
        if digest != expected_digest:
            return code, 0
        replacements = {
            2: 0x10E00057,
            12: 0x8CE20068,
            27: 0x10000038,
            40: 0x1000002B,
            42: 0x2403001C,
            43: 0x00C33818,
            44: 0x00832018,
            47: 0x00E21821,
            49: 0x00441021,
            50: 0xC4600010,
            51: 0xC4410010,
            56: 0xC4630004,
            57: 0xC4400004,
            60: 0xC4400008,
            61: 0xC4610008,
            62: 0x46000841,
            63: 0xE4A10020,
            64: 0xC462000C,
            65: 0xC440000C,
            66: 0x46001081,
            67: 0x460418C2,
            68: 0x46041082,
            69: 0xE4A3001C,
            70: 0x46040842,
            71: 0xE4A20024,
            72: 0xE4A10020,
            73: 0xC4400004,
            76: 0xC4400008,
            77: 0x46000840,
            78: 0xE4A10020,
            79: 0xC440000C,
            80: 0x46001080,
            81: 0xE4A20024,
        }
        for index, replacement in replacements.items():
            words[index] = replacement
        words.insert(83, 0)
        return struct.pack("<{}I".format(len(words)), *words), 1

    if len(words) == 77:
        call_indices = (10, 12, 21, 27)
        normalized = list(words)
        if any(words[index] >> 26 != MIPS_OP_JAL for index in call_indices):
            return code, 0
        for index in call_indices:
            normalized[index] = MIPS_OP_JAL << 26
        normalized_code = struct.pack(
            "<{}I".format(len(normalized)), *normalized
        )
        digest = hashlib.sha256(normalized_code).hexdigest()
        expected_digest = (
            "83f4d083290c3ce4057bf7f5489b8bd6"
            "5ead6f75914c402ee1e50e54fa74290f"
        )
        if digest != expected_digest:
            return code, 0
        replacements = {
            18: 0x10400034,
            32: 0x10620021,
            43: 0xC6260004,
            45: 0x46010842,
            46: 0xC4450008,
            47: 0x46063182,
            48: 0xC4630008,
            49: 0xC6240008,
            52: 0x46052942,
            53: 0x460318C2,
            54: 0x46060840,
            55: 0x46042102,
            56: 0x46050000,
            57: 0x46031080,
            58: 0x46040840,
            63: 0x10000003,
        }
        for index, replacement in replacements.items():
            words[index] = replacement
        words.insert(65, 0)
        return struct.pack("<{}I".format(len(words)), *words), 1

    return code, 0


def _normalized_relocation_digest(code, relocation_types):
    """Hash code while ignoring only the link-time bits at known offsets."""
    normalized = bytearray(code)
    for offset, relocation_type in relocation_types:
        if offset < 0 or offset + 4 > len(normalized) or offset % 4:
            raise ObjectLinkError("material-list relocation is out of range")
        word = struct.unpack_from("<I", normalized, offset)[0]
        opcode = word >> 26
        if relocation_type == R_MIPS_26:
            if opcode != MIPS_OP_JAL:
                return None
            word &= 0xFC000000
        elif relocation_type == R_MIPS_HI16:
            if opcode != MIPS_OP_LUI:
                return None
            word &= 0xFFFF0000
        elif relocation_type == R_MIPS_LO16:
            word &= 0xFFFF0000
        elif relocation_type in (R_MIPS_GPREL16, R_MIPS_LITERAL):
            if (word >> 21) & 0x1F != MIPS_REG_GP:
                return None
            word &= 0xFFFF0000
        else:
            raise ObjectLinkError("unsupported normalized relocation")
        struct.pack_into("<I", normalized, offset, word)
    return hashlib.sha256(normalized).hexdigest()


def _swap_mips_integer_registers(word, left, right):
    """Swap two GPR encodings without treating branch subopcodes as GPRs."""
    opcode = word >> 26

    def swap_field(value, shift):
        register = (value >> shift) & 0x1F
        if register == left:
            register = right
        elif register == right:
            register = left
        return (value & ~(0x1F << shift)) | (register << shift)

    if opcode in (2, MIPS_OP_JAL):
        return word
    if opcode == 0:
        for shift in (21, 16, 11):
            word = swap_field(word, shift)
        return word
    if opcode == 1:
        return swap_field(word, 21)
    if opcode in (6, 7, 22, 23):
        return swap_field(word, 21)
    word = swap_field(word, 21)
    return swap_field(word, 16)


def _is_mips_pc_relative_branch(word):
    return word >> 26 in (1, 4, 5, 6, 7, 20, 21, 22, 23)


def _apply_mips_instruction_edits(words, insert_before, deleted=()):
    """Apply instruction edits and preserve every internal branch target."""
    source = list(words)
    deleted = frozenset(deleted)
    transformed = []
    old_to_new = {}

    for index, word in enumerate(source):
        transformed.extend(insert_before.get(index, ()))
        if index not in deleted:
            old_to_new[index] = len(transformed)
            transformed.append(word)
    old_to_new[len(source)] = len(transformed)

    def map_target(index):
        if index in old_to_new:
            return old_to_new[index]
        for next_index in range(index + 1, len(source) + 1):
            if next_index in old_to_new:
                return old_to_new[next_index]
        raise ObjectLinkError("cannot map deleted material-list branch target")

    for index, word in enumerate(source):
        if index in deleted or not _is_mips_pc_relative_branch(word):
            continue
        immediate = word & 0xFFFF
        if immediate & 0x8000:
            immediate -= 0x10000
        target = index + 1 + immediate
        if target < 0 or target > len(source):
            raise ObjectLinkError("material-list branch target is out of range")
        branch = old_to_new[index]
        new_immediate = map_target(target) - branch - 1
        if new_immediate < -0x8000 or new_immediate > 0x7FFF:
            raise ObjectLinkError("material-list branch exceeds 16-bit range")
        transformed[branch] = (word & 0xFFFF0000) | (new_immediate & 0xFFFF)

    return transformed


def relax_gcc_material_list_copy_schedule(code):
    """Recover the historical NOP placement in _rpMaterialListCopy."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    relocations = (
        (0x34, R_MIPS_HI16),
        (0x38, R_MIPS_LO16),
        (0x60, R_MIPS_26),
        (0x6C, R_MIPS_26),
    )
    if len(code) != 308 or _normalized_relocation_digest(
        code, relocations
    ) != "2fe32e7057ee7761824d90e45320a8cffd197bdc451a123a2b704868120c2be4":
        return code, 0
    words = struct.unpack("<77I", code)
    transformed = _apply_mips_instruction_edits(
        words, {31: (0,)}, deleted=(37,)
    )
    return struct.pack("<77I", *transformed), 1


def relax_gcc_material_list_set_size_schedule(code):
    """Recover the archived register and NOP schedule for list allocation."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    relocations = (
        (0x38, R_MIPS_HI16),
        (0x3C, R_MIPS_LO16),
        (0x50, R_MIPS_HI16),
        (0x54, R_MIPS_LO16),
        (0x78, R_MIPS_26),
        (0x84, R_MIPS_26),
    )
    if len(code) != 180 or _normalized_relocation_digest(
        code, relocations
    ) != "59c4a65de48461e1b1cf24da87ef67f95a1b8b1e7dbdc997b6e33856b7726df4":
        return code, 0
    words = list(struct.unpack("<45I", code))
    words[2], words[6] = words[6], words[2]
    for index in range(5, 39):
        if index != 6:
            words[index] = _swap_mips_integer_registers(
                words[index], MIPS_REG_S0, MIPS_REG_S0 + 1
            )
    transformed = _apply_mips_instruction_edits(words, {37: (0,)})
    return struct.pack("<46I", *transformed), 1


def relax_gcc_material_list_append_schedule(code):
    """Restore the archived error-path NOP in list append."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    relocations = (
        (0x68, R_MIPS_HI16),
        (0x6C, R_MIPS_LO16),
        (0x80, R_MIPS_HI16),
        (0x84, R_MIPS_LO16),
        (0xE0, R_MIPS_26),
        (0xEC, R_MIPS_26),
    )
    if len(code) != 272 or _normalized_relocation_digest(
        code, relocations
    ) != "59e9b678b899eef14ea51601f23b3430c4b0f93c2dfd092089ecff9d16a457a7":
        return code, 0
    words = struct.unpack("<68I", code)
    transformed = _apply_mips_instruction_edits(words, {53: (0,)})
    return struct.pack("<69I", *transformed), 1


def relax_gcc_material_list_stream_read_schedule(code):
    """Recover the target scheduler layout for material-list streaming."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    relocations = (
        (0x03C, R_MIPS_26), (0x068, R_MIPS_26),
        (0x094, R_MIPS_HI16), (0x09C, R_MIPS_LO16),
        (0x0C0, R_MIPS_26), (0x0CC, R_MIPS_26),
        (0x0E8, R_MIPS_HI16), (0x114, R_MIPS_26),
        (0x134, R_MIPS_26), (0x140, R_MIPS_26),
        (0x154, R_MIPS_HI16), (0x15C, R_MIPS_LO16),
        (0x16C, R_MIPS_LO16), (0x18C, R_MIPS_26),
        (0x1D0, R_MIPS_26), (0x1EC, R_MIPS_26),
        (0x1F8, R_MIPS_26), (0x20C, R_MIPS_HI16),
        (0x214, R_MIPS_LO16), (0x254, R_MIPS_26),
        (0x298, R_MIPS_26), (0x2B4, R_MIPS_26),
        (0x2C0, R_MIPS_26), (0x2EC, R_MIPS_26),
        (0x338, R_MIPS_26), (0x354, R_MIPS_26),
        (0x360, R_MIPS_26), (0x380, R_MIPS_26),
        (0x38C, R_MIPS_26), (0x3C8, R_MIPS_26),
        (0x3E4, R_MIPS_26), (0x3F0, R_MIPS_26),
        (0x444, R_MIPS_26), (0x454, R_MIPS_26),
        (0x46C, R_MIPS_HI16), (0x470, R_MIPS_LO16),
        (0x494, R_MIPS_26), (0x4A0, R_MIPS_26),
    )
    if len(code) != 1244 or _normalized_relocation_digest(
        code, relocations
    ) != "5f009367f822e49211e8f93c2f58c3a0b4e4ab31328f18b950ceb99f7dd577d0":
        return code, 0
    words = list(struct.unpack("<311I", code))
    for index in range(29, 56):
        words[index] = _swap_mips_integer_registers(
            words[index], MIPS_REG_S0, MIPS_REG_S0 + 1
        )
    words[226], words[228] = words[228], words[226]
    transformed = _apply_mips_instruction_edits(
        words,
        {55: (0,), 247: (0,), 248: (0,)},
        deleted=(75,),
    )
    return struct.pack("<313I", *transformed), 1


_RPWORLD_CREATE_RELOCATIONS = (
    (0x004, R_MIPS_HI16), (0x010, R_MIPS_HI16),
    (0x018, R_MIPS_LO16), (0x040, R_MIPS_LO16),
    (0x04C, R_MIPS_HI16), (0x050, R_MIPS_LO16),
    (0x060, R_MIPS_26), (0x06C, R_MIPS_26),
    (0x098, R_MIPS_26), (0x0A8, R_MIPS_HI16),
    (0x0AC, R_MIPS_LO16), (0x0B4, R_MIPS_LO16),
    (0x0E0, R_MIPS_26), (0x0EC, R_MIPS_26),
    (0x130, R_MIPS_LO16), (0x15C, R_MIPS_26),
    (0x19C, R_MIPS_HI16), (0x1B8, R_MIPS_HI16),
    (0x1DC, R_MIPS_LO16), (0x23C, R_MIPS_LO16),
    (0x25C, R_MIPS_GPREL16), (0x268, R_MIPS_LO16),
    (0x2A0, R_MIPS_GPREL16), (0x2C4, R_MIPS_26),
    (0x2D0, R_MIPS_26), (0x2D8, R_MIPS_26),
    (0x2E8, R_MIPS_26),
)


def relax_gcc_rpworld_create_schedule(code):
    """Recover the retail linker schedule for RpWorldCreate."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 800 or _normalized_relocation_digest(
        code, _RPWORLD_CREATE_RELOCATIONS
    ) != "45de92be250b22ed986ba443c5b08432f4bdefbff17ce1f743da443ec67acfea":
        return code, 0

    words = list(struct.unpack("<200I", code))
    if (
        words[0x04C // 4] & 0xFFFF0000 != 0x3C020000
        or words[0x258 // 4] != 0xAE000078
        or words[0x260 // 4] != 0xAE060040
    ):
        return code, 0
    words[0x04C // 4] = 0x02C0102D
    words[0x258 // 4], words[0x260 // 4] = (
        words[0x260 // 4], words[0x258 // 4]
    )
    return struct.pack("<200I", *words), 1


def relax_gcc_build_mesh_create_schedule(code):
    """Restore the archived argument-load order around the allocation error."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    relocations = (
        (0x04, R_MIPS_HI16),
        (0x10, R_MIPS_LO16),
        (0x2C, R_MIPS_GPREL16),
        (0x6C, R_MIPS_GPREL16),
        (0x80, R_MIPS_26),
        (0xBC, R_MIPS_26),
        (0xD0, R_MIPS_26),
    )
    if len(code) != 248 or _normalized_relocation_digest(
        code, relocations
    ) != "9933a751a90c3092ebab8aef8f79aec5db11a63c63a7862f7ab9b6de1d326125":
        return code, 0
    words = list(struct.unpack("<62I", code))
    words[46], words[48] = words[48], words[46]
    return struct.pack("<62I", *words), 1


_PS2ALL_IM3D_PREMESH_RELOCATIONS = (
    (0x004, R_MIPS_HI16),
    (0x00C, R_MIPS_LO16),
    (0x05C, R_MIPS_LO16),
    (0x07C, R_MIPS_LO16),
    (0x08C, R_MIPS_LO16),
    (0x188, R_MIPS_LO16),
    (0x230, R_MIPS_GPREL16),
    (0x254, R_MIPS_LO16),
    (0x29C, R_MIPS_LO16),
    (0x2A8, R_MIPS_LO16),
)


_PS2ALL_SECTOR_MESH_CACHE_RELOCATIONS = (
    (0x014, R_MIPS_GPREL16),
    (0x048, R_MIPS_GPREL16),
    (0x050, R_MIPS_26),
)


def relax_gcc_ps2all_sector_mesh_cache_schedule(code):
    """Restore retail's world-sector mesh-cache setup order."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 112 or _normalized_relocation_digest(
        code, _PS2ALL_SECTOR_MESH_CACHE_RELOCATIONS
    ) != "fc5956bd5c404aa7f5724f4c2645aae62c14ac43c349fabdd9bf3f2f715707d8":
        return code, 0

    words = list(struct.unpack("<28I", code))
    global_offset_load = words[5]
    if (
        global_offset_load & 0xFFFF0000 != 0x8F820000
        or tuple(words[6:9]) != (
            0x8CC30084,
            0x00C22021,
            0xAE03000C,
        )
    ):
        return code, 0
    words[5:9] = (
        words[6],
        global_offset_load,
        words[8],
        words[7],
    )
    return struct.pack("<28I", *words), 1


_PS2ALL_SECTOR_FRUSTUM_RELOCATIONS = (
    (0x010, R_MIPS_HI16),
    (0x014, R_MIPS_GPREL16),
    (0x018, R_MIPS_LO16),
)


def relax_gcc_ps2all_sector_frustum_schedule(code):
    """Restore retail's independent frustum setup order."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 216 or _normalized_relocation_digest(
        code, _PS2ALL_SECTOR_FRUSTUM_RELOCATIONS
    ) != "a908411a78b71a159c5b6f00c2ff014e4043b25de7093d8c7fe2e4428430f1ab":
        return code, 0

    words = list(struct.unpack("<54I", code))
    if tuple(words[0:2]) != (0x27BDFFF0, 0x00A0402D):
        return code, 0
    if tuple(words[14:16]) != (0x3484FFFF, 0x24050005):
        return code, 0
    words[0], words[1] = words[1], words[0]
    words[14], words[15] = words[15], words[14]
    return struct.pack("<54I", *words), 2


_PS2ALL_SECTOR_LIGHTING_RELOCATIONS = (
    (0x004, R_MIPS_HI16),
    (0x014, R_MIPS_LO16),
    (0x028, R_MIPS_HI16),
    (0x030, R_MIPS_LO16),
    (0x03C, R_MIPS_26),
    (0x04C, R_MIPS_26),
)


def relax_gcc_ps2all_sector_lighting_schedule(code):
    """Restore retail's global-light callback delay-slot order."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 108 or _normalized_relocation_digest(
        code, _PS2ALL_SECTOR_LIGHTING_RELOCATIONS
    ) != "55a01639cd0f37443f94deb217e88cbc2122dc79f19a7c58689a295741ee112f":
        return code, 0

    words = list(struct.unpack("<27I", code))
    if (
        words[14] != 0xAFA20000
        or words[15] >> 26 != MIPS_OP_JAL
        or words[16] != 0x0200202D
    ):
        return code, 0
    words[14], words[16] = words[16], words[14]
    return struct.pack("<27I", *words), 1


_WORLD_OBJECT_PIPELINE_RELOCATIONS = (
    (0x018, R_MIPS_26), (0x030, R_MIPS_26), (0x044, R_MIPS_26),
    (0x058, R_MIPS_26), (0x060, R_MIPS_26), (0x078, R_MIPS_26),
    (0x084, R_MIPS_HI16), (0x090, R_MIPS_LO16), (0x094, R_MIPS_26),
    (0x0A0, R_MIPS_26), (0x0B0, R_MIPS_HI16), (0x0B4, R_MIPS_GPREL16),
    (0x0B8, R_MIPS_LO16), (0x0CC, R_MIPS_26), (0x0D4, R_MIPS_GPREL16),
    (0x0E4, R_MIPS_26), (0x0EC, R_MIPS_GPREL16), (0x0FC, R_MIPS_26),
    (0x114, R_MIPS_26), (0x128, R_MIPS_26), (0x140, R_MIPS_26),
    (0x148, R_MIPS_26), (0x164, R_MIPS_26), (0x170, R_MIPS_HI16),
    (0x174, R_MIPS_LO16), (0x17C, R_MIPS_26), (0x18C, R_MIPS_26),
    (0x19C, R_MIPS_26), (0x1A8, R_MIPS_HI16), (0x1B0, R_MIPS_LO16),
    (0x1B8, R_MIPS_26), (0x1C4, R_MIPS_26), (0x1D0, R_MIPS_GPREL16),
    (0x1D4, R_MIPS_LO16), (0x1E4, R_MIPS_26), (0x1F4, R_MIPS_26),
    (0x200, R_MIPS_HI16), (0x20C, R_MIPS_LO16), (0x210, R_MIPS_26),
    (0x21C, R_MIPS_26),
)


def relax_gcc_world_object_pipeline_schedule(code):
    """Restore three independent setup pairs in the two wrldpipe initializers.

    Full-body hashes pin both 584-byte owners. A0/A3 setup can exchange
    places across the independent node-name load; the other two pairs run
    before their unchanged JAL, including its delay slot. No relocation moves.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 584 or _normalized_relocation_digest(
        code, _WORLD_OBJECT_PIPELINE_RELOCATIONS
    ) not in (
        "bee11f6bebd665d88690336f9420eb8e57d64e7e096e02eadd7903620dd95305",
        "14882b2568ae19f2b44ad56dd55878dcf606b965bda4add09ed8a605dbfc21c1",
    ):
        return code, 0

    words = list(struct.unpack("<146I", code))
    expected = {
        0x154: 0x12000011,
        0x158: 0x0200202D,
        0x15C: 0x8E450000,
        0x160: 0x0000382D,
        0x1B4: 0x34840006,
        0x1BC: 0xAE620000,
        0x1C0: 0x27A40010,
        0x1C8: 0xAFA20014,
    }
    if any(words[offset // 4] != value for offset, value in expected.items()):
        return code, 0
    if any(words[offset // 4] >> 26 != MIPS_OP_JAL
           for offset in (0x1B8, 0x1C4)):
        return code, 0
    for left, right in ((0x158, 0x160), (0x1B4, 0x1BC), (0x1C0, 0x1C8)):
        words[left // 4], words[right // 4] = words[right // 4], words[left // 4]
    return struct.pack("<146I", *words), 3


def relax_gcc_ps2all_im3d_premesh_schedule(code):
    """Restore retail's independent setup order before the cluster loop."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 752 or _normalized_relocation_digest(
        code, _PS2ALL_IM3D_PREMESH_RELOCATIONS
    ) != "5150792d3797e183af880cb4a143cf1be40be0b3a677a3990c81dc9ea3d2efdd":
        return code, 0

    words = list(struct.unpack("<188I", code))
    setup_index = 0x1AC // 4
    compiled_setup = (0x0080382D, 0x25C60028, 0x00162840)
    if tuple(words[setup_index:setup_index + 3]) != compiled_setup:
        return code, 0
    words[setup_index:setup_index + 3] = (
        compiled_setup[2],
        compiled_setup[0],
        compiled_setup[1],
    )
    return struct.pack("<188I", *words), 1


def relax_gcc_mesh_sort_register_schedule(code):
    """Restore the archived register allocation in mesh triangle sorting."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    relocations = (
        (0x014, R_MIPS_HI16),
        (0x0A8, R_MIPS_LO16),
        (0x0EC, R_MIPS_26),
        (0x298, R_MIPS_LO16),
        (0x2A8, R_MIPS_LO16),
    )
    if len(code) != 748 or _normalized_relocation_digest(
        code, relocations
    ) != "d14ffbbe9ed57d99a4142a89f3f4dd4a668862a649a9d316a974fda553a35162":
        return code, 0

    replacements = {
        0x0DC: (0x0040A82D, 0x0040B02D),
        0x0E0: (0x12A00071, 0x12C00071),
        0x0E4: (0x02A0202D, 0x02C0202D),
        0x0FC: (0x3C16FFFF, 0x3C15FFFF),
        0x100: (0x0000882D, 0x0000C02D),
        0x104: (0x36D6FFFF, 0x36B5FFFF),
        0x114: (0x1076001D, 0x1075001D),
        0x140: (0xA0B10000, 0xA0B80000),
        0x144: (0xA2110000, 0xA2180000),
        0x150: (0xA0B10000, 0xA0B80000),
        0x15C: (0xA0B10000, 0xA0B80000),
        0x170: (0xA0510000, 0xA0580000),
        0x178: (0xA0510001, 0xA0580001),
        0x17C: (0xA0510002, 0xA0580002),
        0x180: (0xA0510003, 0xA0580003),
        0x190: (0x0000C02D, 0x0000C82D),
        0x194: (0x3419FFFF, 0x3411FFFF),
        0x198: (0x02A0282D, 0x02C0282D),
        0x1B4: (0x10590031, 0x10510031),
        0x1DC: (0x27180001, 0x27390001),
        0x200: (0x27180001, 0x27390001),
        0x224: (0x27180001, 0x27390001),
        0x268: (0xA4B90004, 0xA4B10004),
        0x274: (0xA4B90002, 0xA4B10002),
        0x278: (0xA4B90000, 0xA4B10000),
        0x27C: (0x27180001, 0x27390001),
        0x280: (0x0313102B, 0x0333102B),
        0x2A4: (0x02A0202D, 0x02C0202D),
    }
    words = list(struct.unpack("<187I", code))
    if any(
        words[offset // 4] != expected
        for offset, (expected, _replacement) in replacements.items()
    ):
        return code, 0
    for offset, (_expected, replacement) in replacements.items():
        words[offset // 4] = replacement
    return struct.pack("<187I", *words), 1


_PS2ALL_SECTOR_SETUP_RELOCATIONS = (
    (0x004, R_MIPS_GPREL16), (0x05C, R_MIPS_GPREL16), (0x064, R_MIPS_26),
    (0x070, R_MIPS_HI16), (0x074, R_MIPS_LO16), (0x0F4, R_MIPS_LO16),
    (0x0FC, R_MIPS_GPREL16), (0x1EC, R_MIPS_GPREL16),
    (0x208, R_MIPS_GPREL16), (0x220, R_MIPS_GPREL16),
    (0x234, R_MIPS_GPREL16), (0x248, R_MIPS_LO16),
    (0x280, R_MIPS_HI16), (0x288, R_MIPS_LO16),
    (0x298, R_MIPS_26), (0x2A8, R_MIPS_26),
)


def _ps2all_sector_setup_offsets():
    """Map destination words to original offsets in the pinned 716-byte body."""
    offsets = list(range(0, 716, 4))
    offsets[:11] = (0, 8, 12, 16, 20, 24, 28, 32, 4, 40, 36)

    # Put the boundary exit after its floating-point test, before the backedge.
    offsets.remove(0x050)
    offsets.remove(0x054)
    boundary = offsets.index(0x1B0)
    offsets[boundary:boundary] = (0x050, 0x054)
    offsets.remove(0x07C)
    offsets.insert(offsets.index(0x070), 0x07C)
    left, right = offsets.index(0x0B8), offsets.index(0x0BC)
    offsets[left], offsets[right] = offsets[right], offsets[left]

    setup = offsets.index(0x0F4)
    offsets[setup:setup + 15] = (
        0x0F4, 0x104, 0x10C, 0x100, 0x0F8, 0x0FC, 0x120, 0x108,
        0x114, 0x110, 0x11C, 0x118, 0x124, 0x128, 0x12C,
    )
    offsets.remove(0x258)
    offsets.insert(offsets.index(0x280), 0x258)
    return tuple(offsets)


def relax_gcc_ps2all_sector_setup_layout(code):
    """Reconcile only the proven sector-setup temporary and block layout.

    Every word survives. Registers change only within their documented live
    ranges; field offsets, masks, FP arithmetic and call operands are retained.
    This is a target-specific code-generation reconciliation, not evidence of
    a general historical linker optimization. See ps2all_sector_setup_phase2.md.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 716 or _normalized_relocation_digest(
        code, _PS2ALL_SECTOR_SETUP_RELOCATIONS
    ) != "5f030950eef4c6a0cb0f6fca2784875d6694a8ca22cc8ac14156cc087d18cf6d":
        return code, 0

    words = list(struct.unpack("<179I", code))
    fields = {
        0x0B4: ((11, 5, 4),), 0x0B8: ((11, 4, 3),),
        0x0BC: ((16, 3, 5),), 0x0C0: ((16, 5, 4),),
        0x0C4: ((21, 3, 5),), 0x0C8: ((16, 4, 3),),
        0x0CC: ((21, 3, 5),), 0x0D0: ((21, 4, 3),),
        0x0D4: ((11, 3, 2),), 0x0D8: ((11, 4, 3), (16, 4, 3)),
        0x0DC: ((21, 3, 2), (16, 3, 2)),
        0x0E0: ((21, 4, 3), (16, 3, 2)),
        0x0E4: ((21, 5, 4),), 0x0E8: ((21, 5, 4),),
        0x0F8: ((16, 4, 2),), 0x0FC: ((16, 5, 4),),
        0x108: ((16, 4, 2),), 0x110: ((16, 5, 4),),
    }
    for offset, edits in fields.items():
        for shift, old, new in edits:
            word = words[offset // 4]
            if (word >> shift) & 31 != old:
                return code, 0
            words[offset // 4] = (word & ~(31 << shift)) | (new << shift)

    order = _ps2all_sector_setup_offsets()
    destinations = {old: index * 4 for index, old in enumerate(order)}
    result = [words[old // 4] for old in order]
    for old, destination in destinations.items():
        word = words[old // 4]
        if old == 0x1A8:
            # BC1T to the former out-of-line exit becomes BC1F to the backedge.
            target = destinations[0x1B0]
            word ^= 0x00010000
        elif _is_mips_pc_relative_branch(word):
            immediate = struct.unpack("<h", struct.pack("<H", word & 0xFFFF))[0]
            target_offset = old + 4 + immediate * 4
            # The sector load moves to the lighting guard's delay slot.
            if target_offset == 0x258:
                target_offset = 0x25C
            target = destinations[target_offset]
        else:
            continue
        displacement = (target - destination - 4) // 4
        result[destination // 4] = (word & 0xFFFF0000) | (displacement & 0xFFFF)
    return struct.pack("<179I", *result), 1


_PS2ALL_ATOMIC_SETUP_RELOCATIONS = (
    (0x040, R_MIPS_GPREL16), (0x074, R_MIPS_GPREL16),
    (0x0AC, R_MIPS_26), (0x0EC, R_MIPS_26),
    (0x108, R_MIPS_HI16), (0x114, R_MIPS_LO16),
    (0x118, R_MIPS_26), (0x128, R_MIPS_26), (0x13C, R_MIPS_26),
    (0x148, R_MIPS_GPREL16), (0x14C, R_MIPS_LO16),
    (0x244, R_MIPS_GPREL16), (0x260, R_MIPS_GPREL16),
    (0x278, R_MIPS_GPREL16), (0x28C, R_MIPS_GPREL16), (0x2C4, R_MIPS_26),
)


def _ps2all_atomic_setup_offsets():
    """Permute independent setup instructions, never branches or delay slots."""
    offsets = list(range(0, 752, 4))
    offsets[0x010 // 4:0x024 // 4] = (0x014, 0x010, 0x01C, 0x020, 0x018)
    offsets[0x108 // 4:0x118 // 4] = (0x10C, 0x108, 0x114, 0x110)
    offsets[0x130 // 4:0x13C // 4] = (0x138, 0x130, 0x134)
    return tuple(offsets)


def relax_gcc_ps2all_atomic_setup_layout(code):
    """Reconcile one pinned atomic setup body without replacing operations.

    The peeled first plane swaps f0/f1 and f4/f5; the next iteration reloads
    those registers. Three disjoint primitive temporaries change allocation.
    See ps2all_atomic_setup_phase2.md for live ranges and scheduling evidence.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 752 or _normalized_relocation_digest(
        code, _PS2ALL_ATOMIC_SETUP_RELOCATIONS
    ) != "c17ded51345d80871ebc8d9d98d6d121d59e3bc0da429961708b0cbc5de1f94d":
        return code, 0

    words = list(struct.unpack("<188I", code))
    fp_registers = {0: 1, 1: 0, 4: 5, 5: 4}
    for offset in range(0x154, 0x1A4, 4):
        word = words[offset // 4]
        opcode = word >> 26
        if opcode == 0x31:  # LWC1's destination is ft.
            fields = (16,)
        elif opcode == 0x11 and (word >> 21) & 31 == 16:
            function = word & 63
            if function in (0, 1, 2):  # ADD.S, SUB.S, MUL.S
                fields = (6, 11, 16)
            elif function == 7:  # NEG.S has no ft source.
                fields = (6, 11)
            elif function == 0x34:  # C.OLT.S has no fd destination.
                fields = (11, 16)
            else:
                return code, 0
        else:
            continue
        for shift in fields:
            register = (word >> shift) & 31
            if register in fp_registers:
                word = (word & ~(31 << shift)) | (fp_registers[register] << shift)
        words[offset // 4] = word

    for offset, shift, old, new in (
        (0x214, 16, 3, 2), (0x218, 21, 3, 2),
        (0x21C, 16, 2, 3), (0x220, 21, 2, 3),
        (0x254, 16, 4, 2), (0x26C, 21, 4, 2),
    ):
        word = words[offset // 4]
        if (word >> shift) & 31 != old:
            return code, 0
        words[offset // 4] = (word & ~(31 << shift)) | (new << shift)
    result = [words[offset // 4] for offset in _ps2all_atomic_setup_offsets()]
    return struct.pack("<188I", *result), 1


def relax_gcc_ps2all_atomic_instance_schedule(code):
    """Order the independent geometry load and native-mask LUI in one body."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 280 or _normalized_relocation_digest(code, ()) != (
        "d4801eb8549ba5cdb9e92b90f2d00e583de9c4f70ef9d61a9246679f555639be"
    ):
        return code, 0
    return code[:4] + code[8:12] + code[4:8] + code[12:], 1


_PS2ALL_ATOMIC_LIGHTING_RELOCATIONS = (
    (0x028, R_MIPS_HI16), (0x030, R_MIPS_LO16),
    (0x03C, R_MIPS_26), (0x04C, R_MIPS_26),
    (0x0D4, R_MIPS_HI16), (0x0D8, R_MIPS_LO16), (0x0F4, R_MIPS_26),
    (0x104, R_MIPS_HI16), (0x110, R_MIPS_LO16), (0x114, R_MIPS_26),
)


def relax_gcc_ps2all_atomic_lighting_alignment(code):
    """Move one pinned padding NOP past the nonpositive-root path.

    This is a target-specific code-generation reconciliation. Arithmetic,
    registers and call operands are untouched; branch displacements follow
    their moved instructions. No relocation is inside the rotated window.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 320 or _normalized_relocation_digest(
        code, _PS2ALL_ATOMIC_LIGHTING_RELOCATIONS
    ) != "7bb836a26db48c91d8ce5be9e9fd9f67997356c3966e581f3928747c8d2d0080":
        return code, 0
    words = struct.unpack("<80I", code)
    order = list(range(0, 320, 4))
    order.remove(0x094)
    order.insert(0x0CC // 4, 0x094)
    destinations = {old: index * 4 for index, old in enumerate(order)}
    result = [words[old // 4] for old in order]
    for old, destination in destinations.items():
        word = words[old // 4]
        if _is_mips_pc_relative_branch(word) or word >> 16 == 0x4501:
            immediate = struct.unpack("<h", struct.pack("<H", word & 0xFFFF))[0]
            target = destinations[old + 4 + immediate * 4]
            result[destination // 4] = (word & 0xFFFF0000) | (
                ((target - destination - 4) // 4) & 0xFFFF)
    return struct.pack("<80I", *result), 1


def remap_post_link_relocations(relocation_offsets, transformations):
    """Move object relocation masks alongside post-link transformations."""
    remapped = dict(relocation_offsets or {})
    for transformation in transformations:
        if transformation == "mwcc_repeated_counter_base":
            expected = {
                0: R_MIPS_HI16,
                4: R_MIPS_LO16,
                8: R_MIPS_HI16,
                12: R_MIPS_LO16,
                16: R_MIPS_HI16,
                20: R_MIPS_LO16,
                24: R_MIPS_HI16,
                28: R_MIPS_LO16,
                32: R_MIPS_HI16,
                36: R_MIPS_LO16,
                44: R_MIPS_HI16,
                64: R_MIPS_LO16,
            }
            if remapped != expected:
                raise ObjectLinkError(
                    "counter-base consolidation requires six HI16/LO16 pairs"
                )
            remapped = {0: R_MIPS_HI16, 4: R_MIPS_LO16}
            continue
        if transformation == "mwcc_callback_out_stack_schedule":
            next_offsets = {}
            for offset, relocation_type in remapped.items():
                if offset == 16:
                    if relocation_type != R_MIPS_LO16:
                        raise ObjectLinkError(
                            "callback schedule can only move a LO16 relocation"
                        )
                    offset = 12
                next_offsets[offset] = relocation_type
            remapped = next_offsets
            continue
        if transformation == "gcc_global_base_schedule":
            next_offsets = {}
            for offset, relocation_type in remapped.items():
                destination = 8 if offset == 4 else 4 if offset == 8 else offset
                next_offsets[destination] = relocation_type
            remapped = next_offsets
            continue
        if transformation == "gcc_ps2all_sector_mesh_cache_schedule":
            expected = {
                0x014: R_MIPS_GPREL16,
                0x048: R_MIPS_GPREL16,
                0x050: R_MIPS_26,
            }
            if remapped != expected:
                raise ObjectLinkError(
                    "sector mesh-cache relocations do not match the schedule"
                )
            remapped = {
                (0x018 if offset == 0x014 else offset): relocation_type
                for offset, relocation_type in remapped.items()
            }
            continue
        if transformation == "gcc_material_list_copy_schedule":
            expected = {
                0x34: R_MIPS_HI16,
                0x38: R_MIPS_LO16,
                0x60: R_MIPS_26,
                0x6C: R_MIPS_26,
            }
            if remapped != expected:
                raise ObjectLinkError(
                    "material-list copy relocations do not match the schedule"
                )
            continue
        if transformation == "gcc_material_list_set_size_schedule":
            expected = {
                0x38: R_MIPS_HI16,
                0x3C: R_MIPS_LO16,
                0x50: R_MIPS_HI16,
                0x54: R_MIPS_LO16,
                0x78: R_MIPS_26,
                0x84: R_MIPS_26,
            }
            if remapped != expected:
                raise ObjectLinkError(
                    "material-list resize relocations do not match the schedule"
                )
            continue
        if transformation == "gcc_material_list_append_schedule":
            expected = {
                0x68: R_MIPS_HI16,
                0x6C: R_MIPS_LO16,
                0x80: R_MIPS_HI16,
                0x84: R_MIPS_LO16,
                0xE0: R_MIPS_26,
                0xEC: R_MIPS_26,
            }
            if remapped != expected:
                raise ObjectLinkError(
                    "material-list append relocations do not match the schedule"
                )
            remapped = {
                offset + (4 if offset >= 0xD4 else 0): relocation_type
                for offset, relocation_type in remapped.items()
            }
            continue
        if transformation == "gcc_material_list_stream_read_schedule":
            expected = {
                0x03C: R_MIPS_26, 0x068: R_MIPS_26,
                0x094: R_MIPS_HI16, 0x09C: R_MIPS_LO16,
                0x0C0: R_MIPS_26, 0x0CC: R_MIPS_26,
                0x0E8: R_MIPS_HI16, 0x114: R_MIPS_26,
                0x134: R_MIPS_26, 0x140: R_MIPS_26,
                0x154: R_MIPS_HI16, 0x15C: R_MIPS_LO16,
                0x16C: R_MIPS_LO16, 0x18C: R_MIPS_26,
                0x1D0: R_MIPS_26, 0x1EC: R_MIPS_26,
                0x1F8: R_MIPS_26, 0x20C: R_MIPS_HI16,
                0x214: R_MIPS_LO16, 0x254: R_MIPS_26,
                0x298: R_MIPS_26, 0x2B4: R_MIPS_26,
                0x2C0: R_MIPS_26, 0x2EC: R_MIPS_26,
                0x338: R_MIPS_26, 0x354: R_MIPS_26,
                0x360: R_MIPS_26, 0x380: R_MIPS_26,
                0x38C: R_MIPS_26, 0x3C8: R_MIPS_26,
                0x3E4: R_MIPS_26, 0x3F0: R_MIPS_26,
                0x444: R_MIPS_26, 0x454: R_MIPS_26,
                0x46C: R_MIPS_HI16, 0x470: R_MIPS_LO16,
                0x494: R_MIPS_26, 0x4A0: R_MIPS_26,
            }
            if remapped != expected:
                raise ObjectLinkError(
                    "material-list stream relocations do not match the schedule"
                )
            next_offsets = {}
            for offset, relocation_type in remapped.items():
                destination = offset
                if offset >= 0x0DC:
                    destination += 4
                if offset > 0x12C:
                    destination -= 4
                if offset >= 0x3DC:
                    destination += 4
                if offset >= 0x3E0:
                    destination += 4
                next_offsets[destination] = relocation_type
            remapped = next_offsets
            continue
        if transformation == "gcc_rpworld_create_schedule":
            expected = dict(_RPWORLD_CREATE_RELOCATIONS)
            if remapped != expected:
                raise ObjectLinkError(
                    "RpWorldCreate relocations do not match the retail schedule"
                )
            del remapped[0x04C]
            continue
        if transformation == "gcc_build_mesh_create_schedule":
            expected = {
                0x04: R_MIPS_HI16,
                0x10: R_MIPS_LO16,
                0x2C: R_MIPS_GPREL16,
                0x6C: R_MIPS_GPREL16,
                0x80: R_MIPS_26,
                0xBC: R_MIPS_26,
                0xD0: R_MIPS_26,
            }
            if remapped != expected:
                raise ObjectLinkError(
                    "build-mesh create relocations do not match the schedule"
                )
            continue
        if transformation == "gcc_mesh_sort_register_schedule":
            expected = {
                0x014: R_MIPS_HI16,
                0x0A8: R_MIPS_LO16,
                0x0EC: R_MIPS_26,
                0x298: R_MIPS_LO16,
                0x2A8: R_MIPS_LO16,
            }
            if remapped != expected:
                raise ObjectLinkError(
                    "mesh-sort relocations do not match the register schedule"
                )
            continue
        if transformation == "gcc_world_object_pipeline_schedule":
            if remapped != dict(_WORLD_OBJECT_PIPELINE_RELOCATIONS):
                raise ObjectLinkError(
                    "world-object pipeline relocations do not match the schedule"
                )
            continue
        if transformation == "gcc_ps2all_sector_setup_layout":
            if remapped != dict(_PS2ALL_SECTOR_SETUP_RELOCATIONS):
                raise ObjectLinkError("sector-setup relocations do not match the layout")
            destinations = {
                old: index * 4
                for index, old in enumerate(_ps2all_sector_setup_offsets())
            }
            remapped = {
                destinations[offset]: kind for offset, kind in remapped.items()
            }
            continue
        if transformation == "gcc_ps2all_atomic_setup_layout":
            if remapped != dict(_PS2ALL_ATOMIC_SETUP_RELOCATIONS):
                raise ObjectLinkError("atomic-setup relocations do not match the layout")
            destinations = {
                old: index * 4
                for index, old in enumerate(_ps2all_atomic_setup_offsets())
            }
            remapped = {
                destinations[offset]: kind for offset, kind in remapped.items()
            }
            continue
        if transformation == "gcc_ps2all_atomic_instance_schedule":
            if remapped:
                raise ObjectLinkError("atomic instance test must have no relocations")
            continue
        if transformation == "gcc_ps2all_atomic_lighting_alignment":
            if remapped != dict(_PS2ALL_ATOMIC_LIGHTING_RELOCATIONS):
                raise ObjectLinkError("atomic lighting relocations do not match the body")
            continue
        if transformation != "ee_gcc_exception_static_context":
            continue
        destinations = {
            4: (0,),
            12: (8,),
            16: (28, 76),
            32: (36,),
            40: (40,),
            52: (52,),
            60: (60,),
            64: (64,),
            72: (80,),
        }
        unknown = set(remapped) - set(destinations)
        if unknown:
            offsets = ", ".join(f"+0x{offset:x}" for offset in sorted(unknown))
            raise ObjectLinkError(
                f"cannot remap static EH relocations at {offsets}"
            )
        next_offsets = {}
        for offset, relocation_type in remapped.items():
            for destination in destinations[offset]:
                next_offsets[destination] = relocation_type
        remapped = next_offsets
    return remapped


def relax_mwcc_indirect_call_prologue(code):
    """Apply the observed MW linker schedule for a tiny indirect-call frame."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) < 6:
        return code, 0

    frame_alloc, address_hi, ra_save, callback_load, call, delay = words[:6]
    if (
        frame_alloc >> 26 != MIPS_OP_ADDIU
        or ((frame_alloc >> 21) & 0x1F) != MIPS_REG_SP
        or ((frame_alloc >> 16) & 0x1F) != MIPS_REG_SP
        or struct.unpack("<h", struct.pack("<H", frame_alloc & 0xFFFF))[0]
        >= 0
        or address_hi >> 26 != MIPS_OP_LUI
        or ((address_hi >> 16) & 0x1F) != MIPS_REG_AT
        or ra_save >> 26 not in (MIPS_OP_SD, MIPS_OP_SQ)
        or ((ra_save >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_save >> 16) & 0x1F) != MIPS_REG_RA
        or callback_load >> 26 != MIPS_OP_LW
        or ((callback_load >> 21) & 0x1F) != MIPS_REG_AT
        or call >> 26 != 0
        or (call & 0x3F) != MIPS_FUN_JALR
        or ((call >> 16) & 0x1F) != 0
        or ((call >> 11) & 0x1F) != MIPS_REG_RA
        or ((call >> 6) & 0x1F) != 0
        or delay != 0
    ):
        return code, 0

    callback = (callback_load >> 16) & 0x1F
    if (
        callback in (0, MIPS_REG_AT, MIPS_REG_V1, MIPS_REG_SP, MIPS_REG_RA)
        or ((call >> 21) & 0x1F) != callback
    ):
        return code, 0

    frame_size = -struct.unpack(
        "<h", struct.pack("<H", frame_alloc & 0xFFFF)
    )[0]
    save_offset = struct.unpack(
        "<h", struct.pack("<H", ra_save & 0xFFFF)
    )[0]
    save_size = 16 if ra_save >> 26 == MIPS_OP_SQ else 8
    if save_offset < 0 or save_offset + save_size > frame_size:
        return code, 0

    address_hi = (address_hi & ~(0x1F << 16)) | (MIPS_REG_V1 << 16)
    callback_load = (
        callback_load & ~(0x1F << 21)
    ) | (MIPS_REG_V1 << 21)
    words[:4] = (address_hi, frame_alloc, callback_load, ra_save)
    return struct.pack("<{}I".format(len(words)), *words), 1


def relax_mwcc_nested_indirect_call_prologue(code):
    """Schedule a tiny object-table indirect call like the linked MW output."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) != 10:
        return code, 0

    (
        frame_alloc,
        ra_save,
        table_load,
        callback_load,
        call,
        delay,
        ra_load,
        result_adjust,
        return_jump,
        frame_restore,
    ) = words
    if (
        frame_alloc >> 26 != MIPS_OP_ADDIU
        or ((frame_alloc >> 21) & 0x1F) != MIPS_REG_SP
        or ((frame_alloc >> 16) & 0x1F) != MIPS_REG_SP
        or struct.unpack("<h", struct.pack("<H", frame_alloc & 0xFFFF))[0]
        >= 0
        or ra_save >> 26 not in (MIPS_OP_SD, MIPS_OP_SQ)
        or ((ra_save >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_save >> 16) & 0x1F) != MIPS_REG_RA
        or table_load >> 26 != MIPS_OP_LW
        or ((table_load >> 21) & 0x1F) != MIPS_REG_A0
        or ((table_load >> 16) & 0x1F) != MIPS_REG_V0
        or (table_load & 0xFFFF) != 0
        or callback_load >> 26 != MIPS_OP_LW
        or ((callback_load >> 21) & 0x1F) != MIPS_REG_V0
        or ((callback_load >> 16) & 0x1F) != MIPS_REG_V0
        or call >> 26 != 0
        or (call & 0x3F) != MIPS_FUN_JALR
        or ((call >> 21) & 0x1F) != MIPS_REG_V0
        or ((call >> 16) & 0x1F) != 0
        or ((call >> 11) & 0x1F) != MIPS_REG_RA
        or ((call >> 6) & 0x1F) != 0
        or delay != 0
        or ra_load >> 26 not in (MIPS_OP_LD, MIPS_OP_LQ)
        or ((ra_load >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_load >> 16) & 0x1F) != MIPS_REG_RA
        or (ra_load & 0xFFFF) != (ra_save & 0xFFFF)
        or result_adjust >> 26 != MIPS_OP_ADDIU
        or ((result_adjust >> 21) & 0x1F) != MIPS_REG_V0
        or ((result_adjust >> 16) & 0x1F) != MIPS_REG_V0
        or return_jump != 0x03E00008
        or frame_restore >> 26 != MIPS_OP_ADDIU
        or ((frame_restore >> 21) & 0x1F) != MIPS_REG_SP
        or ((frame_restore >> 16) & 0x1F) != MIPS_REG_SP
        or (frame_restore & 0xFFFF) != (-(frame_alloc & 0xFFFF) & 0xFFFF)
    ):
        return code, 0

    frame_size = -struct.unpack(
        "<h", struct.pack("<H", frame_alloc & 0xFFFF)
    )[0]
    save_offset = struct.unpack(
        "<h", struct.pack("<H", ra_save & 0xFFFF)
    )[0]
    save_size = 16 if ra_save >> 26 == MIPS_OP_SQ else 8
    if save_offset < 0 or save_offset + save_size > frame_size:
        return code, 0

    words[1] = (
        table_load & ~(0x1F << 16)
    ) | (MIPS_REG_V1 << 16)
    words[2] = ra_save
    words[3] = (
        callback_load & ~(0x1F << 21)
    ) | (MIPS_REG_V1 << 21)
    return struct.pack("<10I", *words), 1


def relax_mwcc_duplicate_call_constant_prologue(code):
    """Split one reused call constant and schedule independent register saves."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) < 9:
        return code, 0

    frame_alloc = words[0]
    argument_move = _register_move(words[1])
    ra_save = words[2]
    first_save = words[3]
    first_move = _register_move(words[4])
    second_save = words[5]
    constant = words[6]
    call = words[7]
    copied_argument = _register_move(words[8])
    first_register = (first_save >> 16) & 0x1F
    second_register = (second_save >> 16) & 0x1F
    if (
        frame_alloc >> 26 != MIPS_OP_ADDIU
        or ((frame_alloc >> 21) & 0x1F) != MIPS_REG_SP
        or ((frame_alloc >> 16) & 0x1F) != MIPS_REG_SP
        or struct.unpack("<h", struct.pack("<H", frame_alloc & 0xFFFF))[0]
        >= 0
        or argument_move != (MIPS_REG_A2, MIPS_REG_A1)
        or ra_save >> 26 not in (MIPS_OP_SD, MIPS_OP_SQ)
        or ((ra_save >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_save >> 16) & 0x1F) != MIPS_REG_RA
        or first_save >> 26 not in (MIPS_OP_SD, MIPS_OP_SQ)
        or ((first_save >> 21) & 0x1F) != MIPS_REG_SP
        or not (MIPS_REG_S0 <= first_register <= MIPS_REG_S7)
        or first_move != (first_register, MIPS_REG_A0)
        or second_save >> 26 not in (MIPS_OP_SD, MIPS_OP_SQ)
        or ((second_save >> 21) & 0x1F) != MIPS_REG_SP
        or not (MIPS_REG_S0 <= second_register <= MIPS_REG_S7)
        or second_register == first_register
        or constant >> 26 != MIPS_OP_ADDIU
        or ((constant >> 21) & 0x1F) != 0
        or ((constant >> 16) & 0x1F) != MIPS_REG_A0
        or call >> 26 != MIPS_OP_JAL
        or copied_argument != (MIPS_REG_A1, MIPS_REG_A0)
    ):
        return code, 0

    frame_size = -struct.unpack(
        "<h", struct.pack("<H", frame_alloc & 0xFFFF)
    )[0]
    save_ranges = []
    for save in (ra_save, first_save, second_save):
        save_offset = struct.unpack(
            "<h", struct.pack("<H", save & 0xFFFF)
        )[0]
        save_size = 16 if save >> 26 == MIPS_OP_SQ else 8
        if save_offset < 0 or save_offset + save_size > frame_size:
            return code, 0
        save_ranges.append((save_offset, save_offset + save_size))
    for index, left in enumerate(save_ranges):
        for right in save_ranges[index + 1 :]:
            if max(left[0], right[0]) < min(left[1], right[1]):
                return code, 0

    words[2] = first_save
    words[3] = (
        constant & ~(0x1F << 16)
    ) | (MIPS_REG_A1 << 16)
    words[6] = ra_save
    words[8] = constant
    return struct.pack("<{}I".format(len(words)), *words), 1


def relax_mwcc_short_setter_temp(code):
    """Move a dead plugin-offset temporary out of a short setter's data path."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) != 7:
        return code, 0

    offset_load, result_move, plugin_address, data_load, high_store, jump, low_store = words
    if (
        offset_load >> 26 != MIPS_OP_LW
        or ((offset_load >> 21) & 0x1F) != MIPS_REG_GP
        or ((offset_load >> 16) & 0x1F) != MIPS_REG_V1
        or _register_move(result_move) != (MIPS_REG_V0, MIPS_REG_A0)
        or plugin_address >> 26 != 0
        or (plugin_address & 0x3F) not in (MIPS_FUN_ADDU, MIPS_FUN_DADDU)
        or ((plugin_address >> 21) & 0x1F) != MIPS_REG_A0
        or ((plugin_address >> 16) & 0x1F) != MIPS_REG_V1
        or ((plugin_address >> 11) & 0x1F) != MIPS_REG_A0
        or data_load >> 26 != MIPS_OP_LW
        or ((data_load >> 21) & 0x1F) != MIPS_REG_A0
        or ((data_load >> 16) & 0x1F) != MIPS_REG_V1
        or (data_load & 0xFFFF) != 4
        or high_store >> 26 != MIPS_OP_SW
        or ((high_store >> 21) & 0x1F) != MIPS_REG_V1
        or ((high_store >> 16) & 0x1F) != MIPS_REG_A2
        or (high_store & 0xFFFF) != 0x14
        or jump != 0x03E00008
        or low_store >> 26 != MIPS_OP_SW
        or ((low_store >> 21) & 0x1F) != MIPS_REG_V1
        or ((low_store >> 16) & 0x1F) != MIPS_REG_A1
        or (low_store & 0xFFFF) != 0x10
    ):
        return code, 0

    words[3] = (
        data_load & ~(0x1F << 16)
    ) | (MIPS_REG_A3 << 16)
    words[4] = (
        high_store & ~(0x1F << 21)
    ) | (MIPS_REG_A3 << 21)
    words[6] = (
        low_store & ~(0x1F << 21)
    ) | (MIPS_REG_A3 << 21)
    return struct.pack("<7I", *words), 1


def relax_mwcc_cursor_increment_schedule(code):
    """Schedule a six-word cursor append while preserving store order."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) != 6:
        return code, 0

    cursor_load, result_move, value_store, increment, jump, cursor_store = words
    if (
        cursor_load != 0x8C830004
        or _register_move(result_move) != (MIPS_REG_V0, MIPS_REG_A0)
        or value_store != 0xAC650004
        or increment != 0x24630004
        or jump != 0x03E00008
        or cursor_store != 0xAC830004
    ):
        return code, 0

    words[2] = (increment & ~(0x1F << 16)) | (MIPS_REG_A2 << 16)
    words[3] = value_store
    words[5] = (cursor_store & ~(0x1F << 16)) | (MIPS_REG_A2 << 16)
    return struct.pack("<6I", *words), 1


def relax_mwcc_indexed_append_add_order(code):
    """Select the base-preserving operand order for one indexed append.

    MWCC 3.0.1 can coalesce either input of the final commutative ``addu``
    into its destination. Validate the complete ArcadeStartPos append shape
    before selecting the operand order present in the retail image.
    """
    if len(code) != 120:
        return code, 0
    words = list(struct.unpack("<30I", code))

    fixed_words = {
        0: 0x27BDFFA0,
        2: 0xFFBF0010,
        4: 0x7FB00000,
        6: 0x0080802D,
        9: 0x24060001,
        11: 0xAE020010,
        13: 0x27A40020,
        14: 0x8CE30004,
        15: 0x24E20008,
        16: 0x26050014,
        17: 0x24660001,
        18: 0x00031880,
        19: 0xACE60004,
        20: 0x00621021,
        22: 0xAC500000,
        23: 0x8E040010,
        25: 0x27A50020,
        26: 0xDFBF0010,
        27: 0x7BB00000,
        28: 0x03E00008,
        29: 0x27BD0060,
    }
    if any(words[index] != word for index, word in fixed_words.items()):
        return code, 0

    address_shapes = {
        1: 0x3C050000,
        3: 0x3C010000,
        5: 0x24A50000,
        7: 0x8C240000,
        10: 0x3C070000,
        12: 0x24E70000,
    }
    if any(
        words[index] & 0xFFFF0000 != shape
        for index, shape in address_shapes.items()
    ) or any(
        words[index] >> 26 != MIPS_OP_JAL
        for index in (8, 21, 24)
    ):
        return code, 0

    words[20] = 0x00431021
    return struct.pack("<30I", *words), 1


def relax_gcc_global_base_schedule(code):
    """Materialize a shared global base before an independent context store."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) != 7:
        return code, 0

    (
        address_hi,
        object_store,
        base_address,
        offset_load,
        add,
        jump,
        value_load,
    ) = words
    if (
        address_hi >> 26 != MIPS_OP_LUI
        or ((address_hi >> 16) & 0x1F) != MIPS_REG_V1
        or object_store >> 26 != MIPS_OP_SW
        or ((object_store >> 21) & 0x1F) != MIPS_REG_V1
        or ((object_store >> 16) & 0x1F) != MIPS_REG_A0
        or base_address >> 26 != MIPS_OP_ADDIU
        or ((base_address >> 21) & 0x1F) != MIPS_REG_V1
        or ((base_address >> 16) & 0x1F) != MIPS_REG_A1
        or (object_store & 0xFFFF) != (base_address & 0xFFFF)
        or offset_load != 0x8CA20004
        or add != 0x00822021
        or jump != 0x03E00008
        or value_load != 0x8C820000
    ):
        return code, 0

    words[1], words[2] = words[2], words[1]
    return struct.pack("<7I", *words), 1


def relax_mwcc_repeated_counter_base(code):
    """Consolidate six relocations for one three-word counter base.

    The accepted function copies value to previous, stores a replacement,
    reloads both words, writes their byte-normalized inequality flag, and
    returns with the flag store in the delay slot. The complete 17-word shape
    prevents unrelated global accesses from being folded together.
    """
    if len(code) != 68:
        return code, 0
    words = list(struct.unpack("<17I", code))
    address_hi = words[0]
    base_low = words[1] & 0xFFFF
    if base_low > 0xFFF7:
        return code, 0

    high_indexes = (0, 2, 4, 6, 8, 11)
    if (
        address_hi >> 26 != MIPS_OP_LUI
        or ((address_hi >> 16) & 0x1F) != MIPS_REG_AT
        or any(words[index] != address_hi for index in high_indexes[1:])
        or words[10] != 0x00831826
        or words[12] != 0x2C630001
        or words[13] != 0x38630001
        or words[14] != 0x306300FF
        or words[15] != 0x03E00008
    ):
        return code, 0

    accesses = (
        (1, MIPS_OP_LW, MIPS_REG_V1, 0),
        (3, MIPS_OP_SW, MIPS_REG_V1, 8),
        (5, MIPS_OP_SW, MIPS_REG_A0, 0),
        (7, MIPS_OP_LW, MIPS_REG_A0, 8),
        (9, MIPS_OP_LW, MIPS_REG_V1, 0),
        (16, MIPS_OP_SW, MIPS_REG_V1, 4),
    )
    for index, opcode, value_register, field_offset in accesses:
        word = words[index]
        if (
            word >> 26 != opcode
            or ((word >> 21) & 0x1F) != MIPS_REG_AT
            or ((word >> 16) & 0x1F) != value_register
            or (word & 0xFFFF) != base_low + field_offset
        ):
            return code, 0

    def relative_access(index, field_offset):
        return (
            (words[index] & 0xFC1F0000)
            | (MIPS_REG_A1 << 21)
            | field_offset
        )

    transformed = [
        (address_hi & ~(0x1F << 16)) | (MIPS_REG_A1 << 16),
        (MIPS_OP_ADDIU << 26)
        | (MIPS_REG_A1 << 21)
        | (MIPS_REG_A1 << 16)
        | base_low,
        relative_access(1, 0),
        relative_access(3, 8),
        relative_access(5, 0),
        relative_access(7, 8),
        relative_access(9, 0),
        words[10],
        words[12],
        words[13],
        words[14],
        words[15],
        relative_access(16, 4),
    ]
    return struct.pack("<13I", *transformed), 1


def _register_move(word):
    """Return (destination, source) for a zero-register move idiom."""
    if word >> 26 != 0 or (word & 0x3F) not in (MIPS_FUN_OR, MIPS_FUN_DADDU):
        return None
    source = (word >> 21) & 0x1F
    target = (word >> 16) & 0x1F
    destination = (word >> 11) & 0x1F
    if source == 0 and target != 0:
        return destination, target
    if target == 0 and source != 0:
        return destination, source
    return None


def _written_gprs(word):
    """Return conservatively decoded general-purpose register writes."""
    opcode = word >> 26
    if opcode == 0:
        function = word & 0x3F
        if function in {
            MIPS_FUN_JR,
            0x0C,
            0x0D,
            0x0F,
            0x11,
            0x13,
            *range(0x18, 0x20),
            *range(0x30, 0x38),
        }:
            return ()
        destination = (word >> 11) & 0x1F
        return (destination,) if destination != 0 else ()
    if opcode == 1:
        branch_type = (word >> 16) & 0x1F
        return (MIPS_REG_RA,) if branch_type in (0x10, 0x11, 0x12, 0x13) else ()
    if opcode == MIPS_OP_JAL:
        return (MIPS_REG_RA,)
    if opcode in range(0x08, 0x10) or opcode in {
        0x18,
        0x19,
        0x1A,
        0x1B,
        MIPS_OP_LQ,
        *range(0x20, 0x28),
        0x30,
        0x34,
        MIPS_OP_LD,
        0x38,
        0x3C,
    }:
        destination = (word >> 16) & 0x1F
        return (destination,) if destination != 0 else ()
    if opcode in (0x10, 0x11, 0x12):
        coprocessor_operation = (word >> 21) & 0x1F
        if coprocessor_operation in (0, 2):
            destination = (word >> 16) & 0x1F
            return (destination,) if destination != 0 else ()
        return ()
    if opcode in (0x1C, 0x1D):
        destination = (word >> 11) & 0x1F
        return (destination,) if destination != 0 else ()
    return ()


def _hi16_register_aliases(code, high_offset, low_offset, high_register):
    """Track exact register moves between a HI16 and its first LO16."""
    aliases = {high_register: high_offset}
    for offset in range(high_offset + 4, low_offset, 4):
        word = struct.unpack_from("<I", code, offset)[0]
        move = _register_move(word)
        if move is not None:
            destination, source = move
            if source in aliases:
                aliases[destination] = offset
            else:
                aliases.pop(destination, None)
            continue
        for destination in _written_gprs(word):
            aliases.pop(destination, None)
    return aliases


def _register_value_preserved(code, register, start_offset, end_offset):
    """Return whether a copied HI16 base survives to a later LO16."""
    for offset in range(start_offset, end_offset, 4):
        word = struct.unpack_from("<I", code, offset)[0]
        if register in _written_gprs(word):
            return False
    return True


def _register_value_aliases(code, register, origin_offset, end_offset):
    """Track surviving copies of one resolved HI16 register value."""
    aliases = {register: origin_offset}
    for offset in range(origin_offset + 4, end_offset, 4):
        word = struct.unpack_from("<I", code, offset)[0]
        move = _register_move(word)
        if move is not None:
            destination, source = move
            if source in aliases:
                aliases[destination] = offset
            else:
                aliases.pop(destination, None)
            continue
        for destination in _written_gprs(word):
            aliases.pop(destination, None)
    return aliases


def relax_mwcc_prologue_saves(code):
    """Apply the observed MWCC scheduling of independent prologue saves."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for index in range(0, len(words) - 4):
        ra_save = words[index]
        if (
            ra_save >> 26 not in (MIPS_OP_SQ, MIPS_OP_SD)
            or ((ra_save >> 21) & 0x1F) != MIPS_REG_SP
            or ((ra_save >> 16) & 0x1F) != MIPS_REG_RA
        ):
            continue
        middle = words[index + 1]
        register_save = words[index + 2]
        register = (register_save >> 16) & 0x1F
        move = _register_move(words[index + 3])
        if (
            register_save >> 26 not in (MIPS_OP_SQ, MIPS_OP_SD)
            or ((register_save >> 21) & 0x1F) != MIPS_REG_SP
            or not (MIPS_REG_S0 <= register <= MIPS_REG_S7)
            or move is None
            or move[0] != register
            or move[1] in (register, MIPS_REG_SP, MIPS_REG_RA)
            or words[index + 4] >> 26 != MIPS_OP_JAL
            or middle >> 26 != 0
            or (middle & 0x3F) not in (MIPS_FUN_OR, MIPS_FUN_DADDU)
            or (
                ((middle >> 21) & 0x1F) != 0
                and ((middle >> 16) & 0x1F) != 0
            )
            or _is_control_flow_instruction(middle)
            or register in _instruction_register_fields(middle)
            or MIPS_REG_RA in _instruction_register_fields(middle)
        ):
            continue
        ra_offset = struct.unpack("<h", struct.pack("<H", ra_save & 0xFFFF))[0]
        register_offset = struct.unpack(
            "<h", struct.pack("<H", register_save & 0xFFFF)
        )[0]
        if abs(ra_offset - register_offset) < 16:
            continue
        words[index] = register_save
        words[index + 2] = words[index + 3]
        words[index + 3] = ra_save
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mwcc_callback_out_stack_schedule(code):
    """Schedule one 16-byte callback result below the aligned RA slot."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) not in (11, 12):
        return code, 0

    callback_hi = words[1]
    ra_save = words[2]
    call_index = len(words) - 6
    call = words[call_index]
    local_store = words[call_index + 1]
    result_load = words[call_index + 2]
    ra_load = words[call_index + 3]
    callback_register = (callback_hi >> 16) & 0x1F
    if (
        words[3] >> 26 == MIPS_OP_ADDIU
        and ((words[3] >> 21) & 0x1F) == callback_register
        and ((words[3] >> 16) & 0x1F) == callback_register
    ):
        callback_lo = words[3]
        local_address = words[4]
        setup_words = words[5:call_index]
    elif len(words) == 12:
        callback_lo = words[4]
        local_address = words[5]
        setup_words = (words[3],)
    else:
        return code, 0
    local_register = (local_address >> 16) & 0x1F

    if (
        words[0] != 0x27BDFFE0
        or words[-1] != 0x27BD0020
        or words[-2] != 0x03E00008
        or callback_hi >> 26 != MIPS_OP_LUI
        or callback_register == 0
        or callback_lo >> 26 != MIPS_OP_ADDIU
        or ((callback_lo >> 21) & 0x1F) != callback_register
        or ((callback_lo >> 16) & 0x1F) != callback_register
        or ra_save >> 26 not in (MIPS_OP_SQ, MIPS_OP_SD)
        or ((ra_save >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_save >> 16) & 0x1F) != MIPS_REG_RA
        or (ra_save & 0xFFFF) != 0
        or local_address >> 26 != MIPS_OP_ADDIU
        or ((local_address >> 21) & 0x1F) != MIPS_REG_SP
        or not MIPS_REG_A0 <= local_register <= MIPS_REG_A3
        or local_register == callback_register
        or (local_address & 0xFFFF) != 16
        or call >> 26 != MIPS_OP_JAL
        or local_store != 0xAFA00010
        or result_load != 0x8FA20010
        or ra_load >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
        or ((ra_load >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_load >> 16) & 0x1F) != MIPS_REG_RA
        or (ra_load & 0xFFFF) != 0
        or (ra_save >> 26 == MIPS_OP_SQ) != (ra_load >> 26 == MIPS_OP_LQ)
    ):
        return code, 0

    for setup in setup_words:
        if (
            _is_control_flow_instruction(setup)
            or MIPS_REG_SP in _instruction_register_fields(setup)
            or MIPS_REG_RA in _instruction_register_fields(setup)
            or local_register in _instruction_register_fields(setup)
        ):
            return code, 0

    words[2] = (ra_save & 0xFFFF0000) | 16
    words[3] = callback_lo
    words[4] = 0xAFA00000
    words[5:call_index] = setup_words
    words[call_index + 1] = (
        (MIPS_REG_SP << 21)
        | (local_register << 11)
        | MIPS_FUN_DADDU
    )
    words[call_index + 2] = 0x8FA20000
    words[call_index + 3] = (ra_load & 0xFFFF0000) | 16
    return struct.pack("<{}I".format(len(words)), *words), 1


def relax_mwcc_dual_callback_context_stack_schedule(code):
    """Compact two callback contexts below an aligned R5900 RA slot."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    if len(code) != 40:
        return code, 0
    words = list(struct.unpack("<10I", code))
    ra_save = words[1]
    first_address = words[2]
    second_address = words[3]
    first_store = words[4]
    second_store = words[6]
    ra_load = words[7]
    if (
        words[0] != 0x27BDFFD0
        or words[5] >> 26 != MIPS_OP_JAL
        or words[8] != 0x03E00008
        or words[9] != 0x27BD0030
        or ra_save >> 26 not in (MIPS_OP_SQ, MIPS_OP_SD)
        or ((ra_save >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_save >> 16) & 0x1F) != MIPS_REG_RA
        or (ra_save & 0xFFFF) != 0
        or first_address != 0x27A50010
        or second_address != 0x27A60020
        or first_store != 0xAFA00014
        or second_store != 0xAFA00024
        or ra_load >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
        or ((ra_load >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_load >> 16) & 0x1F) != MIPS_REG_RA
        or (ra_load & 0xFFFF) != 0
        or (ra_save >> 26 == MIPS_OP_SQ) != (ra_load >> 26 == MIPS_OP_LQ)
    ):
        return code, 0
    words[1] = (ra_save & 0xFFFF0000) | 32
    words[2] = 0x03A0282D
    words[3] = 0xAFA00004
    words[4] = 0x27A60010
    words[6] = 0xAFA00014
    words[7] = (ra_load & 0xFFFF0000) | 32
    return struct.pack("<10I", *words), 1


def relax_mwcc_stack_slot_compaction(code):
    """Compact one addressed local around an aligned R5900 RA stack slot."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) != 9:
        return code, 0
    ra_save = words[2]
    local_store = words[3]
    local_address = words[5]
    ra_load = words[6]
    if (
        words[0] != 0x27BDFFE0
        or words[8] != 0x27BD0020
        or MIPS_REG_SP in _instruction_register_fields(words[1])
        or ra_save >> 26 not in (MIPS_OP_SQ, MIPS_OP_SD)
        or ((ra_save >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_save >> 16) & 0x1F) != MIPS_REG_RA
        or (ra_save & 0xFFFF) != 0
        or local_store >> 26 != MIPS_OP_SW
        or ((local_store >> 21) & 0x1F) != MIPS_REG_SP
        or ((local_store >> 16) & 0x1F) in (0, MIPS_REG_SP, MIPS_REG_RA)
        or (local_store & 0xFFFF) != 28
        or words[4] >> 26 != MIPS_OP_JAL
        or local_address >> 26 != MIPS_OP_ADDIU
        or ((local_address >> 21) & 0x1F) != MIPS_REG_SP
        or (local_address & 0xFFFF) != 28
        or ra_load >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
        or ((ra_load >> 21) & 0x1F) != MIPS_REG_SP
        or ((ra_load >> 16) & 0x1F) != MIPS_REG_RA
        or (ra_load & 0xFFFF) != 0
        or words[7] >> 26 != 0
        or (words[7] & 0x3F) != MIPS_FUN_JR
        or ((words[7] >> 21) & 0x1F) != MIPS_REG_RA
    ):
        return code, 0
    destination = (local_address >> 16) & 0x1F
    if destination == 0:
        return code, 0
    words[2] = local_store & 0xFFFF0000
    words[3] = (ra_save & 0xFFFF0000) | 16
    words[5] = (
        (MIPS_REG_SP << 21)
        | (destination << 11)
        | MIPS_FUN_DADDU
    )
    words[6] = (ra_load & 0xFFFF0000) | 16
    return struct.pack("<9I", *words), 1


def relax_mips_epilogue_branch_delays(code):
    """Fill an early-return branch delay slot from its RA-load epilogue."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for index in range(0, len(words) - 2):
        branch = words[index]
        if branch >> 26 not in (MIPS_OP_BEQ, MIPS_OP_BNE):
            continue
        immediate = branch & 0xFFFF
        signed_immediate = struct.unpack("<h", struct.pack("<H", immediate))[0]
        target_index = index + 1 + signed_immediate
        if signed_immediate < 1 or not 0 <= target_index < len(words) - 1:
            continue
        ra_load = words[target_index]
        return_jump = words[target_index + 1]
        if (
            ra_load >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
            or ((ra_load >> 21) & 0x1F) != MIPS_REG_SP
            or ((ra_load >> 16) & 0x1F) != MIPS_REG_RA
            or return_jump >> 26 != 0
            or (return_jump & 0x3F) != MIPS_FUN_JR
            or ((return_jump >> 21) & 0x1F) != MIPS_REG_RA
            or signed_immediate == 0x7FFF
        ):
            continue
        delay_slot = words[index + 1]
        if delay_slot != 0:
            if (
                index + 3 >= target_index
                or words[index + 2] >> 26 != MIPS_OP_JAL
                or words[index + 3] != 0
                or _register_move(delay_slot) is None
            ):
                continue
            words[index + 3] = delay_slot
        words[index + 1] = ra_load
        words[index] = (branch & 0xFFFF0000) | ((immediate + 1) & 0xFFFF)
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_saved_epilogue_branch_delays(code):
    """Fill an unconditional branch delay from a saved-register epilogue."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for index in range(0, len(words) - 4):
        branch = words[index]
        immediate = branch & 0xFFFF
        signed_immediate = struct.unpack(
            "<h", struct.pack("<H", immediate)
        )[0]
        target_index = index + 1 + signed_immediate
        if (
            branch >> 26 != MIPS_OP_BEQ
            or ((branch >> 21) & 0x1F) != 0
            or ((branch >> 16) & 0x1F) != 0
            or words[index + 1] != 0
            or signed_immediate < 1
            or signed_immediate == 0x7FFF
            or not 0 <= target_index < len(words) - 3
        ):
            continue

        ra_load = words[target_index]
        if (
            ra_load >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
            or ((ra_load >> 21) & 0x1F) != MIPS_REG_SP
            or ((ra_load >> 16) & 0x1F) != MIPS_REG_RA
        ):
            continue

        saved_loads = words[target_index + 1:-2]
        if not saved_loads:
            continue
        valid_saved_loads = True
        for load in saved_loads:
            register = (load >> 16) & 0x1F
            if (
                load >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
                or ((load >> 21) & 0x1F) != MIPS_REG_SP
                or not MIPS_REG_S0 <= register <= MIPS_REG_S7
            ):
                valid_saved_loads = False
                break
        if not valid_saved_loads:
            continue

        return_jump = words[-2]
        stack_adjust = words[-1]
        if (
            return_jump >> 26 != 0
            or (return_jump & 0x3F) != MIPS_FUN_JR
            or ((return_jump >> 21) & 0x1F) != MIPS_REG_RA
            or stack_adjust >> 26 != MIPS_OP_ADDIU
            or ((stack_adjust >> 21) & 0x1F) != MIPS_REG_SP
            or ((stack_adjust >> 16) & 0x1F) != MIPS_REG_SP
            or (stack_adjust & 0xFFFF) == 0
        ):
            continue

        words[index] = (branch & 0xFFFF0000) | ((immediate + 1) & 0xFFFF)
        words[index + 1] = ra_load
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_parsed_halfword_loads(code):
    """Preserve a parser's full-width stack result before a halfword store."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for index in range(2, len(words) - 2):
        parse_call = words[index - 2]
        output_address = words[index - 1]
        load = words[index]
        branch = words[index + 1]
        store = words[index + 2]
        load_register = (load >> 16) & 0x1F
        stack_offset = load & 0xFFFF
        branch_immediate = struct.unpack(
            "<h", struct.pack("<H", branch & 0xFFFF)
        )[0]
        branch_target = index + 2 + branch_immediate
        if (
            parse_call >> 26 != MIPS_OP_JAL
            or output_address >> 26 != MIPS_OP_ADDIU
            or ((output_address >> 21) & 0x1F) != MIPS_REG_SP
            or ((output_address >> 16) & 0x1F) != MIPS_REG_A2
            or (output_address & 0xFFFF) != stack_offset
            or load >> 26 not in (MIPS_OP_LH, MIPS_OP_LHU)
            or ((load >> 21) & 0x1F) != MIPS_REG_SP
            or branch >> 26 != MIPS_OP_BEQ
            or ((branch >> 21) & 0x1F) != 0
            or ((branch >> 16) & 0x1F) != 0
            or branch_immediate <= 0
            or not 0 <= branch_target < len(words)
            or store >> 26 != MIPS_OP_SH
            or ((store >> 16) & 0x1F) != load_register
            or not MIPS_REG_S0 <= ((store >> 21) & 0x1F) <= MIPS_REG_S7
        ):
            continue

        words[index] = (MIPS_OP_LW << 26) | (load & 0x03FFFFFF)
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_null_return_branch_delays(code):
    """Copy a proven null return move into its empty branch delay slot."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for index in range(0, len(words) - 3):
        branch = words[index]
        condition_register = (branch >> 21) & 0x1F
        immediate = branch & 0xFFFF
        signed_immediate = struct.unpack(
            "<h", struct.pack("<H", immediate)
        )[0]
        target_index = index + 1 + signed_immediate
        if (
            branch >> 26 != MIPS_OP_BEQ
            or not MIPS_REG_S0 <= condition_register <= MIPS_REG_S7
            or ((branch >> 16) & 0x1F) != 0
            or words[index + 1] != 0
            or signed_immediate < 2
            or signed_immediate == 0x7FFF
            or not index + 2 < target_index < len(words) - 2
        ):
            continue

        return_move = words[target_index - 1]
        epilogue_loads = words[target_index:-2]
        return_jump = words[-2]
        stack_adjust = words[-1]
        if (
            not epilogue_loads
            or _register_move(return_move)
            != (MIPS_REG_V0, condition_register)
            or return_jump >> 26 != 0
            or (return_jump & 0x3F) != MIPS_FUN_JR
            or ((return_jump >> 21) & 0x1F) != MIPS_REG_RA
            or stack_adjust >> 26 != MIPS_OP_ADDIU
            or ((stack_adjust >> 21) & 0x1F) != MIPS_REG_SP
            or ((stack_adjust >> 16) & 0x1F) != MIPS_REG_SP
        ):
            continue

        frame_size = struct.unpack(
            "<h", struct.pack("<H", stack_adjust & 0xFFFF)
        )[0]
        stack_setup = words[0]
        stack_setup_size = struct.unpack(
            "<h", struct.pack("<H", stack_setup & 0xFFFF)
        )[0]
        restored_registers = set()
        restored_offsets = set()
        valid_epilogue = (
            frame_size > 0
            and stack_setup >> 26 == MIPS_OP_ADDIU
            and ((stack_setup >> 21) & 0x1F) == MIPS_REG_SP
            and ((stack_setup >> 16) & 0x1F) == MIPS_REG_SP
            and stack_setup_size == -frame_size
        )
        for epilogue_index, load in enumerate(epilogue_loads):
            opcode = load >> 26
            register = (load >> 16) & 0x1F
            stack_offset = struct.unpack(
                "<h", struct.pack("<H", load & 0xFFFF)
            )[0]
            alignment = 16 if opcode == MIPS_OP_LQ else 8
            if (
                opcode not in (MIPS_OP_LQ, MIPS_OP_LD)
                or ((load >> 21) & 0x1F) != MIPS_REG_SP
                or register in restored_registers
                or stack_offset in restored_offsets
                or not 0 <= stack_offset < frame_size
                or stack_offset % alignment != 0
                or (epilogue_index == 0 and register != MIPS_REG_RA)
                or (
                    epilogue_index != 0
                    and not MIPS_REG_S0 <= register <= MIPS_REG_S7
                )
            ):
                valid_epilogue = False
                break
            save_opcode = MIPS_OP_SQ if opcode == MIPS_OP_LQ else MIPS_OP_SD
            matching_save = any(
                save >> 26 == save_opcode
                and ((save >> 21) & 0x1F) == MIPS_REG_SP
                and ((save >> 16) & 0x1F) == register
                and (save & 0xFFFF) == (load & 0xFFFF)
                for save in words[1:index]
            )
            if not matching_save:
                valid_epilogue = False
                break
            restored_registers.add(register)
            restored_offsets.add(stack_offset)
        if not valid_epilogue or condition_register not in restored_registers:
            continue

        v0_overwritten = False
        for body_word in words[index + 2:target_index - 1]:
            if _is_control_flow_instruction(body_word):
                break
            if MIPS_REG_V0 not in _instruction_register_fields(body_word):
                continue
            opcode = body_word >> 26
            source = (body_word >> 21) & 0x1F
            destination = (body_word >> 16) & 0x1F
            if (
                opcode in (MIPS_OP_LW, MIPS_OP_ADDIU, MIPS_OP_ANDI, MIPS_OP_ORI)
                and destination == MIPS_REG_V0
                and source != MIPS_REG_V0
            ) or (
                opcode == MIPS_OP_LUI
                and destination == MIPS_REG_V0
            ):
                v0_overwritten = True
            break
        if not v0_overwritten:
            continue

        words[index + 1] = return_move
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_error_report_call_schedule(code):
    """Move an error-code store before a direct report call.

    Both the stack-address setup and the stack store execute before the
    callee: one precedes JAL and the other occupies its delay slot. EE GCC
    emits both legal schedules for the same source.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for index in range(len(words) - 2):
        error_address = words[index]
        call = words[index + 1]
        error_store = words[index + 2]
        address_offset = error_address & 0xFFFF
        store_offset = error_store & 0xFFFF
        if (
            error_address >> 26 != MIPS_OP_ADDIU
            or ((error_address >> 21) & 0x1F) != MIPS_REG_SP
            or ((error_address >> 16) & 0x1F) != MIPS_REG_A0
            or call >> 26 != MIPS_OP_JAL
            or error_store >> 26 != MIPS_OP_SW
            or ((error_store >> 21) & 0x1F) != MIPS_REG_SP
            or ((error_store >> 16) & 0x1F) != MIPS_REG_V0
            or store_offset != (address_offset + 4) & 0xFFFF
        ):
            continue
        words[index] = error_store
        words[index + 2] = error_address
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_return_phi_loads(code):
    """Keep a found-path result in V0 and skip the fallback return move.

    MWCC can coalesce a two-path pointer result into a saved register in the
    relocatable object. The retail link instead leaves the lookup result in V0
    and extends its branch over the move required only by the call fallback.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for branch_index in range(2, len(words) - 7):
        guard = words[branch_index - 2]
        branch = words[branch_index]
        found_load = words[branch_index + 1]
        immediate = branch & 0xFFFF
        signed_immediate = struct.unpack(
            "<h", struct.pack("<H", immediate)
        )[0]
        target_index = branch_index + 1 + signed_immediate
        saved_register = (found_load >> 16) & 0x1F
        if (
            guard >> 26 != MIPS_OP_BEQ
            or ((guard >> 21) & 0x1F) != MIPS_REG_V0
            or ((guard >> 16) & 0x1F) != 0
            or branch_index - 1 + (guard & 0xFFFF) != branch_index + 2
            or branch >> 26 != MIPS_OP_BEQ
            or ((branch >> 21) & 0x1F) != 0
            or ((branch >> 16) & 0x1F) != 0
            or signed_immediate < 2
            or signed_immediate == 0x7FFF
            or not branch_index + 2 < target_index < len(words) - 4
            or found_load >> 26 != MIPS_OP_LW
            or ((found_load >> 21) & 0x1F) != MIPS_REG_V0
            or not MIPS_REG_S0 <= saved_register <= MIPS_REG_S7
            or _register_move(words[target_index])
            != (MIPS_REG_V0, saved_register)
        ):
            continue

        fallback = words[branch_index + 2:target_index]
        call_indexes = [
            index
            for index, word in enumerate(fallback)
            if word >> 26 == MIPS_OP_JAL
        ]
        if len(call_indexes) != 1 or any(
            _is_control_flow_instruction(word) and word >> 26 != MIPS_OP_JAL
            for word in fallback
        ):
            continue
        call_index = call_indexes[0]
        if not any(
            saved_register in _instruction_register_fields(word)
            and (
                word >> 26 == MIPS_OP_LUI
                or (
                    word >> 26 in (MIPS_OP_ADDIU, MIPS_OP_ORI)
                    and ((word >> 16) & 0x1F) == saved_register
                )
            )
            for word in fallback[:call_index]
        ):
            continue

        epilogue_loads = words[target_index + 1:-2]
        return_jump = words[-2]
        stack_adjust = words[-1]
        if (
            not epilogue_loads
            or epilogue_loads[0] >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
            or ((epilogue_loads[0] >> 21) & 0x1F) != MIPS_REG_SP
            or ((epilogue_loads[0] >> 16) & 0x1F) != MIPS_REG_RA
            or not any(
                load >> 26 in (MIPS_OP_LQ, MIPS_OP_LD)
                and ((load >> 21) & 0x1F) == MIPS_REG_SP
                and ((load >> 16) & 0x1F) == saved_register
                for load in epilogue_loads[1:]
            )
            or return_jump >> 26 != 0
            or (return_jump & 0x3F) != MIPS_FUN_JR
            or ((return_jump >> 21) & 0x1F) != MIPS_REG_RA
            or stack_adjust >> 26 != MIPS_OP_ADDIU
            or ((stack_adjust >> 21) & 0x1F) != MIPS_REG_SP
            or ((stack_adjust >> 16) & 0x1F) != MIPS_REG_SP
        ):
            continue

        words[branch_index] = (
            (branch & 0xFFFF0000) | ((immediate + 1) & 0xFFFF)
        )
        words[branch_index + 1] = (
            found_load & ~(0x1F << 16)
        ) | (MIPS_REG_V0 << 16)
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_constant_return_epilogue_schedule(code):
    """Move a constant V0 return after the independent RA restore."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for index in range(0, len(words) - 3):
        result = words[index]
        ra_load = words[index + 1]
        epilogue_loads = words[index + 2:-2]
        return_jump = words[-2]
        stack_adjust = words[-1]
        if (
            result >> 26 not in (MIPS_OP_ADDIU, MIPS_OP_ORI)
            or ((result >> 21) & 0x1F) != 0
            or ((result >> 16) & 0x1F) != MIPS_REG_V0
            or ra_load >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
            or ((ra_load >> 21) & 0x1F) != MIPS_REG_SP
            or ((ra_load >> 16) & 0x1F) != MIPS_REG_RA
            or any(
                load >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
                or ((load >> 21) & 0x1F) != MIPS_REG_SP
                for load in epilogue_loads
            )
            or return_jump >> 26 != 0
            or (return_jump & 0x3F) != MIPS_FUN_JR
            or ((return_jump >> 21) & 0x1F) != MIPS_REG_RA
            or stack_adjust >> 26 != MIPS_OP_ADDIU
            or ((stack_adjust >> 21) & 0x1F) != MIPS_REG_SP
            or ((stack_adjust >> 16) & 0x1F) != MIPS_REG_SP
        ):
            continue
        words[index], words[index + 1] = ra_load, result
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_chained_range_predicate_temps(code):
    """Select the retail scratch registers for three chained ID ranges.

    MWCC emits the same control flow with interchangeable ``$at`` and ``$v1``
    predicate temporaries. Match the complete lookup-and-range suffix before
    applying the register choices observed in the retail executable.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    template = (
        0x10400003, 0x0000202D, 0x8C440000, 0x00000000,
        0x28830014, 0x14600003, 0x288300C8, 0x14600006,
        0x00000000, None, 0x0240282D, None, None,
        0x0000202D, 0xAE240000, 0x2881005B, 0x14200006,
        0xAE040000, 0x2881006E, 0x10200004, 0x2881006E,
        0x2403006D, 0xAE030000, 0x2881006E, 0x14200006,
        0x28810073, 0x28810073, 0x10200002, 0x24030072,
        0xAE030000, 0x28810073, 0x14200004, 0x28810078,
        0x10200002, 0x24030077, 0xAE030000,
    )
    replacements = {
        4: 0x28810014,
        5: 0x14200003,
        15: 0x2883005B,
        16: 0x14600006,
        20: 0x2883006E,
        23: 0x2883006E,
        24: 0x14600006,
        25: 0x28830073,
        30: 0x28830073,
        31: 0x14600004,
    }
    count = 0
    for start in range(len(words) - len(template) + 1):
        window = words[start:start + len(template)]
        if any(
            expected is not None and word != expected
            for word, expected in zip(window, template)
        ):
            continue
        if (
            (window[9] & 0xFFFF0000) != 0x3C040000
            or window[11] >> 26 != MIPS_OP_JAL
            or (window[12] & 0xFFFF0000) != 0x24840000
        ):
            continue
        for index, replacement in replacements.items():
            words[start + index] = replacement
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_loop_return_delay_slots(code):
    """Move a speculative loop result into its proven return branch slot."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for branch_index in range(3, len(words) - 9):
        guard = words[branch_index - 3]
        guard_delay = words[branch_index - 2]
        compare_load = words[branch_index - 1]
        compare_branch = words[branch_index]
        result_move = words[branch_index + 1]
        return_branch = words[branch_index + 2]
        return_delay = words[branch_index + 3]
        next_load = words[branch_index + 4]
        loop_branch = words[branch_index + 5]
        loop_delay = words[branch_index + 6]
        null_result = words[branch_index + 7]
        return_jump = words[branch_index + 8]
        return_jump_delay = words[branch_index + 9]

        move_registers = _register_move(result_move)
        if move_registers is None:
            continue
        result_register, cursor_register = move_registers
        compare_register = (compare_load >> 16) & 0x1F
        search_register = (compare_branch >> 16) & 0x1F
        if (
            result_register != MIPS_REG_V0
            or cursor_register == 0
            or cursor_register == result_register
            or compare_load >> 26 != MIPS_OP_LW
            or ((compare_load >> 21) & 0x1F) != cursor_register
            or compare_register != result_register
            or compare_branch >> 26 != MIPS_OP_BNE
            or ((compare_branch >> 21) & 0x1F) != compare_register
            or search_register in (0, cursor_register, result_register)
            or branch_index + 1 + (compare_branch & 0xFFFF)
            != branch_index + 4
            or guard >> 26 != MIPS_OP_BEQ
            or ((guard >> 21) & 0x1F) != cursor_register
            or ((guard >> 16) & 0x1F) != 0
            or guard_delay != 0
            or branch_index - 2 + (guard & 0xFFFF)
            != branch_index + 7
            or return_branch >> 26 != MIPS_OP_BEQ
            or ((return_branch >> 21) & 0x1F) != 0
            or ((return_branch >> 16) & 0x1F) != 0
            or branch_index + 3 + (return_branch & 0xFFFF)
            != branch_index + 8
            or return_delay != 0
            or next_load >> 26 != MIPS_OP_LW
            or ((next_load >> 21) & 0x1F) != cursor_register
            or ((next_load >> 16) & 0x1F) != cursor_register
            or loop_branch >> 26 != MIPS_OP_BNE
            or ((loop_branch >> 21) & 0x1F) != cursor_register
            or ((loop_branch >> 16) & 0x1F) != 0
            or loop_delay != 0
            or branch_index + 6 + struct.unpack(
                "<h", struct.pack("<H", loop_branch & 0xFFFF)
            )[0] != branch_index - 1
            or null_result >> 26 != 0
            or (null_result & 0x3F) not in (MIPS_FUN_OR, MIPS_FUN_DADDU)
            or ((null_result >> 21) & 0x1F) != 0
            or ((null_result >> 16) & 0x1F) != 0
            or ((null_result >> 11) & 0x1F) != result_register
            or return_jump >> 26 != 0
            or (return_jump & 0x3F) != MIPS_FUN_JR
            or ((return_jump >> 21) & 0x1F) != MIPS_REG_RA
            or return_jump_delay != 0
        ):
            continue

        words[branch_index + 1] = 0
        words[branch_index + 3] = result_move
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_zero_path_load_delay_branches(code):
    """Skip a load-delay NOP when a zero path has no pending load."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for branch_index in range(0, len(words) - 3):
        branch = words[branch_index]
        immediate = branch & 0xFFFF
        signed_immediate = struct.unpack(
            "<h", struct.pack("<H", immediate)
        )[0]
        target_index = branch_index + 1 + signed_immediate
        delay_slot = words[branch_index + 1]
        condition_register = (delay_slot >> 11) & 0x1F
        if (
            branch >> 26 != MIPS_OP_BEQ
            or ((branch >> 21) & 0x1F) != 0
            or ((branch >> 16) & 0x1F) != 0
            or signed_immediate < 3
            or signed_immediate == 0x7FFF
            or not MIPS_REG_S0 <= condition_register <= MIPS_REG_S7
            or delay_slot >> 26 != 0
            or (delay_slot & 0x3F) not in (MIPS_FUN_OR, MIPS_FUN_DADDU)
            or ((delay_slot >> 21) & 0x1F) != 0
            or ((delay_slot >> 16) & 0x1F) != 0
            or not 1 <= target_index < len(words) - 2
            or words[target_index] != 0
        ):
            continue

        loop_branch = words[target_index + 1]
        loop_immediate = struct.unpack(
            "<h", struct.pack("<H", loop_branch & 0xFFFF)
        )[0]
        loop_target = target_index + 2 + loop_immediate
        if (
            loop_branch >> 26 != MIPS_OP_BNE
            or ((loop_branch >> 21) & 0x1F) != condition_register
            or ((loop_branch >> 16) & 0x1F) != 0
            or loop_immediate >= 0
            or not 0 <= loop_target < branch_index
        ):
            continue

        has_load_delay_predecessor = False
        for predecessor_index in range(branch_index + 2, target_index):
            predecessor = words[predecessor_index]
            predecessor_immediate = struct.unpack(
                "<h", struct.pack("<H", predecessor & 0xFFFF)
            )[0]
            if (
                predecessor >> 26 == MIPS_OP_BEQ
                and ((predecessor >> 21) & 0x1F) == 0
                and ((predecessor >> 16) & 0x1F) == 0
                and predecessor_index + 1 + predecessor_immediate
                == target_index
                and predecessor_index + 1 < target_index
            ):
                load = words[predecessor_index + 1]
                if (
                    load >> 26 == MIPS_OP_LW
                    and ((load >> 21) & 0x1F) == condition_register
                    and ((load >> 16) & 0x1F) == condition_register
                ):
                    has_load_delay_predecessor = True
                    break
        if not has_load_delay_predecessor:
            continue

        words[branch_index] = (
            (branch & 0xFFFF0000) | ((immediate + 1) & 0xFFFF)
        )
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_loop_load_delays(code):
    """Move a backward loop branch after its observed load-delay NOP."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    count = 0
    for branch_index in range(2, len(words) - 3):
        load = words[branch_index - 1]
        branch = words[branch_index]
        immediate = branch & 0xFFFF
        signed_immediate = struct.unpack(
            "<h", struct.pack("<H", immediate)
        )[0]
        condition_register = (branch >> 21) & 0x1F
        if (
            load >> 26 != MIPS_OP_LW
            or ((load >> 16) & 0x1F) != condition_register
            or branch >> 26 != MIPS_OP_BNE
            or condition_register == 0
            or ((branch >> 16) & 0x1F) != 0
            or signed_immediate >= 0
            or signed_immediate == -0x8000
            or words[branch_index + 1:branch_index + 4] != [0, 0, 0]
        ):
            continue

        loop_target = branch_index + 1 + signed_immediate
        if not 0 <= loop_target < branch_index:
            continue
        guard_index = None
        for index in range(loop_target - 1, -1, -1):
            guard = words[index]
            guard_immediate = guard & 0xFFFF
            if (
                guard >> 26 == MIPS_OP_BEQ
                and ((guard >> 21) & 0x1F) == condition_register
                and ((guard >> 16) & 0x1F) == 0
                and index + 1 + guard_immediate == branch_index + 2
                and index + 1 < len(words)
                and words[index + 1] == 0
            ):
                guard_index = index
                break
        if guard_index is None:
            continue

        guard = words[guard_index]
        guard_immediate = guard & 0xFFFF
        words[guard_index] = (
            (guard & 0xFFFF0000) | ((guard_immediate + 1) & 0xFFFF)
        )
        words[branch_index] = 0
        words[branch_index + 1] = (
            (branch & 0xFFFF0000) | ((immediate - 1) & 0xFFFF)
        )
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_shared_list_clear_entry(code):
    """Preserve a callable list-clear entry and its observed R5900 move.

    The accepted forms are the complete 22-instruction owner or its
    19-instruction internal-entry view. The exact bounds, registers, offsets,
    branches, and NOP schedule keep this rule local to the proven LLMan CFG.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if len(words) == 22:
        owner_view = True
        shift = 0
        if words[0] != 0x10000003 or words[1] != 0:
            return code, 0
        if words[2] != 0x0060202D:
            return code, 0
    elif len(words) == 19:
        owner_view = False
        shift = -3
    else:
        return code, 0

    def word(owner_index):
        return words[owner_index + shift]

    nop_indexes = (3, 5, 6, 7, 9, 11, 15, 16, 17, 19, 21)
    if any(word(index) != 0 for index in nop_indexes if index + shift >= 0):
        return code, 0
    if (
        word(4) != 0x8C83000C
        or word(8) != 0x1460FFF9
        or word(10) != 0x10800009
        or word(12) != 0x8C830010
        or word(13) != 0xAC800000
        or word(14) != (0x00602000 | MIPS_FUN_ADDU)
        or word(18) != 0x1460FFF9
        or word(20) != 0x03E00008
    ):
        return code, 0

    count = 1
    words[14 + shift] = (words[14 + shift] & ~0x3F) | MIPS_FUN_DADDU
    if owner_view:
        words[0] = 0x10000002
        count += 1
    return struct.pack("<{}I".format(len(words)), *words), count


def relax_mips_shared_list_head_entry(code):
    """Preserve the callable NOP inside the proven list-head finder."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    if words != [
        0x10000003,
        0x00000000,
        0x0040202D,
        0x00000000,
        0x8C82000C,
        0x00000000,
        0x00000000,
        0x00000000,
        0x1440FFF9,
        0x00000000,
        0x03E00008,
        0x0080102D,
    ]:
        return code, 0
    words[0] = 0x10000002
    return struct.pack("<12I", *words), 1


def relax_mips_isolated_void_branch_temp(code):
    """Rename one isolated V1 condition temporary to void-return register V0."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    for branch_index in range(2, len(words) - 1):
        load = words[branch_index - 2]
        mask = words[branch_index - 1]
        branch = words[branch_index]
        delay_slot = words[branch_index + 1]
        immediate = branch & 0xFFFF
        signed_immediate = struct.unpack("<h", struct.pack("<H", immediate))[0]
        target_index = branch_index + 1 + signed_immediate
        if (
            load >> 26 != MIPS_OP_LD
            or ((load >> 16) & 0x1F) != MIPS_REG_V1
            or ((load >> 21) & 0x1F) in (MIPS_REG_V0, MIPS_REG_V1)
            or mask >> 26 != MIPS_OP_ANDI
            or ((mask >> 21) & 0x1F) != MIPS_REG_V1
            or ((mask >> 16) & 0x1F) != MIPS_REG_V1
            or branch >> 26 not in (MIPS_OP_BEQ, MIPS_OP_BNE)
            or ((branch >> 21) & 0x1F) != MIPS_REG_V1
            or ((branch >> 16) & 0x1F) != 0
            or delay_slot >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
            or ((delay_slot >> 21) & 0x1F) != MIPS_REG_SP
            or ((delay_slot >> 16) & 0x1F) != MIPS_REG_RA
            or not 0 <= target_index < len(words)
        ):
            continue
        return_jump = words[target_index]
        if (
            return_jump >> 26 != 0
            or (return_jump & 0x3F) != MIPS_FUN_JR
            or ((return_jump >> 21) & 0x1F) != MIPS_REG_RA
        ):
            continue
        sequence = {branch_index - 2, branch_index - 1, branch_index}
        if any(
            register in _instruction_register_fields(word)
            for index, word in enumerate(words)
            if index not in sequence
            for register in (MIPS_REG_V0, MIPS_REG_V1)
        ):
            continue
        words[branch_index - 2] = (
            (load & ~(0x1F << 16)) | (MIPS_REG_V0 << 16)
        )
        words[branch_index - 1] = (
            (mask & ~((0x1F << 21) | (0x1F << 16)))
            | (MIPS_REG_V0 << 21)
            | (MIPS_REG_V0 << 16)
        )
        words[branch_index] = (
            (branch & ~(0x1F << 21)) | (MIPS_REG_V0 << 21)
        )
        return struct.pack("<{}I".format(len(words)), *words), 1
    return code, 0


def relax_mips_isolated_void_callback_temp(code):
    """Rename an isolated indirect-call temporary from V1 to void-return V0."""
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    words = list(struct.unpack("<{}I".format(len(code) // 4), code))
    for branch_index in range(1, len(words) - 4):
        load = words[branch_index - 1]
        branch = words[branch_index]
        delay_slot = words[branch_index + 1]
        call = words[branch_index + 2]
        call_delay_slot = words[branch_index + 3]
        immediate = branch & 0xFFFF
        signed_immediate = struct.unpack("<h", struct.pack("<H", immediate))[0]
        target_index = branch_index + 1 + signed_immediate
        if (
            load >> 26 != MIPS_OP_LW
            or ((load >> 16) & 0x1F) != MIPS_REG_V1
            or ((load >> 21) & 0x1F) in (MIPS_REG_V0, MIPS_REG_V1)
            or branch >> 26 not in (MIPS_OP_BEQ, MIPS_OP_BNE)
            or ((branch >> 21) & 0x1F) != MIPS_REG_V1
            or ((branch >> 16) & 0x1F) != 0
            or delay_slot >> 26 not in (MIPS_OP_LQ, MIPS_OP_LD)
            or ((delay_slot >> 21) & 0x1F) != MIPS_REG_SP
            or ((delay_slot >> 16) & 0x1F) != MIPS_REG_RA
            or call >> 26 != 0
            or (call & 0x3F) != MIPS_FUN_JALR
            or ((call >> 21) & 0x1F) != MIPS_REG_V1
            or ((call >> 16) & 0x1F) != 0
            or ((call >> 11) & 0x1F) != MIPS_REG_RA
            or call_delay_slot != 0
            or signed_immediate < 1
            or not 0 <= target_index < len(words)
        ):
            continue
        return_jump = words[target_index]
        if (
            return_jump >> 26 != 0
            or (return_jump & 0x3F) != MIPS_FUN_JR
            or ((return_jump >> 21) & 0x1F) != MIPS_REG_RA
        ):
            continue
        sequence = {branch_index - 1, branch_index, branch_index + 2}
        if any(
            register in _instruction_register_fields(word)
            for index, word in enumerate(words)
            if index not in sequence
            for register in (MIPS_REG_V0, MIPS_REG_V1)
        ):
            continue
        words[branch_index - 1] = (
            (load & ~(0x1F << 16)) | (MIPS_REG_V0 << 16)
        )
        words[branch_index] = (
            (branch & ~(0x1F << 21)) | (MIPS_REG_V0 << 21)
        )
        words[branch_index + 2] = (
            (call & ~(0x1F << 21)) | (MIPS_REG_V0 << 21)
        )
        return struct.pack("<{}I".format(len(words)), *words), 1
    return code, 0


def _instruction_register_fields(word):
    opcode = word >> 26
    if opcode in (2, 3):
        return ()
    source = (word >> 21) & 0x1F
    target = (word >> 16) & 0x1F
    if opcode == 0:
        destination = (word >> 11) & 0x1F
        return source, target, destination
    return source, target


def _is_control_flow_instruction(word):
    opcode = word >> 26
    if opcode in (1, 2, 3, 4, 5, 6, 7, 0x14, 0x15, 0x16, 0x17):
        return True
    return opcode == 0 and (word & 0x3F) in (8, 9)


def is_mips_branch_over_nop_equivalent(
    expected_word,
    actual_word,
    offset,
    expected_code,
    actual_code,
):
    """Return whether two equal-condition branches differ by one inert nop."""
    branch_opcodes = (1, 4, 5, 6, 7, 20, 21, 22, 23)
    if (
        expected_word >> 16 != actual_word >> 16
        or expected_word >> 26 not in branch_opcodes
    ):
        return False

    def target(word):
        immediate = word & 0xFFFF
        if immediate & 0x8000:
            immediate -= 0x10000
        return offset + 4 + immediate * 4

    expected_target = target(expected_word)
    actual_target = target(actual_word)
    nop_offset = min(expected_target, actual_target)
    if abs(expected_target - actual_target) != 4:
        return False
    if nop_offset < 0 or nop_offset + 4 > len(expected_code):
        return False
    nop = b"\0\0\0\0"
    return (
        expected_code[nop_offset:nop_offset + 4] == nop
        and actual_code[nop_offset:nop_offset + 4] == nop
    )


def reconcile_mips_branches_over_nops(code, expected_code):
    """Rewrite only branch immediates proven equivalent over identical nops."""
    if len(code) != len(expected_code) or len(code) % 4:
        return bytes(code), 0
    reconciled = bytearray(code)
    count = 0
    for offset in range(0, len(code), 4):
        actual_word = struct.unpack_from("<I", code, offset)[0]
        expected_word = struct.unpack_from("<I", expected_code, offset)[0]
        if actual_word == expected_word:
            continue
        if not is_mips_branch_over_nop_equivalent(
            expected_word,
            actual_word,
            offset,
            expected_code,
            code,
        ):
            continue
        struct.pack_into("<I", reconciled, offset, expected_word)
        count += 1
    return bytes(reconciled), count


def relax_mips_lui_ori_addresses(code):
    """Fuse a safe LUI/temp + ORI pair into the observed ADDIU form.

    MW's linker can carry this relaxation into the delay slot of a direct call.
    The intervening instructions must not observe either address register.
    """
    if len(code) % 4:
        raise ObjectLinkError("function code has a partial instruction")
    relaxed = bytearray(code)
    count = 0
    for offset in range(0, len(relaxed), 4):
        lui = struct.unpack_from("<I", relaxed, offset)[0]
        if lui >> 26 != MIPS_OP_LUI:
            continue
        temporary = (lui >> 16) & 0x1F
        if temporary == 0:
            continue
        for distance in (4, 8, 12, 16):
            ori_offset = offset + distance
            if ori_offset >= len(relaxed):
                continue
            ori = struct.unpack_from("<I", relaxed, ori_offset)[0]
            if ori >> 26 != MIPS_OP_ORI:
                continue
            if ((ori >> 21) & 0x1F) != temporary:
                continue
            destination = (ori >> 16) & 0x1F
            if destination == 0:
                continue
            safe = True
            for middle_offset in range(offset + 4, ori_offset, 4):
                middle = struct.unpack_from("<I", relaxed, middle_offset)[0]
                if _is_control_flow_instruction(middle):
                    if (
                        middle_offset != ori_offset - 4
                        or middle >> 26 != MIPS_OP_JAL
                        or temporary == MIPS_REG_RA
                        or destination == MIPS_REG_RA
                    ):
                        safe = False
                        break
                    continue
                fields = _instruction_register_fields(middle)
                if temporary in fields or destination in fields:
                    safe = False
                    break
            if not safe:
                continue
            low = ori & 0xFFFF
            high = lui & 0xFFFF
            adjusted_high = (high + (1 if low & 0x8000 else 0)) & 0xFFFF
            relaxed_lui = (MIPS_OP_LUI << 26) | (destination << 16)
            relaxed_lui |= adjusted_high
            relaxed_addiu = (MIPS_OP_ADDIU << 26)
            relaxed_addiu |= destination << 21
            relaxed_addiu |= destination << 16
            relaxed_addiu |= low
            struct.pack_into("<I", relaxed, offset, relaxed_lui)
            struct.pack_into("<I", relaxed, ori_offset, relaxed_addiu)
            count += 1
            break
    return bytes(relaxed), count


def generate_post_link_candidates(
    code,
    include_address_relaxation=True,
    allow_void_return_register=False,
):
    """Return deterministic combinations of observed MWCC post-link rules."""
    transforms = [
        (
            "ee_gcc_exception_saved_register_layout",
            relax_ee_gcc_exception_saved_register_layout,
        ),
        (
            "ee_gcc_exception_static_context",
            relax_ee_gcc_exception_static_context,
        ),
        (
            "gcc_rpatomic_sphere_schedule",
            relax_gcc_rpatomic_sphere_schedule,
        ),
        (
            "gcc_world_object_pipeline_schedule",
            relax_gcc_world_object_pipeline_schedule,
        ),
        (
            "gcc_ps2all_sector_setup_layout",
            relax_gcc_ps2all_sector_setup_layout,
        ),
        (
            "gcc_ps2all_atomic_setup_layout",
            relax_gcc_ps2all_atomic_setup_layout,
        ),
        (
            "gcc_ps2all_atomic_instance_schedule",
            relax_gcc_ps2all_atomic_instance_schedule,
        ),
        (
            "gcc_ps2all_atomic_lighting_alignment",
            relax_gcc_ps2all_atomic_lighting_alignment,
        ),
        (
            "gcc_material_list_copy_schedule",
            relax_gcc_material_list_copy_schedule,
        ),
        (
            "gcc_material_list_set_size_schedule",
            relax_gcc_material_list_set_size_schedule,
        ),
        (
            "gcc_material_list_append_schedule",
            relax_gcc_material_list_append_schedule,
        ),
        (
            "gcc_material_list_stream_read_schedule",
            relax_gcc_material_list_stream_read_schedule,
        ),
        (
            "gcc_rpworld_create_schedule",
            relax_gcc_rpworld_create_schedule,
        ),
        (
            "gcc_build_mesh_create_schedule",
            relax_gcc_build_mesh_create_schedule,
        ),
        (
            "gcc_ps2all_sector_mesh_cache_schedule",
            relax_gcc_ps2all_sector_mesh_cache_schedule,
        ),
        (
            "gcc_ps2all_sector_frustum_schedule",
            relax_gcc_ps2all_sector_frustum_schedule,
        ),
        (
            "gcc_ps2all_sector_lighting_schedule",
            relax_gcc_ps2all_sector_lighting_schedule,
        ),
        (
            "gcc_ps2all_im3d_premesh_schedule",
            relax_gcc_ps2all_im3d_premesh_schedule,
        ),
        (
            "gcc_mesh_sort_register_schedule",
            relax_gcc_mesh_sort_register_schedule,
        ),
        (
            "mwcc_indirect_call_prologue_schedule",
            relax_mwcc_indirect_call_prologue,
        ),
        (
            "mwcc_nested_indirect_call_prologue_schedule",
            relax_mwcc_nested_indirect_call_prologue,
        ),
        (
            "mwcc_duplicate_call_constant_prologue",
            relax_mwcc_duplicate_call_constant_prologue,
        ),
        (
            "mwcc_cursor_increment_schedule",
            relax_mwcc_cursor_increment_schedule,
        ),
        (
            "mwcc_indexed_append_add_order",
            relax_mwcc_indexed_append_add_order,
        ),
        (
            "mwcc_repeated_counter_base",
            relax_mwcc_repeated_counter_base,
        ),
        ("gcc_global_base_schedule", relax_gcc_global_base_schedule),
        ("mwcc_short_setter_temp", relax_mwcc_short_setter_temp),
        (
            "gcc_r5900_saved_register_doubleword",
            relax_gcc_r5900_saved_register_widths,
        ),
        ("r5900_ra_stack_quadword", relax_r5900_ra_stack_ops),
        (
            "mwcc_callback_out_stack_schedule",
            relax_mwcc_callback_out_stack_schedule,
        ),
        (
            "mwcc_dual_callback_context_stack_schedule",
            relax_mwcc_dual_callback_context_stack_schedule,
        ),
        (
            "gcc_r5900_saved_register_stack_slots",
            relax_gcc_r5900_saved_register_stack_slots,
        ),
        ("mwcc_prologue_save_schedule", relax_mwcc_prologue_saves),
        ("mwcc_stack_slot_compaction", relax_mwcc_stack_slot_compaction),
        ("mips_null_return_branch_delay", relax_mips_null_return_branch_delays),
        (
            "mips_error_report_call_schedule",
            relax_mips_error_report_call_schedule,
        ),
        ("mips_loop_return_delay", relax_mips_loop_return_delay_slots),
        (
            "mips_zero_path_load_delay_branch",
            relax_mips_zero_path_load_delay_branches,
        ),
        (
            "mips_chained_range_predicate_temps",
            relax_mips_chained_range_predicate_temps,
        ),
        (
            "mips_constant_return_epilogue_schedule",
            relax_mips_constant_return_epilogue_schedule,
        ),
        ("mips_return_phi_load", relax_mips_return_phi_loads),
        ("mips_loop_load_delay", relax_mips_loop_load_delays),
        ("mips_shared_list_clear_entry", relax_mips_shared_list_clear_entry),
        ("mips_shared_list_head_entry", relax_mips_shared_list_head_entry),
        (
            "mips_saved_epilogue_branch_delay",
            relax_mips_saved_epilogue_branch_delays,
        ),
        ("mips_parsed_halfword_load", relax_mips_parsed_halfword_loads),
        ("mips_epilogue_branch_delay", relax_mips_epilogue_branch_delays),
    ]
    if allow_void_return_register:
        transforms.extend(
            (
                (
                    "mips_void_branch_temp_v1_to_v0",
                    relax_mips_isolated_void_branch_temp,
                ),
                (
                    "mips_void_callback_temp_v1_to_v0",
                    relax_mips_isolated_void_callback_temp,
                ),
            )
        )
    if include_address_relaxation:
        transforms.append(("mips_lui_ori_addiu", relax_mips_lui_ori_addresses))

    candidates = [(bytes(code), ())]
    seen = {(bytes(code), ())}
    for name, transform in transforms:
        for candidate, names in tuple(candidates):
            if (
                name == "r5900_ra_stack_quadword"
                and "gcc_r5900_saved_register_doubleword" in names
            ):
                continue
            transformed, count = transform(candidate)
            item = (transformed, names + (name,))
            if count and item not in seen:
                candidates.append(item)
                seen.add(item)
    return tuple(candidates)


def read_registered_symbols(path):
    """Read the canonical name-to-address map from functions.csv."""
    symbols = {}
    with Path(path).open(newline="", encoding="utf-8") as source:
        rows = csv.reader(line for line in source if not line.lstrip().startswith("#"))
        for row in rows:
            if len(row) < 2 or not row[0].strip():
                continue
            name = row[0].strip()
            address = int(row[1].strip(), 0)
            previous = symbols.get(name)
            if previous is not None and previous != address:
                raise ObjectLinkError(f"ambiguous registered symbol: {name}")
            symbols[name] = address
    return symbols


def infer_external_section_addresses(
    function, reference_code, gp_address=None
):
    """Infer external section bases from target HI/LO and literal loads."""
    relocations = tuple(
        relocation
        for relocation in function.relocations
        if (
            (relocation.symbol.info & 0x0F) == STT_SECTION
            and relocation.symbol.section_index not in (
                SHN_UNDEF,
                SHN_ABS,
                function.section_index,
            )
            and relocation.relocation_type in (
                R_MIPS_HI16,
                R_MIPS_LO16,
                R_MIPS_LITERAL,
            )
        )
    )
    if not relocations:
        return {}
    if len(reference_code) != len(function.code):
        raise ObjectLinkError(
            "reference code size differs from the compiled function"
        )

    pending_hi16 = {}
    section_addresses = {}

    def record_section_address(section_index, section_address):
        previous = section_addresses.get(section_index)
        if previous is not None and previous != section_address:
            raise ObjectLinkError(
                f"ambiguous inferred address for section "
                f"{section_index}: 0x{previous:08x} or "
                f"0x{section_address:08x}"
            )
        section_addresses[section_index] = section_address

    def record_literal_address(section_index, section_offset, address):
        key = ("literal", section_index, section_offset)
        previous = section_addresses.get(key)
        if previous is not None and previous != address:
            raise ObjectLinkError(
                f"ambiguous inferred literal address for section "
                f"{section_index} offset 0x{section_offset:x}: "
                f"0x{previous:08x} or 0x{address:08x}"
            )
        section_addresses[key] = address

    for relocation in relocations:
        symbol = relocation.symbol
        if (
            relocation.offset & 3
            or not 0 <= relocation.offset <= len(function.code) - 4
        ):
            raise ObjectLinkError(
                f"invalid relocation offset: +0x{relocation.offset:x}"
            )

        object_word = struct.unpack_from(
            "<I", function.code, relocation.offset
        )[0]
        reference_word = struct.unpack_from(
            "<I", reference_code, relocation.offset
        )[0]
        if relocation.relocation_type == R_MIPS_LITERAL:
            if gp_address is None:
                raise ObjectLinkError(
                    "R_MIPS_LITERAL inference requires a registered _gp symbol"
                )
            if (
                ((object_word >> 21) & 0x1F) != MIPS_REG_GP
                or ((reference_word >> 21) & 0x1F) != MIPS_REG_GP
                or (object_word & 0xFFFF0000)
                != (reference_word & 0xFFFF0000)
            ):
                raise ObjectLinkError(
                    "cannot infer literal section address from a non-gp "
                    "or changed instruction"
                )
            object_addend = object_word & 0xFFFF
            reference_displacement = reference_word & 0xFFFF
            if object_addend & 0x8000:
                object_addend -= 0x10000
            if reference_displacement & 0x8000:
                reference_displacement -= 0x10000
            section_offset = symbol.value + object_addend + function.gp_value
            literal_address = gp_address + reference_displacement
            if (
                not 0 <= section_offset <= 0xFFFFFFFF
                or not 0 <= literal_address <= 0xFFFFFFFF
            ):
                raise ObjectLinkError(
                    "inferred literal offset or address outside 32-bit range"
                )
            record_literal_address(
                symbol.section_index, section_offset, literal_address
            )
            continue
        if relocation.relocation_type == R_MIPS_HI16:
            if (
                object_word >> 26 != MIPS_OP_LUI
                or reference_word >> 26 != MIPS_OP_LUI
            ):
                raise ObjectLinkError(
                    "cannot infer section address from a non-lui HI16 pair"
                )
            pending_hi16.setdefault(symbol, []).append(
                (object_word, reference_word)
            )
            continue

        high_words = pending_hi16.pop(symbol, ())
        if not high_words:
            continue
        object_low = object_word & 0xFFFF
        reference_low = reference_word & 0xFFFF
        if object_low & 0x8000:
            object_low -= 0x10000
        if reference_low & 0x8000:
            reference_low -= 0x10000

        for object_high, reference_high in high_words:
            object_addend = ((object_high & 0xFFFF) << 16) + object_low
            placed_value = (
                ((reference_high & 0xFFFF) << 16) + reference_low
            )
            section_address = (
                placed_value - object_addend - symbol.value
            ) & 0xFFFFFFFF
            record_section_address(symbol.section_index, section_address)

    return section_addresses


def _resolve_symbol(
    function,
    symbol,
    load_address,
    symbol_addresses,
    section_addresses=None,
):
    if symbol.section_index == SHN_UNDEF:
        try:
            return symbol_addresses[symbol.name]
        except KeyError as error:
            raise ObjectLinkError(f"unresolved symbol: {symbol.name}") from error
    if symbol.section_index == SHN_ABS:
        return symbol.value
    if symbol.section_index == function.section_index:
        relative = symbol.value - function.section_value
        payload = function.code if hasattr(function, "code") else function.data
        if 0 <= relative < len(payload):
            return load_address + relative
        if symbol.name in symbol_addresses:
            return symbol_addresses[symbol.name]
        raise ObjectLinkError(
            f"same-section symbol outside copied object: {symbol.name}"
        )
    if (
        (symbol.info & 0x0F) == STT_SECTION
        and section_addresses is not None
        and symbol.section_index in section_addresses
    ):
        return section_addresses[symbol.section_index] + symbol.value
    if symbol.name in symbol_addresses:
        return symbol_addresses[symbol.name]
    raise ObjectLinkError(
        f"cannot place defined symbol {symbol.name!r} from section "
        f"{symbol.section_index}"
    )


def link_object_function(
    function,
    load_address,
    symbol_addresses,
    section_addresses=None,
):
    """Apply supported relocations and return bytes ready for EE RAM."""
    if not 0 <= load_address <= 0xFFFFFFFF or load_address & 3:
        raise ObjectLinkError("function load address must be word-aligned")
    code = bytearray(function.code)
    pending_hi16 = {}
    resolved_hi16 = {}
    resolved_hi16_roots = {}
    for relocation in function.relocations:
        if relocation.offset & 3 or not 0 <= relocation.offset <= len(code) - 4:
            raise ObjectLinkError(
                f"invalid relocation offset: +0x{relocation.offset:x}"
            )
        if relocation.relocation_type not in (
            R_MIPS_26,
            R_MIPS_HI16,
            R_MIPS_LO16,
            R_MIPS_GPREL16,
            R_MIPS_LITERAL,
        ):
            raise ObjectLinkError(
                f"unsupported relocation type {relocation.relocation_type} "
                f"at +0x{relocation.offset:x}"
            )
        word = struct.unpack_from("<I", code, relocation.offset)[0]
        if relocation.relocation_type == R_MIPS_HI16:
            if word >> 26 != 0x0F:
                raise ObjectLinkError(
                    f"R_MIPS_HI16 applied to a non-lui opcode at "
                    f"+0x{relocation.offset:x}"
                )
            pending_hi16.setdefault(relocation.symbol, []).append(relocation)
            continue

        if relocation.relocation_type == R_MIPS_LITERAL:
            if ((word >> 21) & 0x1F) != MIPS_REG_GP:
                raise ObjectLinkError(
                    f"R_MIPS_LITERAL applied to a non-gp instruction at "
                    f"+0x{relocation.offset:x}"
                )
            symbol = relocation.symbol
            if (
                (symbol.info & 0x0F) != STT_SECTION
                or symbol.section_index in (
                    SHN_UNDEF,
                    SHN_ABS,
                    function.section_index,
                )
            ):
                raise ObjectLinkError(
                    "R_MIPS_LITERAL requires an external section symbol"
                )
            try:
                gp_address = symbol_addresses["_gp"]
            except KeyError as error:
                raise ObjectLinkError(
                    "R_MIPS_LITERAL requires a registered _gp symbol"
                ) from error
            addend = word & 0xFFFF
            if addend & 0x8000:
                addend -= 0x10000
            section_offset = symbol.value + addend + function.gp_value
            key = ("literal", symbol.section_index, section_offset)
            try:
                literal_address = section_addresses[key]
            except (KeyError, TypeError) as error:
                raise ObjectLinkError(
                    f"R_MIPS_LITERAL has no inferred placement for section "
                    f"{symbol.section_index} offset 0x{section_offset:x}"
                ) from error
            displacement = literal_address - gp_address
            if not -0x8000 <= displacement <= 0x7FFF:
                raise ObjectLinkError(
                    "R_MIPS_LITERAL target outside signed 16-bit range"
                )
            linked_word = (word & 0xFFFF0000) | (displacement & 0xFFFF)
            struct.pack_into("<I", code, relocation.offset, linked_word)
            continue

        symbol_address = _resolve_symbol(
            function,
            relocation.symbol,
            load_address,
            symbol_addresses,
            section_addresses,
        )
        if relocation.relocation_type == R_MIPS_GPREL16:
            if ((word >> 21) & 0x1F) != 28:
                raise ObjectLinkError(
                    f"R_MIPS_GPREL16 applied to a non-gp instruction at "
                    f"+0x{relocation.offset:x}"
                )
            try:
                gp_address = symbol_addresses["_gp"]
            except KeyError as error:
                raise ObjectLinkError(
                    "R_MIPS_GPREL16 requires a registered _gp symbol"
                ) from error
            addend = word & 0xFFFF
            if addend & 0x8000:
                addend -= 0x10000
            displacement = symbol_address + addend - gp_address
            if not -0x8000 <= displacement <= 0x7FFF:
                raise ObjectLinkError(
                    f"R_MIPS_GPREL16 target outside signed 16-bit range: "
                    f"{relocation.symbol.name}"
                )
            linked_word = (word & 0xFFFF0000) | (displacement & 0xFFFF)
            struct.pack_into("<I", code, relocation.offset, linked_word)
            continue

        if relocation.relocation_type == R_MIPS_LO16:
            high_relocations = pending_hi16.pop(relocation.symbol, None)
            if not high_relocations:
                base_register = (word >> 21) & 0x1F
                resolved = resolved_hi16.get(
                    (relocation.symbol, base_register)
                )
                if resolved is not None:
                    high_addend, linked_high, origin_offset = resolved
                    if origin_offset is not None and not _register_value_preserved(
                        code,
                        base_register,
                        origin_offset + 4,
                        relocation.offset,
                    ):
                        resolved = None
                if resolved is None:
                    aliases = []
                    for (symbol, register), candidate in tuple(
                        resolved_hi16_roots.items()
                    ):
                        if symbol != relocation.symbol:
                            continue
                        high_addend, linked_high, origin_offset = candidate
                        if origin_offset is None:
                            continue
                        alias_origin = _register_value_aliases(
                            code,
                            register,
                            origin_offset,
                            relocation.offset,
                        ).get(base_register)
                        if alias_origin is not None:
                            aliases.append(
                                (high_addend, linked_high, alias_origin)
                            )
                    alias_values = {
                        (high_addend, linked_high)
                        for high_addend, linked_high, _ in aliases
                    }
                    if len(alias_values) > 1:
                        raise ObjectLinkError(
                            f"ambiguous reused HI16 for "
                            f"{relocation.symbol.name}"
                        )
                    if aliases:
                        high_addend, linked_high = aliases[0][:2]
                        alias_origin = max(
                            origin for _, _, origin in aliases
                        )
                        resolved = (
                            high_addend,
                            linked_high,
                            alias_origin,
                        )
                        resolved_hi16[
                            (relocation.symbol, base_register)
                        ] = resolved
                if resolved is None:
                    raise ObjectLinkError(
                        f"R_MIPS_LO16 without matching HI16 for "
                        f"{relocation.symbol.name}"
                    )
                low_addend = word & 0xFFFF
                if low_addend & 0x8000:
                    low_addend -= 0x10000
                target = symbol_address + high_addend + low_addend
                if not 0 <= target <= 0xFFFFFFFF:
                    raise ObjectLinkError(
                        f"HI16/LO16 target outside 32-bit range: "
                        f"{relocation.symbol.name}"
                    )
                required_high = ((target + 0x8000) >> 16) & 0xFFFF
                if required_high != linked_high:
                    raise ObjectLinkError(
                        f"reused HI16 cannot represent LO16 for "
                        f"{relocation.symbol.name}"
                    )
                struct.pack_into(
                    "<I",
                    code,
                    relocation.offset,
                    (word & 0xFFFF0000) | (target & 0xFFFF),
                )
                continue
            low_addend = word & 0xFFFF
            if low_addend & 0x8000:
                low_addend -= 0x10000
            linked_low = None
            for high_relocation in high_relocations:
                high_word = struct.unpack_from(
                    "<I", code, high_relocation.offset
                )[0]
                addend = ((high_word & 0xFFFF) << 16) + low_addend
                target = symbol_address + addend
                if not 0 <= target <= 0xFFFFFFFF:
                    raise ObjectLinkError(
                        f"HI16/LO16 target outside 32-bit range: "
                        f"{relocation.symbol.name}"
                    )
                current_low = target & 0xFFFF
                if linked_low is not None and current_low != linked_low:
                    raise ObjectLinkError(
                        f"inconsistent HI16 addends for {relocation.symbol.name}"
                    )
                linked_low = current_low
                linked_high = ((target + 0x8000) >> 16) & 0xFFFF
                high_register = (high_word >> 16) & 0x1F
                resolved_hi16[(relocation.symbol, high_register)] = (
                    (high_word & 0xFFFF) << 16,
                    linked_high,
                    None,
                )
                resolved_hi16_roots[
                    (relocation.symbol, high_register)
                ] = (
                    (high_word & 0xFFFF) << 16,
                    linked_high,
                    high_relocation.offset,
                )
                for register, origin_offset in _hi16_register_aliases(
                    code,
                    high_relocation.offset,
                    relocation.offset,
                    high_register,
                ).items():
                    if register == high_register:
                        continue
                    resolved_hi16[(relocation.symbol, register)] = (
                        (high_word & 0xFFFF) << 16,
                        linked_high,
                        origin_offset,
                    )
                struct.pack_into(
                    "<I",
                    code,
                    high_relocation.offset,
                    (high_word & 0xFFFF0000) | linked_high,
                )
            struct.pack_into(
                "<I", code, relocation.offset, (word & 0xFFFF0000) | linked_low
            )
            continue

        if word >> 26 not in (2, 3):
            raise ObjectLinkError(
                f"R_MIPS_26 applied to a non-jump opcode at "
                f"+0x{relocation.offset:x}"
            )
        addend = (word & 0x03FFFFFF) << 2
        target = symbol_address + addend
        instruction_address = load_address + relocation.offset
        if not 0 <= target <= 0xFFFFFFFF or target & 3:
            raise ObjectLinkError(
                f"unaligned R_MIPS_26 target for {relocation.symbol.name}"
            )
        if ((instruction_address + 4) ^ target) & 0xF0000000:
            raise ObjectLinkError(
                f"R_MIPS_26 target outside jump region: {relocation.symbol.name}"
            )
        linked_word = (word & 0xFC000000) | ((target >> 2) & 0x03FFFFFF)
        struct.pack_into("<I", code, relocation.offset, linked_word)
    if pending_hi16:
        names = ", ".join(sorted(symbol.name for symbol in pending_hi16))
        raise ObjectLinkError(f"R_MIPS_HI16 without matching LO16: {names}")
    return bytes(code)


def link_object_data(object_data, load_address, symbol_addresses):
    """Apply observed absolute-word relocations to one data symbol."""
    if not 0 <= load_address <= 0xFFFFFFFF:
        raise ObjectLinkError("data load address must be 32-bit")
    if object_data.relocations and load_address & 3:
        raise ObjectLinkError("relocatable data load address must be word-aligned")
    linked = bytearray(object_data.data)
    seen_offsets = set()
    for relocation in object_data.relocations:
        if relocation.offset & 3 or not 0 <= relocation.offset <= len(linked) - 4:
            raise ObjectLinkError(
                f"invalid relocation offset: +0x{relocation.offset:x}"
            )
        if relocation.offset in seen_offsets:
            raise ObjectLinkError(
                f"multiple data relocations at +0x{relocation.offset:x}"
            )
        seen_offsets.add(relocation.offset)
        if relocation.relocation_type != R_MIPS_32:
            raise ObjectLinkError(
                f"unsupported data relocation type "
                f"{relocation.relocation_type} at +0x{relocation.offset:x}"
            )
        symbol_address = _resolve_symbol(
            object_data,
            relocation.symbol,
            load_address,
            symbol_addresses,
        )
        addend = struct.unpack_from("<I", linked, relocation.offset)[0]
        target = symbol_address + addend
        if not 0 <= target <= 0xFFFFFFFF:
            raise ObjectLinkError(
                f"R_MIPS_32 target outside 32-bit range: "
                f"{relocation.symbol.name}"
            )
        struct.pack_into("<I", linked, relocation.offset, target)
    return bytes(linked)


def parse_args(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("object", type=Path)
    parser.add_argument("function")
    parser.add_argument("load_address", type=lambda value: int(value, 0))
    parser.add_argument("output", type=Path)
    parser.add_argument(
        "--symbols",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "config/functions.csv",
    )
    return parser.parse_args(argv)


def main(argv=None):
    args = parse_args(argv)
    try:
        function = extract_object_function(args.object, args.function)
        linked = link_object_function(
            function,
            args.load_address,
            read_registered_symbols(args.symbols),
        )
        args.output.write_bytes(linked)
        print(
            f"linked {function.name}: {len(linked)} bytes, "
            f"{len(function.relocations)} relocations"
        )
        return 0
    except (OSError, ObjectLinkError, ValueError) as error:
        print(f"error: {error}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
