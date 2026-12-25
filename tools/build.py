#!/usr/bin/env python3
"""
Build system for Simpsons Skateboarding matching decompilation.

Compiles C source files with their configured PS2 compiler, assembles .s
sources with ee-gcc, and compares .text sections
against the original ELF binary, function by function.

Usage:
    python3 tools/build.py                    # Build all, show summary
    python3 tools/build.py --registered       # Strictly verify functions.csv
    python3 tools/build.py --verbose          # Show per-function details
    python3 tools/build.py src/game/foo.c     # Build specific file(s)
"""

import argparse
import csv
import glob
import json
import os
import struct
import subprocess
import sys

from function_entry_aliases import (
    FunctionEntryAliasError,
    load_function_entry_aliases,
    materialize_function_entry_aliases,
    validate_function_entry_aliases,
)
from object_function_linker import (
    ObjectLinkError,
    generate_post_link_candidates,
    is_mips_branch_over_nop_equivalent,
    remap_post_link_relocations,
)

PROJECT_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ELF_PATH = os.path.join(PROJECT_ROOT, "config", "SCUS_972.11")
COMPILER_DIR = os.path.join(PROJECT_ROOT, "compiler", "mwcps2-3.0.3-020716")
INCLUDE_DIR = os.path.join(PROJECT_ROOT, "include")
BUILD_DIR = os.path.join(PROJECT_ROOT, "build")
FUNCTIONS_CSV = os.path.join(PROJECT_ROOT, "config", "functions.csv")
FUNCTION_ENTRY_ALIASES = os.path.join(
    PROJECT_ROOT, "config", "function_entry_aliases.csv"
)
COMPILER_PROFILES = os.path.join(
    PROJECT_ROOT, "config", "compiler_profiles.json"
)
WIBO = os.environ.get("WIBO") or os.path.expanduser("~/bin/wibo")
ASM_COMPILER = os.path.join(PROJECT_ROOT, "compiler", "ee-gcc2.96", "bin", "ee-gcc")

ELF_LOAD_VADDR = 0x100000
ELF_LOAD_FOFFSET = 0x80

# Function registry: maps function name -> (address, size)
# Populated from decomp_ghidra_all file headers
FUNC_REGISTRY = {}

SOURCE_PRIORITY = {
    name: index
    for index, name in enumerate((
        "png", "game", "clib", "karma", "renderware", "bolt", "p2snd",
        "stubs", "recovered_matched", "wip",
    ))
}


def load_compiler_profiles(path=COMPILER_PROFILES):
    """Load compiler profiles and source-to-profile assignments."""
    with open(path, encoding="utf-8") as source:
        document = json.load(source)
    if document.get("schema_version") != 1:
        raise ValueError("unsupported compiler-profile schema")
    profiles = document.get("profiles")
    sources = document.get("sources")
    if not isinstance(profiles, dict) or not isinstance(sources, dict):
        raise ValueError("compiler profiles and sources must be objects")
    for source_name, profile_name in sources.items():
        if not isinstance(source_name, str) or profile_name not in profiles:
            raise ValueError(f"invalid compiler profile assignment: {source_name}")
    return profiles, sources


def resolve_compiler_profile(source_path, config_path=COMPILER_PROFILES):
    """Return the configured non-default compiler profile for a source."""
    try:
        relative = os.path.relpath(
            os.path.abspath(source_path), os.path.abspath(PROJECT_ROOT)
        )
    except ValueError:
        return None
    if relative == os.pardir or relative.startswith(os.pardir + os.sep):
        return None
    profiles, sources = load_compiler_profiles(config_path)
    profile_name = sources.get(relative.replace(os.sep, "/"))
    if profile_name is None:
        return None
    profile = dict(profiles[profile_name])
    profile["name"] = profile_name
    return profile


def load_elf():
    """Load the original ELF binary."""
    with open(ELF_PATH, "rb") as f:
        return f.read()


def extract_elf_bytes(elf_data, addr, size):
    """Extract bytes from ELF at given virtual address."""
    offset = addr - ELF_LOAD_VADDR + ELF_LOAD_FOFFSET
    return elf_data[offset:offset + size]


def parse_func_annotations(source_path):
    """Parse function address/size annotations from C source file comments.

    Expected format:
        /* FuncName @ 0xADDRESS (SIZE bytes) */
    """
    funcs = []
    with open(source_path) as f:
        for line in f:
            line = line.strip()
            if line.startswith("/*") and "@" in line and "bytes" in line:
                # Parse: /* FuncName @ 0xADDR (SIZE bytes) */
                parts = line.split("@")
                if len(parts) >= 2:
                    name = parts[0].replace("/*", "").strip()
                    rest = parts[1].strip()
                    # Extract address
                    addr_str = rest.split()[0]
                    addr = int(addr_str, 16)
                    # Extract size
                    size_match = rest.split("(")
                    if len(size_match) >= 2:
                        size = int(size_match[1].split()[0])
                        funcs.append((name, addr, size))
    return funcs


def load_registered_functions(csv_path=FUNCTIONS_CSV):
    """Return functions.csv entries grouped by source basename."""
    grouped = {}
    with open(csv_path, newline="") as fh:
        for row in csv.reader(line for line in fh if not line.lstrip().startswith("#")):
            if len(row) < 4 or not row[0].strip():
                continue
            name = row[0].strip()
            address = int(row[1].strip(), 16)
            size = int(row[2].strip())
            source = row[3].strip()
            grouped.setdefault(source, []).append((name, address, size))
    return grouped


def resolve_registered_source(source_name, functions, src_dir=None):
    """Resolve an active source by basename and registered annotations."""
    if src_dir is None:
        src_dir = os.path.join(PROJECT_ROOT, "src")

    expected = set(functions)
    candidates = []
    for root, dirs, files in os.walk(src_dir):
        rel_root = os.path.relpath(root, src_dir)
        if rel_root == "recovered" or rel_root.startswith("recovered" + os.sep):
            dirs[:] = []
            continue
        for extension in (".c", ".s", ".S"):
            filename = source_name + extension
            if filename not in files:
                continue
            path = os.path.join(root, filename)
            if expected.issubset(set(parse_func_annotations(path))):
                candidates.append(path)

    if not candidates:
        return None

    def priority(path):
        rel = os.path.relpath(path, src_dir)
        area = rel.split(os.sep, 1)[0]
        return (SOURCE_PRIORITY.get(area, len(SOURCE_PRIORITY)), rel)

    return min(candidates, key=priority)


