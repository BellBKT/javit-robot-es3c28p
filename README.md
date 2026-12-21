# JAVIT Robot Firmware — ESP32-S31 (1024×600 Landscape)

เฟิร์มแวร์แยกต่างหากสำหรับบอร์ดพัฒนา **`ESP32-S31-WROOM-1-N16R16V`** พร้อมจอ IPS สัมผัสความละเอียด **1024×600 แนวนอน (Landscape)**

## สเปกเป้าหมาย
- **ชิป:** ESP32-S31 (32-bit Dual-Core RISC-V สูงสุด 320 MHz + ULP-RISC-V)
- **หน่วยความจำ:** 16 MB Flash (Quad SPI), 16 MB PSRAM (Octal SPI), 512 KB SRAM
- **ตัวเร่งฮาร์ดแวร์:** JPEG Codec, Pixel Processing Accelerator (`PPA`), Audio Sample Rate Converter (`ASRC`), ไมโครโฟนคู่ในตัว
- **จอภาพ:** 7 นิ้ว IPS Capacitive Touch 1024×600 แนวนอน
- **เครือข่าย:** Wi-Fi 6 (802.11ax), Bluetooth, IEEE 802.15.4 (Zigbee/Thread), Ethernet 100 Mbps
- **เฟรมเวิร์ก:** ESP-IDF v6.1+ (`esptool >= 5.3`)

## โครงสร้างโปรเจกต์
```
javit-robot-esp32s31/
├── CMakeLists.txt
├── sdkconfig.defaults         # ตั้งค่า 16MB Flash, 16MB Octal PSRAM, 320MHz, Wi-Fi 6
├── partitions.csv             # ตารางพาร์ทิชัน 16MB (Dual OTA 4.5MB x 2 + model + storage)
├── main/
│   ├── CMakeLists.txt
│   └── app_main.cpp           # จุดเริ่มต้นระบบและสร้าง Task แยกคอร์
├── components/
│   ├── board/                 # ชั้นฮาร์ดแวร์ (HAL) และ board_pins.h (รอ Pinout จากผู้ขาย)
│   ├── core/                  # สมอง JAVIT: Settings, MemoryStore (.bak), AgentSession, AgentTools
│   └── ui/                    # ระบบหน้าจอ 1024×600 (Full Face ↔ Split Dashboard, Robot ↔ Classic)
└── tools/
    └── ui_preview/
        └── index.html         # ตัวจำลองหน้าจอ 1024×600 บนเบราว์เซอร์ (เปิดดูได้ทันที)
```

## โหมดหน้าจอหลัก 1024×600 แนวนอน
1. **โหมดเต็มจอ (`Full Face`):** หุ่นยนต์ JAVIT เคลื่อนไหวเต็มจอ 1024×600 + แถบซับไตเติลโปร่งแสงด้านล่าง
2. **โหมดแดชบอร์ด 2 ฝั่ง (`Split Dashboard`):** ฝั่งซ้าย (560×600) หุ่นยนต์ JAVIT เคลื่อนไหว, ฝั่งขวา (464×600) เวลา สภาพอากาศ สถานะระบบ ซับไตเติล และการ์ดข้อมูล
3. รองรับการสลับ **Robot Mode (GIF/MJPEG)** ↔ **Classic Mode (LineArt)** ทั้งจากปุ่มบนหน้าจอและคำสั่งเสียง

## ขั้นตอนก่อนแฟลชลงบอร์ดจริง (เมื่อได้รับบอร์ดแล้ว)
1. ขอเอกสาร **Schematic / Pinout / Demo Code** จากร้านค้า AliExpress
2. กรอกหมายเลขขา GPIO จริงลงใน `components/board/include/board_pins.h` และเปลี่ยน `JAVIT_BOARD_PINS_VERIFIED` จาก `0` เป็น `1`
3. ติดตั้ง ESP-IDF v6.1+ แล้วสั่งคอมไพล์:
   ```bash
   idf.py set-target esp32s31
   idf.py build
   idf.py -p COMx flash monitor
   ```
