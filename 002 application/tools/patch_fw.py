
import sys
import struct
import zlib
from pathlib import Path

HEADER_OFFSET = 0x140

# Offset của 2 field bên trong header
FW_SIZE_OFFSET = HEADER_OFFSET + 8
FW_CRC_OFFSET  = HEADER_OFFSET + 12

def patch_firmware(bin_path):

    path = Path(bin_path)
    data = bytearray(path.read_bytes())

    if len(data) < HEADER_OFFSET + 16:
        raise ValueError("Firmware BIN quá nhỏ, không chứa header!")

    # 1. Firmware size = kích thước file BIN thực tế
    fw_size = len(data)

    # 2. Điền fw_size trước
    struct.pack_into("<I", data, FW_SIZE_OFFSET, fw_size)

    # 3. Đưa CRC field về giá trị trung hòa 0xFFFFFFFF
    struct.pack_into("<I", data, FW_CRC_OFFSET, 0xFFFFFFFF)

    # 4. Tính CRC32 trên toàn bộ image
    fw_crc = zlib.crc32(data) & 0xFFFFFFFF

    # 5. Ghi CRC32 vào header
    struct.pack_into("<I", data, FW_CRC_OFFSET, fw_crc)

    # 6. Ghi file BIN sau khi patch
    path.write_bytes(data)

    print("------------------------------------")
    print(f"Firmware : {path}")
    print(f"Size     : {fw_size} bytes")
    print(f"CRC32    : 0x{fw_crc:08X}")
    print("------------------------------------")

if __name__ == "__main__":
    if len(sys.argv) != 2:
        print("Usage: python patch_fw.py <firmware.bin>")
        sys.exit(1)

    patch_firmware(sys.argv[1])