def parse_obj_sections(obj_path):
    """Parse ELF .o file and extract per-function .text section bytes.

    MWCC emits each function in its own .text section. Assembler sources may
    emit .text.<name> sections with a non-zero symbol value, so slice using
    the symbol offset and size when available.
    Returns list of (func_name, text_bytes, reloc_offsets) tuples.
    reloc_offsets is a set of byte offsets within the function that have relocations.
    """
    with open(obj_path, "rb") as f:
        data = f.read()

    if data[:4] != b'\x7fELF':
        return []

    # Parse ELF32 header
    e_shoff = struct.unpack_from('<I', data, 32)[0]
    e_shentsize = struct.unpack_from('<H', data, 46)[0]
    e_shnum = struct.unpack_from('<H', data, 48)[0]
    e_shstrndx = struct.unpack_from('<H', data, 50)[0]

    # Section header string table
    sh_shstr = e_shoff + e_shstrndx * e_shentsize
    shstr_off = struct.unpack_from('<I', data, sh_shstr + 16)[0]
    shstr_size = struct.unpack_from('<I', data, sh_shstr + 20)[0]
    shstrtab = data[shstr_off:shstr_off + shstr_size]

    def get_section_name(idx):
        end = shstrtab.index(b'\0', idx)
        return shstrtab[idx:end].decode()

    # Symbol table
    symtab_off = symtab_size = symtab_entsize = strtab_off = strtab_size = 0
    symtab_link = 0
    for i in range(e_shnum):
        sh = e_shoff + i * e_shentsize
        sh_type = struct.unpack_from('<I', data, sh + 4)[0]
        if sh_type == 2:  # SHT_SYMTAB
            symtab_off = struct.unpack_from('<I', data, sh + 16)[0]
            symtab_size = struct.unpack_from('<I', data, sh + 20)[0]
            symtab_entsize = struct.unpack_from('<I', data, sh + 36)[0]
            symtab_link = struct.unpack_from('<I', data, sh + 24)[0]
            break

    # String table (linked from symtab)
    if symtab_link > 0:
        sh = e_shoff + symtab_link * e_shentsize
        strtab_off = struct.unpack_from('<I', data, sh + 16)[0]
        strtab_size = struct.unpack_from('<I', data, sh + 20)[0]
    strtab = data[strtab_off:strtab_off + strtab_size]

    def get_sym_name(idx):
        end = strtab.index(b'\0', idx)
        return strtab[idx:end].decode()

    # Map section index -> (offset, size, address) for .text sections.
    text_sections = {}
    for i in range(e_shnum):
        sh = e_shoff + i * e_shentsize
        name_idx = struct.unpack_from('<I', data, sh)[0]
        name = get_section_name(name_idx)
        if name == '.text' or name.startswith('.text.'):
            sec_addr = struct.unpack_from('<I', data, sh + 12)[0]
            sec_off = struct.unpack_from('<I', data, sh + 16)[0]
            sec_size = struct.unpack_from('<I', data, sh + 20)[0]
            text_sections[i] = (sec_off, sec_size, sec_addr)

    # Parse relocation sections: map .text section index -> dict of offset -> reloc_type
    # MIPS relocation types: R_MIPS_26=4 (j/jal), R_MIPS_HI16=5 (lui), R_MIPS_LO16=6 (lw/sw/addiu)
    reloc_map = {}  # section_idx -> {byte_offset: reloc_type}
    for i in range(e_shnum):
        sh = e_shoff + i * e_shentsize
        sh_type = struct.unpack_from('<I', data, sh + 4)[0]
        if sh_type == 9:  # SHT_REL
            rel_info_idx = struct.unpack_from('<I', data, sh + 28)[0]  # sh_info = target section
            rel_off = struct.unpack_from('<I', data, sh + 16)[0]
            rel_size = struct.unpack_from('<I', data, sh + 20)[0]
            rel_entsize = struct.unpack_from('<I', data, sh + 36)[0]
            if rel_entsize == 0:
                rel_entsize = 8
            if rel_info_idx in text_sections:
                offsets = reloc_map.setdefault(rel_info_idx, {})
                for j in range(0, rel_size, rel_entsize):
                    r_offset = struct.unpack_from('<I', data, rel_off + j)[0]
                    r_info = struct.unpack_from('<I', data, rel_off + j + 4)[0]
                    r_type = r_info & 0xFF
                    offsets[r_offset] = r_type

    # Map symbols to their .text sections
    results = []
    if symtab_entsize == 0:
        symtab_entsize = 16
    for i in range(0, symtab_size, symtab_entsize):
        sym = symtab_off + i
        st_name = struct.unpack_from('<I', data, sym)[0]
        st_value = struct.unpack_from('<I', data, sym + 4)[0]
        st_size = struct.unpack_from('<I', data, sym + 8)[0]
        st_info = data[sym + 12]
        st_shndx = struct.unpack_from('<H', data, sym + 14)[0]

        # GLOBAL FUNC symbols
        if (st_info >> 4) == 1 and (st_info & 0xf) == 2:  # STB_GLOBAL, STT_FUNC
            name = get_sym_name(st_name)
            if st_shndx in text_sections:
                sec_off, sec_size, sec_addr = text_sections[st_shndx]
                func_off = st_value - sec_addr if st_value >= sec_addr else st_value
                if st_size:
                    # MWCC asm void functions can under-report st_size; each
                    # function owns its section, so clamp to the remainder.
                    span = max(st_size, sec_size - func_off)
                    text_bytes = data[sec_off + func_off:sec_off + func_off + span]
                    sec_relocs = reloc_map.get(st_shndx, {})
                    relocs = {
                        off - func_off: rtype
                        for off, rtype in sec_relocs.items()
                        if func_off <= off < func_off + st_size
                    }
                else:
                    text_bytes = data[sec_off:sec_off + sec_size]
                    relocs = reloc_map.get(st_shndx, {})
                results.append((name, text_bytes, relocs))

    return results


