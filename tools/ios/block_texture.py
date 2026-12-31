"""Build GPU-native mip chains with Xcode's texture converter."""

from struct import unpack_from
import subprocess


def compress(folder, image, index, block=6, levels=None):
    """Yield complete ASTC mip levels, omitting KTX metadata."""
    if block not in (4, 6) or image.mode not in ("RGB", "RGBA"):
        raise ValueError("Unsupported ASTC sheet")
    fmt = 0x93B4 if block == 6 else 0x93B0
    levels = levels or max(image.size).bit_length()
    alpha = "Preserve" if image.mode == "RGBA" else "Ignore"
    quality = "Highest" if block == 4 else "Production"
    src, dst = folder / f"layer{index}.png", folder / f"layer{index}.ktx"
    image.save(src, compress_level=2)
    subprocess.run(
        [
            "xcrun",
            "textureconverter",
            f"--compression_format=ASTC{block}x{block}",
            f"--alpha_mode={alpha}",
            "--mipmap_filter=Box",
            f"--compression_quality={quality}",
            f"--max_mipmaps={levels}",
            "--output=" + str(dst),
            str(src),
        ],
        check=True,
    )
    data = dst.read_bytes()
    # Only validated blocks go into the app, with no compressor metadata.
    if data[:12] != b"\xabKTX 11\xbb\r\n\x1a\n":
        raise ValueError("Expected KTX v1")
    header = unpack_from("<13I", data, 12)
    if header[:11] != (0x04030201, 0, 1, 0, fmt, 0x1908, *image.size, 0, 0, 1):
        raise ValueError(f"Unexpected texture header {header}")
    count, extra = header[11:]
    offset = 64 + extra
    w, h = image.size
    if count != levels:
        raise ValueError("Incomplete mip chain")
    for _ in range(count):
        size = unpack_from("<I", data, offset)[0]
        offset += 4
        expected = ((w + block - 1) // block) * ((h + block - 1) // block) * 16
        if size != expected or offset + size > len(data):
            raise ValueError(f"Bad image mip {w} x {h}")
        yield data[offset : offset + size]
        offset += size
        w, h = max(w // 2, 1), max(h // 2, 1)
    if offset != len(data):
        raise ValueError("Trailing ASTC bytes")
