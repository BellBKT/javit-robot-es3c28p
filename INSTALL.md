# คู่มือติดตั้งและแฟลชเฟิร์มแวร์ JAVIT MARK-S31 (`ESP32-S31-WROOM-1-N16R16V`)

เอกสารนี้อธิบายขั้นตอนติดตั้งตั้งแต่ได้รับบอร์ด 7 นิ้ว `1024×600` จาก AliExpress จนถึงแฟลชเฟิร์มแวร์ลงบอร์ดจริงครับ

---

## ขั้นที่ 1: เตรียมเครื่องมือบนคอมพิวเตอร์
1. ติดตั้ง **ESP-IDF v6.1 ขึ้นไป** (พร้อม RISC-V Toolchain และ `esptool >= 5.3`) จาก [Espressif ESP-IDF Installer](https://dl.espressif.com/dl/esp-idf/)
2. โคลนสาขา `esp32s31` โดยเฉพาะ (แยกขาดจากเฟิร์มแวร์ `ES3C28P` เดิม):
   ```bash
   git clone -b esp32s31 --single-branch https://github.com/BellBKT/javit-robot-es3c28p.git javit-robot-esp32s31
   cd javit-robot-esp32s31
   ```

## ขั้นที่ 2: กรอกขา GPIO จริงจากเอกสารร้านค้า (สำคัญมาก!)
1. เปิดไฟล์ `components/board/include/board_pins.h`
2. กรอกหมายเลขขา GPIO ตาม Schematic / Demo Code ของบอร์ดที่ได้รับ:
   - บัสจอ `1024×600` (`kLcdBusType`, `kPinLcdBl`, `kPinLcdRst`, ขา RGB หรือ MIPI-DSI)
   - ทัชสกรีน I2C (`kPinI2cSda`, `kPinI2cScl`, `kPinTouchInt`, `kPinTouchRst`, `kTouchI2cAddr`)
   - ระบบเสียง I2S ไมโครโฟนคู่ (`kPinI2sMclk`, `kPinI2sBclk`, `kPinI2sWs`, `kPinI2sDout`, `kPinI2sDin`, `kPinAmpEn`)
   - การ์ด SD (`kPinSdClk`, `kPinSdCmd`, `kPinSdD0..D3`)
   - พอร์ต LAN 100Mbps (`kPinEthMdc`, `kPinEthMdio`, `kPinEthPhyRst`)
3. เปลี่ยนบรรทัด `#define JAVIT_BOARD_PINS_VERIFIED 0` เป็น `1`

## ขั้นที่ 3: เตรียมไฟล์บนการ์ด SD (FAT32)
คัดลอกโฟลเดอร์ `sdcard/` ลงบนการ์ด MicroSD แล้วตั้งค่า:
- `/sdcard/agent/tuya.json` (คัดลอกจาก `tuya.example.json` แล้วใส่ Tuya Access ID / Secret / Device ID)
- `/sdcard/agent/cameras.json` (คัดลอกจาก `cameras.example.json` แล้วใส่ IP กล้อง HiLook/Hikvision/Reolink)
- `/sdcard/javit/lineart.565` (โหมด Classic สำรอง)
- `/sdcard/javit_s31/` (ไฟล์แอนิเมชัน 8 ท่า: `idle`, `listening`, `thinking`, `speaking`, `wave`, `angry`, `sleepy`, `combat`)

## ขั้นที่ 4: คอมไพล์ รวมไฟล์เดียว และแฟลชลงบอร์ด `ESP32-S31`
เปิด **ESP-IDF PowerShell / Command Prompt** แล้วรัน:
```bash
idf.py set-target esp32s31
idf.py build
idf.py merge-bin -o build/javit-esp32s31-factory.bin
idf.py -p COMx flash monitor
```
*(เปลี่ยน `COMx` เป็นหมายเลขพอร์ต USB ของบอร์ด `ESP32-S31` ใน Device Manager)*

หรือหากดาวน์โหลดไฟล์ **`javit-esp32s31-factory.bin`** จากแท็บ **GitHub Actions** มาแฟลชเอง ให้เลือกไฟล์เดียว **`javit-esp32s31-factory.bin`** ที่ตำแหน่ง **`0x0000`** (ชิป `esp32s31`) ได้เลยครับ!

---

## ทดลองดูหน้าจอ Stark HUD 1024×600 + 3D 8 ท่าบนคอมพิวเตอร์ (ไม่ต้องมีบอร์ด)
ดับเบิลคลิกไฟล์ `tools/ui_preview/start_preview.bat` แล้วเปิดเบราว์เซอร์ที่:
- `http://localhost:8080/tools/ui_preview/index.html` (แดชบอร์ด Stark HUD 1024×600)
- `http://localhost:8080/tools/ui_preview/studio3d.html` (สตูดิโอ 3D Motion Capture 8 ท่า)