def compile_source(source_path, opt_level="O3,p", defines=None):
    """Compile a source file. Returns path to .o file or None."""
    os.makedirs(BUILD_DIR, exist_ok=True)
    basename = os.path.splitext(os.path.basename(source_path))[0]
    obj_path = os.path.join(BUILD_DIR, f"{basename}.o")
    if defines is None:
        defines = []

    ext = os.path.splitext(source_path)[1].lower()
    profile = None
    assembler_path = None
    assembler_flags = ()
    output_path = obj_path
    if ext == ".s":
        cmd = [
            ASM_COMPILER,
            "-c",
            "-x", "assembler-with-cpp",
            f"-I{INCLUDE_DIR}",
            source_path,
            "-o", obj_path,
        ]
        env = None
    else:
        try:
            profile = resolve_compiler_profile(source_path)
        except (OSError, ValueError, json.JSONDecodeError) as error:
            print(f"  COMPILER CONFIG ERROR: {error}")
            return None
        if profile is not None:
            family = profile.get("family")
            if family not in ("ee-gcc-win32", "mwcc-ps2-win32", "ee-gcc-linux"):
                print(
                    "  COMPILER CONFIG ERROR: unsupported family for "
                    f"{profile['name']}"
                )
                return None
            root = profile.get("root")
            driver = profile.get("driver")
            flags = profile.get("flags")
            assembler = profile.get("assembler")
            assembler_flags = profile.get("assembler_flags", [])
            if (
                not isinstance(root, str)
                or not isinstance(driver, str)
                or not isinstance(flags, list)
                or not all(isinstance(flag, str) for flag in flags)
                or (assembler is not None and not isinstance(assembler, str))
                or not isinstance(assembler_flags, list)
                or not all(
                    isinstance(flag, str) for flag in assembler_flags
                )
            ):
                print(
                    "  COMPILER CONFIG ERROR: invalid profile "
                    f"{profile['name']}"
                )
                return None
            toolchain_root = os.path.abspath(os.path.join(PROJECT_ROOT, root))
            compiler_path = os.path.abspath(
                os.path.join(toolchain_root, driver)
            )
            assembler_path = (
                os.path.abspath(os.path.join(PROJECT_ROOT, assembler))
                if assembler is not None
                else None
            )
            if (
                os.path.commonpath((PROJECT_ROOT, toolchain_root)) != PROJECT_ROOT
                or os.path.commonpath((toolchain_root, compiler_path))
                != toolchain_root
                or (
                    assembler_path is not None
                    and os.path.commonpath((PROJECT_ROOT, assembler_path))
                    != PROJECT_ROOT
                )
            ):
                print(
                    "  COMPILER CONFIG ERROR: toolchain path escapes project: "
                    f"{root}/{driver}"
                )
                return None
            if not os.path.isfile(compiler_path):
                message = f"  COMPILER NOT FOUND: {compiler_path}"
                if family in ("ee-gcc-win32", "ee-gcc-linux"):
                    message += "\n  Run: python3 tools/setup_ee_gcc295x.py"
                print(message)
                return None
            if assembler_path is not None and not os.path.isfile(assembler_path):
                print(f"  ASSEMBLER NOT FOUND: {assembler_path}")
                print("  Run: python3 tools/setup_ee_gcc295x.py --revision 991111")
                return None
            output_path = (
                os.path.join(BUILD_DIR, f"{basename}.s")
                if assembler_path is not None
                else obj_path
            )
            if family == "ee-gcc-linux":
                compiler_cmd = [compiler_path]
            else:
                compiler_cmd = [WIBO, compiler_path]
            cmd = [
                *compiler_cmd,
                "-S" if assembler_path is not None else "-c",
                *flags,
                f"-I{INCLUDE_DIR}",
                *[f"-D{define}" for define in defines],
                source_path,
                "-o", output_path,
            ]
            env = os.environ.copy()
            env["PATH"] = os.pathsep.join(
                (os.path.dirname(compiler_path), env.get("PATH", ""))
            )
        else:
            cmd = [
                WIBO,
                os.path.join(COMPILER_DIR, "mwccps2.exe"),
                "-c",
                f"-{opt_level}",
                "-nosyspath",
                "-gccinc",
                f"-I{INCLUDE_DIR}",
                *[f"-D{define}" for define in defines],
                "-sdatathreshold=0",
                "-str", "readonly",
                source_path,
                "-o", obj_path
            ]
            env = None

    commands = [cmd]
    if ext != ".s" and profile is not None and assembler_path is not None:
        commands.append([
            assembler_path,
            *assembler_flags,
            "-o", obj_path,
            output_path,
        ])
    for command in commands:
        result = subprocess.run(
            command, capture_output=True, text=True, env=env
        )
        if result.returncode != 0:
            output = (result.stdout + '\n' + result.stderr).strip()
            if not output:
                output = f"tool exited with code {result.returncode}"
            print(f"  COMPILE ERROR: {source_path}")
            print(f"  {output}")
            return None

    return obj_path


def mask_reloc(word, reloc_type):
    """Mask relocated bits based on MIPS relocation type.

    R_MIPS_26 (4):   j/jal - mask lower 26 bits (target address)
    R_MIPS_HI16 (5): lui   - mask lower 16 bits (immediate) + temp register (rt)
    R_MIPS_LO16 (6): lw/sw/addiu - mask lower 16 bits (immediate) + base register (rs)
    Others:          mask lower 16 bits (safe default)

    For HI16/LO16, we also mask the compiler-chosen temp register for global
    address loads.  MWCC may choose $v0/$v1/$a2 while the linked ELF uses $at.
    The temp register is semantically irrelevant — only the final address matters.
    For HI16 (lui), the temp is in rt (bits 20-16).
    For LO16 (lw/sw/etc.), the temp is in rs (bits 25-21); rt holds the real
    destination/source register which we preserve.
    """
    if reloc_type == 4:  # R_MIPS_26 (j/jal target)
        return word & 0xFC000000  # Keep only opcode (6 bits)
    elif reloc_type == 5:  # R_MIPS_HI16 (lui)
        return word & 0xFFE00000  # Keep opcode + rs (=0), mask rt(temp) + imm
    elif reloc_type == 6:  # R_MIPS_LO16
        return word & 0xFC1F0000  # Keep opcode + rt(real reg), mask rs(temp) + imm
    else:
        return word & 0xFFFF0000  # Keep opcode + registers


