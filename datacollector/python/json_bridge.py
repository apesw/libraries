"""Translate JSON crawler records into a length-prefixed stream for C++."""

import json


def write_records(records, stream):
    """Write records as UTF-8 fields preceded by their byte lengths."""
    for record in records:
        for key in ("url", "title", "content", "source"):
            value = record[key]
            if not isinstance(value, str):
                raise ValueError(f"{key} must be a string")
            data = value.encode("utf-8")
            stream.write(str(len(data)).encode("ascii") + b"\n")
            stream.write(data)


def load_records(stream):
    """Read the JSON representation used by crawler integrations."""
    records = json.load(stream)
    if not isinstance(records, list) or not all(isinstance(item, dict) for item in records):
        raise ValueError("expected a JSON array of records")
    return records
