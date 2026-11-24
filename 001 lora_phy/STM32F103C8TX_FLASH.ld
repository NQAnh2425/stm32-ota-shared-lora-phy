/* Linker script for lora_phy shared binary (STM32F103C8Tx) */

/* Đặt điểm neo chính là bảng API để tránh bị --gc-sections xóa */
ENTRY(lora_phy_api)

MEMORY
{
  RAM   (xrw) : ORIGIN = 0x20000000, LENGTH = 20K
  FLASH (rx)  : ORIGIN = 0x08004000, LENGTH = 8K
}

SECTIONS
{
  /* 1. Metadata Header: 0x08004000 - 0x0800401F (32 bytes) */
  .phy_metadata :
  {
    . = ALIGN(4);
    KEEP(*(.lora_phy_metadata))
    ASSERT((. - ORIGIN(FLASH)) <= 0x20, "Error: .lora_phy_metadata exceeds 32 bytes (0x20)");
    . = ORIGIN(FLASH) + 0x20;
  } >FLASH

  /* 2. API Function Table: cố định tại 0x08004020 */
  .phy_api :
  {
    . = ALIGN(4);
    KEEP(*(.lora_phy_api_table))
    . = ALIGN(4);
  } >FLASH

  /* 3. Mã thực thi (.text) */
  .text :
  {
    . = ALIGN(4);
    *(.text)
    *(.text*)
    *(.glue_7)
    *(.glue_7t)
    . = ALIGN(4);
    _etext = .;
  } >FLASH

  /* 4. Hằng số (.rodata) */
  .rodata :
  {
    . = ALIGN(4);
    *(.rodata)
    *(.rodata*)
    . = ALIGN(4);
  } >FLASH

  /* Tổng kích thước file nhị phân (dùng cho trường image_size trong metadata) */
  _lora_phy_image_size = . - ORIGIN(FLASH);

  /* 5. Khóa cứng không cho phép dùng biến tĩnh/toàn cục trên RAM */
  .data :
  {
    *(.data)
    *(.data*)
    *(.RamFunc)
    *(.RamFunc*)
  } >RAM AT> FLASH
  ASSERT(SIZEOF(.data) == 0, "Error: lora_phy must not use initialized .data RAM")

  .bss :
  {
    *(.bss)
    *(.bss*)
    *(COMMON)
  } >RAM
  ASSERT(SIZEOF(.bss) == 0, "Error: lora_phy must not use uninitialized .bss RAM")

  /* Loại bỏ các section thừa của ứng dụng thông thường */
  /DISCARD/ :
  {
    *(.isr_vector)
    *(.ARM.extab* .gnu.linkonce.armextab.*)
    *(.ARM.exidx*)
    *(.init*)
    *(.fini*)
    *(.eh_frame)
    libc.a ( * )
    libm.a ( * )
  }

  .ARM.attributes 0 : { *(.ARM.attributes) }
}