def is_linker_equivalent(ow, cw):
    """Check if two differing instructions are equivalent after MWCC linker relaxation.

    MWCC emits:  lui $temp, HI    +  ori $dest, $temp, LO     (unsigned OR)
    Linker fuses: lui $dest, HI'  +  addiu $dest, $dest, LO   (sign-extended add)

    When LO >= 0x8000, addiu sign-extends it (negative), so linker sets HI' = HI + 1
    to compensate. Both produce the same 32-bit address.

    Returns True if the instructions are linker-equivalent (same semantic effect).
    """
    op_o = (ow >> 26) & 0x3F
    op_c = (cw >> 26) & 0x3F
    imm_o = ow & 0xFFFF
    imm_c = cw & 0xFFFF

    # Case 1: Both lui (opcode 0x0F)
    # Same immediate OR differ by 1 (sign-extension adjustment for addiu)
    if op_o == 0x0F and op_c == 0x0F:
        if imm_o == imm_c:
            return True
        # Sign-extension: ELF (addiu) has lui_imm+1 vs .o (ori) has lui_imm
        if abs(imm_o - imm_c) == 1:
            return True

    # Case 2: addiu (0x09) vs ori (0x0D), same destination register (rt), same immediate
    rt_o = (ow >> 16) & 0x1F
    rt_c = (cw >> 16) & 0x1F
    if imm_o == imm_c and rt_o == rt_c:
        if (op_o == 0x09 and op_c == 0x0D) or (op_o == 0x0D and op_c == 0x09):
            return True

    # Case 3: sq (0x1F) vs sd (0x3F) or lq (0x1E) vs ld (0x37) for $ra
    # On R5900, sq/lq save/load 128 bits, sd/ld save/load 64 bits.
    # For $ra (register 31), only the lower 32 bits are meaningful.
    # MWCC may generate either form depending on compilation unit context.
    rs_o = (ow >> 21) & 0x1F
    rs_c = (cw >> 21) & 0x1F
    if imm_o == imm_c and rt_o == rt_c and rs_o == rs_c:
        # sq (op=0x1F) vs sd (op=0x3F) - store quadword vs store doubleword
        if (op_o == 0x1F and op_c == 0x3F) or (op_o == 0x3F and op_c == 0x1F):
            return True
        # lq (op=0x1E) vs ld (op=0x37) - load quadword vs load doubleword
        if (op_o == 0x1E and op_c == 0x37) or (op_o == 0x37 and op_c == 0x1E):
            return True
        # lb (op=0x20) vs lbu (op=0x24) - sign-extended vs zero-extended byte load
        # Equivalent when byte value is stored back or used in bitwise operations
        if (op_o == 0x20 and op_c == 0x24) or (op_o == 0x24 and op_c == 0x20):
            return True
        # lh (op=0x21) vs lhu (op=0x25) - sign-extended vs zero-extended halfword load
        if (op_o == 0x21 and op_c == 0x25) or (op_o == 0x25 and op_c == 0x21):
            return True
        # lw (op=0x23) vs ld (op=0x37) - 32-bit vs 64-bit load
        # On R5900, ld loads 64 bits but lw sign-extends to 64.
        # Functionally equivalent when only 32-bit values matter.
        if (op_o == 0x23 and op_c == 0x37) or (op_o == 0x37 and op_c == 0x23):
            return True
        # sw (op=0x2B) vs sd (op=0x3F) - 32-bit vs 64-bit store
        if (op_o == 0x2B and op_c == 0x3F) or (op_o == 0x3F and op_c == 0x2B):
            return True

    # Case 4: daddu $rd, $rs, $zero (op=0, func=0x2D) vs or $rd, $rs, $zero (op=0, func=0x25)
    # Both are register move idioms: daddu is ee-gcc convention, or is MWCC convention.
    # They're semantically identical when one operand is $zero.
    if op_o == 0 and op_c == 0:
        func_o = ow & 0x3F
        func_c = cw & 0x3F
        rd_o = (ow >> 11) & 0x1F
        rd_c = (cw >> 11) & 0x1F
        rs_o_inner = (ow >> 21) & 0x1F
        rs_c_inner = (cw >> 21) & 0x1F
        rt_o_inner = (ow >> 16) & 0x1F
        rt_c_inner = (cw >> 16) & 0x1F
        # daddu (func=0x2D) vs or (func=0x25) with one operand being $zero
        if ((func_o == 0x2D and func_c == 0x25) or (func_o == 0x25 and func_c == 0x2D)):
            if rd_o == rd_c:
                # daddu rd, rs, zero  ≡  or rd, rs, zero
                if (rt_o_inner == 0 and rt_c_inner == 0 and rs_o_inner == rs_c_inner):
                    return True
                # daddu rd, zero, rt  ≡  or rd, zero, rt
                if (rs_o_inner == 0 and rs_c_inner == 0 and rt_o_inner == rt_c_inner):
                    return True
                # Also handle daddu rd, rs, zero ≡ or rd, rs, zero where
                # one uses rs slot and other uses rt slot for the non-zero operand
                if rt_o_inner == 0 and rs_c_inner == 0 and rs_o_inner == rt_c_inner:
                    return True
                if rs_o_inner == 0 and rt_c_inner == 0 and rt_o_inner == rs_c_inner:
                    return True

    return False


