# lora_phy — Shared Bare-Metal LoRa PHY Binary (STM32F103C8)

Thư viện tầng vật lý (PHY) viết theo hướng bare-metal, được biên dịch thành tệp nhị phân độc lập (`.bin` / `.elf`) và đặt tại vùng nhớ Flash cố định trên **STM32F103C8Tx**. 

Kiến trúc này cho phép cả **Bootloader** và **Application** dùng chung một bộ driver điều khiển module LoRa SX1278 thông qua bảng con trỏ hàm (ABI) cố định mà không cần biên dịch trùng lặp mã nguồn hay xung đột vùng nhớ RAM.

---

## 1. Phân vùng bộ nhớ (Flash Memory Layout)

Thư viện được cấp phát cố định **8 KB** tại địa chỉ `0x08004000` (tách biệt với Bootloader ở `0x08000000` và Application ở `0x08006000`):

| Địa chỉ Flash | Offset | Kích thước | Section | Mô tả |
| :--- | :--- | :--- | :--- | :--- |
| `0x08004000` – `0x0800401F` | `0x00` | 32 Bytes | `.phy_metadata` | Header định danh (`Magic: 0x4C505859` - `"LPXY"`), phiên bản ABI, kích thước binary, CRC32 |
| `0x08004020` – `0x0800405F` | `0x20` | 64 Bytes | `.phy_api` | Bảng con trỏ hàm giao diện (`lora_phy_api_t`) |
| `0x08004060` – `0x08005FFF` | `0x60` | ~8 KB | `.text`, `.rodata` | Mã máy thực thi và hằng số của thư viện |

### Ràng buộc kiến trúc (ABI v1.0)
* **Không dùng RAM tĩnh (Zero `.data` / `.bss`):** Thư viện không sử dụng biến toàn cục hoặc biến tĩnh có trạng thái. Linker script khóa cứng `SIZEOF(.data) == 0` và `SIZEOF(.bss) == 0`. Mọi trạng thái hoạt động được lưu trong `lora_phy_context_t` (128 bytes) do phía gọi (caller) cấp phát.
* **Không phụ thuộc HAL / Startup:** Loại bỏ `.isr_vector`, `Reset_Handler` và thư viện STM32 HAL để đảm bảo kích thước nhị phân tối giản và truy cập thanh ghi trực tiếp.

---

## 2. Trạng thái triển khai hiện tại

### Đã hoàn thành & Kiểm thử
* [x] **Định nghĩa giao diện ABI (`lora_phy_interface.h`):** Hoàn thiện cấu trúc Metadata, bảng API (`lora_phy_api_t`), cấu trúc cấu hình (`lora_phy_config_t`), context (`lora_phy_context_t`) và bộ định nghĩa thanh ghi SX1278.
* [x] **Tùy chỉnh Linker Script (`STM32F103C8TX_FLASH.ld`):** Cố định vị trí `.phy_metadata` tại `0x08004000`, `.phy_api` tại `0x08004020` và xuất tệp nhị phân thuần `lora_phy.bin`.
* [x] **Bộ hàm kiểm thử ABI (`LORA_PHY_TEST_API`):** Triển khai các hàm bare-metal điều khiển LED PC13 và kiểm tra giá trị trả về để xác minh cơ chế gọi hàm xuyên vùng nhớ:
  * `test_func1(state)`: Bật/tắt LED PC13 qua thanh ghi `RCC` và `GPIOC`.
  * `test_func2(count)`: Nháy LED PC13 theo số lần chỉ định.
  * `test_func3()`: Trả về hằng số kiểm tra `0x12345678UL`.
* [x] **Kiểm thử độc lập từ Host Project:** Đã xác minh việc nạp song song `lora_phy.elf` (`0x08004000`) và project kiểm thử (`0x08000000`), kiểm tra `MAGIC` và gọi thành công toàn bộ bảng hàm test.

### Đang phát triển (Chưa triển khai)
* [ ] Các hàm giao tiếp SPI và điều khiển SX1278 (`reset`, `init`, `set_mode`, `read_regs`, `write_regs`, `send`, `receive_start`, `receive`, `get_rssi`, `get_crc_error`, `get_irq_flags`) hiện đang gán `NULL`.
* [ ] Script post-build tự động tính và ghi đè giá trị `crc32` vào vùng `.phy_metadata` của tệp `lora_phy.bin`.

---

## 3. Cấu trúc tệp chính

```text
lora_phy/
├── Inc/
│   ├── lora_phy_interface.h    # Header dùng chung cho cả lora_phy và Bootloader/App
│   └── lora_phy_api.c          # Khai báo metadata, bảng API và cài đặt hàm bare-metal
└── STM32F103C8TX_FLASH.ld      # Linker script phân vùng cố định tại 0x08004000
```

---

## 4. Cách sử dụng từ Bootloader / Application

1. Copy duy nhất tệp `lora_phy_interface.h` vào project gọi (không biên dịch kèm `lora_phy_api.c`).
2. Kiểm tra tính hợp lệ của thư viện trên Flash trước khi gọi hàm:

```c
#include "lora_phy_interface.h"

void app_check_phy(void)
{
    if ((LORA_PHY_METADATA->magic == LORA_PHY_MAGIC) &&
        (LORA_PHY_METADATA->abi_major == LORA_PHY_ABI_MAJOR))
    {
        const lora_phy_api_t *phy = LORA_PHY_API;

        if (phy->test_func3() == 0x12345678UL)
        {
            phy->test_func2(2U); /* Gọi thành công hàm trong lora_phy */
        }
    }
}
```
