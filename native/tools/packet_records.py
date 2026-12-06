"""Small, shared PC-side helpers for the existing typed packet records."""
from pathlib import Path
import struct


def encoded(value):
    if type(value) is int:
        return ("i%d:" % value).encode("ascii")
    if isinstance(value, str):
        raw=value.encode("ascii")
        return ("s%d:" % len(raw)).encode("ascii")+raw
    return ("t%d:" % len(value)).encode("ascii")+b"".join(encoded(v) for v in value)


def checksum(data):
    result=2166136261
    for byte in data:
        result=((result^byte)*16777619)&0xffffffff
    return result


def fixed(records, width):
    result=[]
    for row in records:
        raw=encoded(row)
        if len(raw)>width:
            raise ValueError("Metadata record exceeds its fixed width")
        result.append(raw.ljust(width,b" "))
    return b"".join(result)


def text_metadata(index, tag, start, length, crc):
    metadata=struct.pack(">4I",index,start,length,crc)+tag.encode("ascii")
    return tag,start,length,crc,checksum(metadata)


def write_changed(path, data):
    path=Path(path)
    if not path.exists() or path.read_bytes()!=data:
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_bytes(data)