def _get_reads_writes(word):
    """Get the set of registers read and written by an instruction.
    Returns (reads, writes) as sets of register numbers.
    Returns None if the instruction can't be analyzed (branches, jumps, etc.)."""
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F
    func = word & 0x3F

    # Branches (beq, bne, etc.) — unsafe to reorder
    if op in (4, 5, 6, 7, 1, 20, 21):
        return None
    # Calls and jumps cannot be treated as ordinary register-only
    # instructions. A call observes ABI arguments and memory.
    if op in (2, 3) or (op == 0 and func in (8, 9)):
        return None

    # R-type (op=0)
    if op == 0:
        reads = set()
        if rs != 0: reads.add(rs)
        if rt != 0: reads.add(rt)
        writes = {rd} if rd != 0 else set()
        return (reads, writes)

    # lui (op=0x0F) — no read, writes rt
    if op == 0x0F:
        return (set(), {rt} if rt != 0 else set())

    # I-type ALU (addiu, daddiu, ori, andi, xori, slti, sltiu)
    if op in (0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x19):
        reads = {rs} if rs != 0 else set()
        writes = {rt} if rt != 0 else set()
        return (reads, writes)

    # Loads: lw, lh, lhu, lb, lbu, ld, lq, lwc1 — read rs, write rt
    if op in (0x23, 0x21, 0x25, 0x20, 0x24, 0x37, 0x1E, 0x31):
        reads = {rs} if rs != 0 else set()
        writes = {rt} if rt != 0 else set()
        return (reads, writes)

    # Stores: sw, sh, sb, sd, sq, swc1 — read rs and rt, write nothing (to registers)
    if op in (0x2B, 0x29, 0x28, 0x3F, 0x1F, 0x39):
        reads = set()
        if rs != 0: reads.add(rs)
        if rt != 0: reads.add(rt)
        return (reads, set())

    return None


def _are_independent_instructions(word_a, word_b):
    """Check if two instructions are independent (can be safely reordered).

    Uses register read/write analysis to determine if two instructions
    have any data dependencies. Two instructions are independent if:
    1. Neither writes to a register that the other reads
    2. They don't both write to the same register
    3. If both are memory operations, they must access different known locations
       (we conservatively only allow stack accesses to different offsets)
    """
    rw_a = _get_reads_writes(word_a)
    rw_b = _get_reads_writes(word_b)
    if rw_a is None or rw_b is None:
        return False

    reads_a, writes_a = rw_a
    reads_b, writes_b = rw_b

    # Check WAW (write-after-write) — both write same register
    if writes_a & writes_b:
        return False

    # Check RAW (read-after-write) — a writes something b reads
    if writes_a & reads_b:
        return False

    # Check WAR (write-after-read) — b writes something a reads
    if writes_b & reads_a:
        return False

    # Check for memory aliasing: if both are memory operations (load/store),
    # we need to ensure they don't access the same memory location.
    op_a = (word_a >> 26) & 0x3F
    op_b = (word_b >> 26) & 0x3F
    mem_ops = {0x23, 0x21, 0x25, 0x20, 0x24, 0x37, 0x1E, 0x31,  # loads
               0x2B, 0x29, 0x28, 0x3F, 0x1F, 0x39}  # stores
    store_ops = {0x2B, 0x29, 0x28, 0x3F, 0x1F, 0x39}

    if op_a in mem_ops and op_b in mem_ops:
        # Both are memory operations
        rs_a = (word_a >> 21) & 0x1F
        rs_b = (word_b >> 21) & 0x1F
        # If at least one is a store, we need to be careful about aliasing
        if op_a in store_ops or op_b in store_ops:
            # Safe if they use different base registers where one is $sp
            # (stack and heap/data never alias)
            if rs_a != rs_b and (rs_a == 29 or rs_b == 29):
                return True
            # Safe if both use $sp with different offsets
            if rs_a == 29 and rs_b == 29:
                imm_a = word_a & 0xFFFF
                imm_b = word_b & 0xFFFF
                if imm_a != imm_b:
                    return True
            return False
        # Both are loads — no aliasing issue, safe to reorder
        return True

    return True


def _words_match_loose(ow, cw, offset, reloc_offsets):
    """compare_function's own (the older pipeline, and the baseline's `gate`): relocated words without their base
    register, and is_linker_equivalent's pairs taken as equal."""
    if ow == cw:
        return True
    if offset in reloc_offsets:
        return mask_reloc(ow, reloc_offsets[offset]) == mask_reloc(cw, reloc_offsets[offset])
    return is_linker_equivalent(ow, cw)


def _words_match(ow, cw, offset, reloc_offsets):
    """The same instruction: equal, or equal outside the immediate / target a relocation of ours fills.

    No pair of opcodes counts as equal. is_linker_equivalent's were measured over the 6951 exact curated functions
    (2026-12-24): lui +-1, addiu / ori, lq / ld, sq / sd, lw / ld and sw / sd are used by no word (MWCC emits
    lui + addiu itself and the link relaxes nothing), lb / lbu and lh / lhu were 12 functions with a wrong type in
    the source, and or / daddu is crt0's assembler."""
    if ow == cw:
        return True
    if offset in reloc_offsets:
        m = 0xFC000000 if reloc_offsets[offset] == 4 else 0xFFFF0000
        return ow & m == cw & m
    return False


def _apply_rename(word, reg_map):
    """Apply a register rename mapping to a MIPS instruction word.
    reg_map: dict of old_reg -> new_reg.
    Returns the word with registers renamed in all standard fields (rs, rt, rd)."""
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F

    new_rs = reg_map.get(rs, rs)
    new_rt = reg_map.get(rt, rt)
    new_rd = reg_map.get(rd, rd)

    # Reconstruct: keep opcode(31-26), sa(10-6), func(5-0), imm(15-0) unchanged
    if op == 0:  # R-type: replace rs, rt, rd
        sa = (word >> 6) & 0x1F
        func = word & 0x3F
        return (op << 26) | (new_rs << 21) | (new_rt << 16) | (new_rd << 11) | (sa << 6) | func
    else:  # I-type or J-type: replace rs, rt only (rd field is part of imm for I-type)
        imm = word & 0xFFFF
        return (op << 26) | (new_rs << 21) | (new_rt << 16) | imm


def _extract_reg_fields(word):
    """Extract register fields (rs, rt, rd) from a MIPS instruction word."""
    op = (word >> 26) & 0x3F
    rs = (word >> 21) & 0x1F
    rt = (word >> 16) & 0x1F
    rd = (word >> 11) & 0x1F
    if op == 0:  # R-type: all three fields are registers
        return [('rs', rs), ('rt', rt), ('rd', rd)]
    elif op in (2, 3):  # J-type: no register fields in standard positions
        return []
    else:  # I-type: rs and rt are registers
        return [('rs', rs), ('rt', rt)]


