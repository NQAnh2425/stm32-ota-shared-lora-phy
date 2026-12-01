# Shared Bare-Metal LoRa PHY Binary (STM32F103C8)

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

### Đặc điểm và yêu cầu (phiên bản ABI v1.0)
- **Không dùng RAM tĩnh (Zero `.data` / `.bss`):** Thư viện không sử dụng biến toàn cục hoặc biến tĩnh có trạng thái. Linker script khóa cứng `SIZEOF(.data) == 0` và `SIZEOF(.bss) == 0`. Mọi trạng thái hoạt động được lưu trong `lora_phy_context_t` (128 bytes) do phía gọi (caller) cấp phát.
- **Không phụ thuộc HAL / Startup:** Loại bỏ `.isr_vector`, `Reset_Handler` và thư viện STM32 HAL ở binary PHY để đảm bảo kích thước nhị phân tối giản và truy cập thanh ghi trực tiếp.

---

## 2. Cấu trúc project

### A. thư viện độc lập (`001_lora_phy` — `0x08004000`)

```text
001_lora_phy/
├── CMSIS/                          # Định nghĩa thanh ghi chuẩn ARM Cortex-M3
├── Config/
│   └── mcu.h                       # Cấu hình phần cứng và thanh ghi vi điều khiển
├── Core/
│   ├── Inc/
│   │   ├── stm32f103xb.h           # Định nghĩa địa chỉ thanh ghi ngoại vi STM32F103xB
│   │   ├── stm32f1xx.h             # Header tổng hợp dòng STM32F1xx
│   │   └── system_stm32f1xx.h      # Khai báo cấu hình hệ thống
│   └── Src/
│       └── main.c                  # Tệp nguồn khung project (không tham gia vào binary PHY)
├── LoRa_PHY/
│   ├── Inc/
│   │   └── lora_phy.h              # Header giao diện ABI dùng chung cho PHY và Bootloader/App
│   ├── Peripherals/
│   │   ├── Inc/                    # Khai báo và định nghĩa thanh ghi GPIO, RCC, SPI, TIM
│   │   │   ├── gpio_def.h
│   │   │   ├── gpio.h
│   │   │   ├── rcc_def.h
│   │   │   ├── rcc.h
│   │   │   ├── spi.h
│   │   │   └── tim.h
│   │   └── Src/                    # Driver mức thanh ghi (bare-metal) cho ngoại vi
│   │       ├── gpio.c
│   │       ├── rcc.c
│   │       ├── spi.c
│   │       └── tim.c
│   └── Src/
│       ├── lora_def.h              # Định nghĩa thanh ghi và hằng số chip LoRa SX1278
│       └── lora_phy_api.c          # Khai báo .phy_metadata, bảng .phy_api và cài đặt hàm PHY
├── 001 lora_phy Debug.launch       # Cấu hình nạp/debug standalone (tắt main breakpoint, Reset = None)
└── STM32F103C8TX_FLASH.ld          # Linker script khóa cứng vùng nhớ tại 0x08004000 (Zero RAM)
```

### B. application (`lora_phy_host_test` — `0x08000000`)

```text
lora_phy_host_test/
├── Core/
│   ├── Inc/
│   │   ├── lora_phy.h              # Bản sao header giao diện ABI từ 001_lora_phy
│   │   ├── lora.h                  # Khai báo hàm khởi tạo và giao tiếp LoRa tầng ứng dụng
│   │   ├── main.h                  # Định nghĩa chân phần cứng và cấu hình chung
│   │   ├── stm32f1xx_hal_conf.h    # Cấu hình thư viện HAL cho project kiểm thử (Host)
│   │   └── stm32f1xx_it.h          # Khai báo trình phục vụ ngắt
│   ├── Src/
│   │   ├── lora.c                  # Cài đặt lớp gọi/kiểm thử chức năng LoRa
│   │   ├── main.c                  # Chương trình chính kiểm tra Metadata và gọi API từ PHY
│   │   ├── stm32f1xx_hal_msp.c     # Khởi tạo ngoại vi mức thấp (MSP)
│   │   ├── stm32f1xx_it.c          # Xử lý ngắt hệ thống
│   │   └── system_stm32f1xx.c      # Cấu hình xung nhịp hệ thống (System Clock / PLL)
│   └── Startup/                    # Mã khởi động vi điều khiển (Startup assembly)
├── Drivers/                        # Thư viện CMSIS và STM32F1xx HAL Driver
├── lora_phy_host_test.ioc          # Tệp cấu hình chân và ngoại vi STM32CubeMX
└── STM32F103C8TX_FLASH.ld          # Linker script phân vùng bộ nhớ Flash cho Host
```

---

## 3. Cách sử dụng từ Bootloader / Application

1. Copy duy nhất tệp `LoRa_PHY/Inc/lora_phy.h` từ `001_lora_phy` vào thư mục `Core/Inc/` của project gọi (không biên dịch kèm mã nguồn lõi của `001_lora_phy`).
2. Kiểm tra tính hợp lệ của thư viện trên Flash tại `0x08004000` trước khi gọi hàm:

```c
#include "lora_phy.h"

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
CHECK LIST 02/12/2026:
- hoàn thành thư viện lora_phy, latency test: troubleshooting: lora_send timeout: lỗi do lỏng dây/ sụt nguồn (đọc Regopmode luôn trả về last_mode)
- firmware header embedded in application: chứa magic number, version, size, crc32
- tích hợp tool tính crc32 (python) trong project/002 application/tool: lưu ý khi tính bằng công cụ python crc32: FW size và crc = 0xffffffff, cần đồng bộ với cách tính crc32 trên vđk
- linker script cho application project: địa chỉ bắt đầu, kích thước, gắn FW header tại offset 0x140
- thử debug với entry point bất kỳ(cụ thể là tại slot A và slot B thay vì FLASH_BASE)
- OTA test (point to point, ACK): host esp32s3: đang lỗi crc32 liên tục chưa fix
