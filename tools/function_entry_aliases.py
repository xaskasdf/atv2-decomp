#!/usr/bin/env python3
"""Load and validate callable entries that share an owning function body."""

import csv
from dataclasses import dataclass
from pathlib import Path


class FunctionEntryAliasError(ValueError):
    """Raised when a shared function entry violates the inventory contract."""


@dataclass(frozen=True)
class FunctionEntryAlias:
    name: str
    owner: str
    offset: int
    size: int
    evidence: str = ""


def load_function_entry_aliases(path):
    """Read alias name, owner name, owner-relative offset, size, and evidence."""
    aliases = []
    names = set()
    try:
        with Path(path).open(newline="", encoding="utf-8") as source:
            for line_number, row in enumerate(csv.reader(source), 1):
                if (
                    not row
                    or not row[0].strip()
                    or row[0].lstrip().startswith("#")
                ):
                    continue
                if len(row) < 4:
                    raise FunctionEntryAliasError(
                        f"{path}:{line_number}: expected at least 4 columns"
                    )
                name = row[0].strip()
                owner = row[1].strip()
                try:
                    offset = int(row[2].strip(), 0)
                    size = int(row[3].strip(), 0)
                except ValueError as error:
                    raise FunctionEntryAliasError(
                        f"{path}:{line_number}: invalid offset or size"
                    ) from error
                evidence = row[4].strip() if len(row) >= 5 else ""
                if not owner or name == owner:
                    raise FunctionEntryAliasError(
                        f"{path}:{line_number}: invalid alias owner"
                    )
                if offset <= 0 or size <= 0 or offset & 3 or size & 3:
                    raise FunctionEntryAliasError(
                        f"{path}:{line_number}: alias bounds must be aligned "
                        "and positive"
                    )
                if name in names:
                    raise FunctionEntryAliasError(
                        f"{path}:{line_number}: duplicate alias name: {name}"
                    )
                names.add(name)
                aliases.append(
                    FunctionEntryAlias(name, owner, offset, size, evidence)
                )
    except OSError as error:
        raise FunctionEntryAliasError(
            f"cannot read entry aliases {path}: {error}"
        ) from error
    return tuple(aliases)


def validate_function_entry_aliases(aliases, registrations):
    """Require every alias to be an exact, contained inventory view."""
    owner_offsets = set()
    for alias in aliases:
        owner_bounds = registrations.get(alias.owner)
        alias_bounds = registrations.get(alias.name)
        if owner_bounds is None:
            raise FunctionEntryAliasError(
                f"entry alias owner is not registered: {alias.owner}"
            )
        if alias_bounds is None:
            raise FunctionEntryAliasError(
                f"entry alias is not registered: {alias.name}"
            )
        owner_address, owner_size = owner_bounds
        alias_address, alias_size = alias_bounds
        if alias_address != owner_address + alias.offset:
            raise FunctionEntryAliasError(
                f"entry alias address disagrees with owner: {alias.name}"
            )
        if alias_size != alias.size:
            raise FunctionEntryAliasError(
                f"entry alias size disagrees with inventory: {alias.name}"
            )
        if alias.offset + alias.size > owner_size:
            raise FunctionEntryAliasError(
                f"entry alias exceeds owner body: {alias.name}"
            )
        owner_offset = (alias.owner, alias.offset)
        if owner_offset in owner_offsets:
            raise FunctionEntryAliasError(
                f"duplicate owner entry offset: {alias.name}"
            )
        owner_offsets.add(owner_offset)
    return tuple(aliases)


def materialize_function_entry_aliases(compiled, aliases):
    """Add compiled alias views by slicing owner bytes and relocations."""
    expanded = dict(compiled)
    for alias in aliases:
        owner = compiled.get(alias.owner)
        if owner is None:
            continue
        if alias.name in compiled:
            raise FunctionEntryAliasError(
                f"entry alias has an independent object symbol: {alias.name}"
            )
        data, relocations = owner
        end = alias.offset + alias.size
        if end > len(data):
            raise FunctionEntryAliasError(
                f"compiled owner is too small for entry alias: {alias.name}"
            )
        alias_relocations = {
            offset - alias.offset: relocation_type
            for offset, relocation_type in relocations.items()
            if alias.offset <= offset < end
        }
        expanded[alias.name] = (
            data[alias.offset:end],
            alias_relocations,
        )
    return expanded