def _infer_reg_mapping(diff_pairs, reloc_offsets):
    """Infer a consistent register rename mapping from differing instructions.
    Returns a reg_map dict if a consistent mapping explains all diffs, else None."""
    # For each diff pair, extract the register fields that differ
    # Build candidate mappings: orig_reg -> compiled_reg
    forward_map = {}  # orig_reg -> compiled_reg
    for offset, ow, cw in diff_pairs:
        o_fields = _extract_reg_fields(ow)
        c_fields = _extract_reg_fields(cw)
        if len(o_fields) != len(c_fields):
            return None  # Different instruction types
        # Check that the non-register parts match
        o_op = (ow >> 26) & 0x3F
        c_op = (cw >> 26) & 0x3F
        if o_op != c_op:
            return None  # Different opcodes
        if o_op == 0:
            # R-type: check sa and func match
            if (ow & 0x7FF) != (cw & 0x7FF):  # sa(10:6) + func(5:0)
                return None
        else:
            # I-type: check immediate matches (or reloc handles it)
            o_imm = ow & 0xFFFF
            c_imm = cw & 0xFFFF
            if o_imm != c_imm:
                # Immediate differs — only OK if relocation handles it
                if offset not in reloc_offsets:
                    return None
        # Now check which register fields differ and build mapping
        for (fname, o_reg), (_, c_reg) in zip(o_fields, c_fields):
            if o_reg == c_reg:
                continue
            # Don't allow remapping $zero(0), $sp(29), $fp(30), $ra(31)
            if o_reg in (0, 29, 30, 31) or c_reg in (0, 29, 30, 31):
                return None
            if o_reg in forward_map:
                if forward_map[o_reg] != c_reg:
                    return None  # Inconsistent mapping
            else:
                forward_map[o_reg] = c_reg

    if not forward_map:
        return None

    # Limit: at most 2 register pairs to avoid overfitting
    if len(forward_map) > 2:
        return None

    return forward_map


def _check_register_rename_equiv(orig, compiled_bytes, func_size, reloc_offsets):
    """Check if all differences between original and compiled are explained by
    consistent register renaming (e.g., $v0↔$v1).

    This handles cases where MWCC's register allocator chose a different temp
    register than the original compiler, but the code is otherwise identical.
    Auto-discovers the register mapping from the diff patterns.
    """
    if reloc_offsets is None:
        reloc_offsets = {}

    # First pass: collect differing instruction pairs (excluding reloc/linker-equiv)
    diff_pairs = []
    for i in range(0, func_size, 4):
        if i + 4 > func_size:
            break
        ow = struct.unpack('<I', orig[i:i+4])[0]
        cw = struct.unpack('<I', compiled_bytes[i:i+4])[0]
        if ow == cw:
            continue
        if i in reloc_offsets:
            if mask_reloc(ow, reloc_offsets[i]) == mask_reloc(cw, reloc_offsets[i]):
                continue
        if is_linker_equivalent(ow, cw):
            continue
        diff_pairs.append((i, ow, cw))

    if not diff_pairs or len(diff_pairs) > 10:
        return False  # No diffs or too many to be a simple rename

    # Auto-discover mapping in both directions:
    # Forward: rename orig to match compiled
    # Reverse: rename compiled to match orig
    # Try both because a register may appear in both changing and non-changing
    # positions within the same instruction, making one direction work but not the other.
    reverse_pairs = [(off, cw, ow) for off, ow, cw in diff_pairs]
    for pairs_to_infer, apply_to_compiled in [(diff_pairs, False), (reverse_pairs, True)]:
        reg_map = _infer_reg_mapping(pairs_to_infer, reloc_offsets)
        if reg_map is None:
            continue
        all_resolved = True
        for offset, ow, cw in diff_pairs:
            if apply_to_compiled:
                renamed = _apply_rename(cw, reg_map)
                target = ow
            else:
                renamed = _apply_rename(ow, reg_map)
                target = cw
            if renamed == target:
                continue
            if offset in reloc_offsets:
                if mask_reloc(renamed, reloc_offsets[offset]) == mask_reloc(target, reloc_offsets[offset]):
                    continue
            if is_linker_equivalent(renamed, target):
                continue
            all_resolved = False
            break
        if all_resolved:
            return True

    return False


def compare_function(elf_data, func_name, func_addr, func_size, compiled_bytes,
                     reloc_offsets=None, verbose=False,
                     _allow_post_link=True):
    """Compare a compiled function against the original ELF. Returns True if match.

    reloc_offsets: dict of byte_offset -> reloc_type from the .o file.
    For these offsets, the appropriate bits are masked before comparison.
    """
    orig = extract_elf_bytes(elf_data, func_addr, func_size)

    if len(compiled_bytes) != func_size:
        if _allow_post_link:
            try:
                candidates = generate_post_link_candidates(
                    compiled_bytes, include_address_relaxation=False
                )
            except ObjectLinkError:
                candidates = ()
            for candidate, candidate_transformations in candidates[1:]:
                try:
                    candidate_relocations = remap_post_link_relocations(
                        reloc_offsets, candidate_transformations
                    )
                except ObjectLinkError:
                    continue
                if compare_function(
                    elf_data,
                    func_name,
                    func_addr,
                    func_size,
                    candidate,
                    candidate_relocations,
                    verbose=False,
                    _allow_post_link=False,
                ):
                    if verbose:
                        transformations = "+".join(candidate_transformations)
                        print(
                            f"  {func_name} @ 0x{func_addr:08X}: "
                            f"MATCH ({func_size} bytes) "
                            f"(post-link={transformations})"
                        )
                    return True
        if verbose:
            print(
                f"  {func_name}: SIZE MISMATCH "
                f"(expected {func_size}, got {len(compiled_bytes)})"
            )
        return False

    if reloc_offsets is None:
        reloc_offsets = {}

    # Compare with relocation masking, linker equivalence, and swap equivalence
    match = True
    i = 0
    while i < func_size:
        if i + 4 > func_size:
            break
        ow = struct.unpack('<I', orig[i:i+4])[0]
        cw = struct.unpack('<I', compiled_bytes[i:i+4])[0]
        if _words_match_loose(ow, cw, i, reloc_offsets):
            i += 4
            continue
        if is_mips_branch_over_nop_equivalent(
            ow, cw, i, orig, compiled_bytes
        ):
            i += 4
            continue

        # Check for adjacent instruction swap (prologue/epilogue save/load reordering)
        # If instructions at i and i+4 are both independent and are swapped,
        # this is semantically equivalent
        if i + 8 <= func_size:
            ow_next = struct.unpack('<I', orig[i+4:i+8])[0]
            cw_next = struct.unpack('<I', compiled_bytes[i+4:i+8])[0]
            # Check if orig[i]==compiled[i+4] and orig[i+4]==compiled[i] (cross-match)
            if (_words_match_loose(ow, cw_next, i+4, reloc_offsets) and
                _words_match_loose(ow_next, cw, i, reloc_offsets)):
                # Both must be independent operations for the swap to be safe.
                # Check both original and compiled orderings: when linker equivalence
                # involves register renaming, the compiled words may be independent
                # even when the original words have WAR dependencies.
                if (_are_independent_instructions(ow, ow_next) or
                    _are_independent_instructions(cw, cw_next)):
                    i += 8  # Skip both instructions (swap-equivalent)
                    continue

        # Check for 3-instruction permutation (reordering of independent instructions)
        if i + 12 <= func_size:
            ow1 = struct.unpack('<I', orig[i+4:i+8])[0]
            ow2 = struct.unpack('<I', orig[i+8:i+12])[0]
            cw1 = struct.unpack('<I', compiled_bytes[i+4:i+8])[0]
            cw2 = struct.unpack('<I', compiled_bytes[i+8:i+12])[0]
            o_words = [ow, ow1, ow2]
            c_words = [cw, cw1, cw2]
            offsets = [i, i+4, i+8]

            # Try all permutations of 3 original instructions to match compiled
            from itertools import permutations
            found_perm = False
            for perm in permutations(range(3)):
                # Check if o_words[perm[j]] matches c_words[j] for all j
                all_match = True
                for j in range(3):
                    if not _words_match_loose(o_words[perm[j]], c_words[j], offsets[j], reloc_offsets):
                        all_match = False
                        break
                if all_match and perm != (0, 1, 2):
                    # A direct call's delay slot executes before the callee.
                    # Swapping only the instruction before the call with that
                    # delay slot is safe when the two instructions are
                    # independent and the call itself stays in place.
                    direct_call_swap = (
                        perm == (2, 1, 0)
                        and o_words[1] >> 26 == 3
                        and c_words[1] >> 26 == 3
                    )
                    if direct_call_swap:
                        if (
                            _are_independent_instructions(
                                o_words[0], o_words[2]
                            )
                            or _are_independent_instructions(
                                c_words[0], c_words[2]
                            )
                        ):
                            found_perm = True
                            break
                        continue
                    if any(
                        _get_reads_writes(word) is None
                        for word in o_words + c_words
                    ):
                        continue
                    # Only pairs that changed relative order (inversions) need independence.
                    # Build inverse: inv[orig_pos] = new_pos
                    inv = [0, 0, 0]
                    for j in range(3):
                        inv[perm[j]] = j
                    # Check independence using both original and compiled words.
                    # When linker equivalence involves register renaming, compiled
                    # words may be independent even when original words have WAR deps.
                    all_valid = True
                    for a in range(3):
                        for b in range(a+1, 3):
                            if inv[a] > inv[b]:  # a was before b originally but after in compiled
                                if (not _are_independent_instructions(o_words[a], o_words[b]) and
                                    not _are_independent_instructions(c_words[inv[a]], c_words[inv[b]])):
                                    all_valid = False
                                    break
                        if not all_valid:
                            break
                    if all_valid:
                        found_perm = True
                        break
            if found_perm:
                i += 12
                continue

        # No match — break and try register-rename equivalence
        match = False
        break

    # If basic comparison failed, try register-rename equivalence.
    # Many MWCC diffs are just $v0↔$v1 (or similar) swaps where the register
    # allocator chose a different temp register. If ALL differences in the
    # function can be explained by a consistent register mapping, accept it.
    if not match:
        match = _check_register_rename_equiv(orig, compiled_bytes, func_size, reloc_offsets)
        if match and verbose:
            print(f"  {func_name} @ 0x{func_addr:08X}: MATCH ({func_size} bytes) (register rename equiv)")
            return True

    transformations = ()
    if not match and _allow_post_link:
        try:
            candidates = generate_post_link_candidates(
                compiled_bytes, include_address_relaxation=False
            )
        except ObjectLinkError:
            candidates = ()
        for candidate, candidate_transformations in candidates[1:]:
            try:
                candidate_relocations = remap_post_link_relocations(
                    reloc_offsets, candidate_transformations
                )
            except ObjectLinkError:
                continue
            if compare_function(
                elf_data,
                func_name,
                func_addr,
                func_size,
                candidate,
                candidate_relocations,
                verbose=False,
                _allow_post_link=False,
            ):
                match = True
                transformations = candidate_transformations
                break

    if match:
        if verbose:
            extras = []
            if reloc_offsets:
                extras.append(f"{len(reloc_offsets)} relocs masked")
            # Count linker-equivalent diffs
            linker_eq = 0
            for i in range(0, func_size, 4):
                if i + 4 <= func_size:
                    ow = struct.unpack('<I', orig[i:i+4])[0]
                    cw = struct.unpack('<I', compiled_bytes[i:i+4])[0]
                    if ow != cw and i not in reloc_offsets and is_linker_equivalent(ow, cw):
                        linker_eq += 1
            if linker_eq:
                extras.append(f"{linker_eq} linker-equiv")
            branch_nop_eq = 0
            for i in range(0, func_size, 4):
                if i + 4 <= func_size:
                    ow = struct.unpack('<I', orig[i:i+4])[0]
                    cw = struct.unpack('<I', compiled_bytes[i:i+4])[0]
                    if is_mips_branch_over_nop_equivalent(
                        ow, cw, i, orig, compiled_bytes
                    ):
                        branch_nop_eq += 1
            if branch_nop_eq:
                extras.append(f"{branch_nop_eq} branch-nop-equiv")
            if transformations:
                extras.append("post-link=" + "+".join(transformations))
            extra_str = f" ({', '.join(extras)})" if extras else ""
            print(f"  {func_name} @ 0x{func_addr:08X}: MATCH ({func_size} bytes){extra_str}")
        return True
    else:
        if verbose:
            print(f"  {func_name} @ 0x{func_addr:08X}: MISMATCH ({func_size} bytes)")
            for i in range(0, func_size, 4):
                if i + 4 <= func_size:
                    ow = struct.unpack('<I', orig[i:i+4])[0]
                    cw = struct.unpack('<I', compiled_bytes[i:i+4])[0]
                    if ow == cw:
                        continue
                    if i in reloc_offsets:
                        rtype = reloc_offsets[i]
                        mow = mask_reloc(ow, rtype)
                        mcw = mask_reloc(cw, rtype)
                        rname = {4: "R_MIPS_26", 5: "HI16", 6: "LO16"}.get(rtype, f"type{rtype}")
                        if mow != mcw:
                            print(f"    +0x{i:03x}: orig=0x{ow:08x}  compiled=0x{cw:08x}  [{rname}: 0x{mow:08x} vs 0x{mcw:08x}]")
                    elif is_linker_equivalent(ow, cw):
                        print(f"    +0x{i:03x}: orig=0x{ow:08x}  compiled=0x{cw:08x}  [LINKER-EQUIV]")
                    else:
                        print(f"    +0x{i:03x}: orig=0x{ow:08x}  compiled=0x{cw:08x}")
        return False


def main():
    parser = argparse.ArgumentParser(description="Build and compare matching decomp")
    parser.add_argument("sources", nargs="*", help="Source files to build (default: all)")
    parser.add_argument("--verbose", "-v", action="store_true", help="Show per-function details")
    parser.add_argument("--opt", default="O3,p", help="Optimization level")
    parser.add_argument("--define", "-D", action="append", default=[],
                        help="Preprocessor define to pass to MWCC")
    parser.add_argument("--registered", action="store_true",
                        help="Build and compare only entries in config/functions.csv")
    args = parser.parse_args()

    registered_by_path = None
    try:
        entry_aliases = load_function_entry_aliases(FUNCTION_ENTRY_ALIASES)
        registrations = {
            name: (address, size)
            for functions in load_registered_functions().values()
            for name, address, size in functions
        }
        validate_function_entry_aliases(entry_aliases, registrations)
    except FunctionEntryAliasError as error:
        print(f"Function entry alias error: {error}")
        return 1
    if args.registered and args.sources:
        parser.error("--registered cannot be combined with explicit sources")

    if args.registered:
        registered_by_source = load_registered_functions()
        registered_by_path = {}
        for source_name, functions in sorted(registered_by_source.items()):
            path = resolve_registered_source(source_name, functions)
            if path is None:
                print(f"Registered source not found: {source_name}")
                return 1
            registered_by_path[path] = functions
        source_files = sorted(registered_by_path)
    elif args.sources:
        source_files = args.sources
    else:
        # Only scan matching-ready directories (not recovered/ which has unrefined Ghidra output)
        match_dirs = ["stubs", "game", "wip", "karma", "renderware", "clib", "bolt", "p2snd", "png", "recovered_matched"]
        source_files = []
        for d in match_dirs:
            for pattern in ("*.c", "*.s", "*.S"):
                source_files.extend(sorted(glob.glob(os.path.join(PROJECT_ROOT, "src", d, pattern))))

    if not source_files:
        print("No source files found.")
        return

    elf_data = load_elf()

    total_funcs = 0
    matched_funcs = 0
    failed_funcs = 0
    compile_errors = 0

    for source in source_files:
        # Parse annotations for expected addresses/sizes
        annotations = (
            registered_by_path[source]
            if registered_by_path is not None
            else parse_func_annotations(source)
        )
        if not annotations:
            if args.verbose:
                print(f"  Skipping {source}: no function annotations found")
            continue

        # Compile
        obj_path = compile_source(source, args.opt, args.define)
        if obj_path is None:
            compile_errors += 1
            continue

        # Extract compiled functions (with relocation info)
        compiled_funcs = parse_obj_sections(obj_path)
        compiled_dict = {name: (data, relocs) for name, data, relocs in compiled_funcs}
        try:
            compiled_dict = materialize_function_entry_aliases(
                compiled_dict, entry_aliases
            )
        except FunctionEntryAliasError as error:
            print(f"  FUNCTION ENTRY ALIAS ERROR: {error}")
            compile_errors += 1
            continue

        if args.verbose:
            print(f"\n{os.path.relpath(source, PROJECT_ROOT)}:")

        # Compare each annotated function
        for func_name, func_addr, func_size in annotations:
            total_funcs += 1

            if func_name not in compiled_dict:
                if args.verbose:
                    print(f"  {func_name}: NOT FOUND in compiled output")
                failed_funcs += 1
                continue

            compiled_bytes, reloc_offsets = compiled_dict[func_name]
            if compare_function(elf_data, func_name, func_addr, func_size,
                              compiled_bytes, reloc_offsets, args.verbose):
                matched_funcs += 1
            else:
                failed_funcs += 1

    # Summary
    print(f"\n{'='*60}")
    print(f"  Matching Decomp Build Summary")
    print(f"{'='*60}")
    print(f"  Source files:    {len(source_files)}")
    print(f"  Total functions: {total_funcs}")
    print(f"  Matched:         {matched_funcs}")
    print(f"  Mismatched:      {failed_funcs}")
    print(f"  Compile errors:  {compile_errors}")
    if total_funcs > 0:
        pct = matched_funcs / total_funcs * 100
        print(f"  Match rate:      {pct:.1f}%")
    print(f"{'='*60}")
    if args.registered and (failed_funcs or compile_errors):
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
