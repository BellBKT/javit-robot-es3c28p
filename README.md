# JAVIT AI — ศูนย์รวมเฟิร์มแวร์พร้อมใช้งานและคู่มือแต่ละเวอร์ชัน

เลือกดาวน์โหลดเฟิร์มแวร์ที่ผ่านการทดสอบและพร้อมใช้งานจริงได้จากหน้า **[Releases](https://github.com/BellBKT/javit-robot-es3c28p/releases)** ตามตารางนี้ครับ:

| # | อุปกรณ์ / เวอร์ชัน | สาขา (Branch) | ไฟล์พร้อมแฟลชในหน้า Releases | ตำแหน่งแฟลช | คู่มือ & แผนผังต่อสาย |
|---|---|---|---|---|---|
| **1** | **บอร์ดหลัก 2.8" (`ES3C28P` จอแนวตั้ง) + แอป Android** (`v4.9.41-main`) | [`main`](https://github.com/BellBKT/javit-robot-es3c28p/tree/main) (`firmware/`) | • `JAVIT-main-es3c28p-s3p-app.bin` *(อัปเดตไม่ล้างค่า)*<br>• `JAVIT-main-es3c28p-s3p-factory.bin` *(แฟลชครั้งแรก)*<br>• `JAVIT-Mobile-Companion.apk` *(แอป Android)* | `0x10000` *(app)*<br>`0x0` *(factory)* | [ดูคู่มือด้านล่าง](#คู่มือบอร์ดหลัก-28-es3c28p-v4941-main) |
| **2A** | **บอร์ดลูกไร้สาย (`ESP32-S3 Super Mini`) รุ่นมาตรฐาน** (`satellite-v0.4.2`) | [`main`](https://github.com/BellBKT/javit-robot-es3c28p/tree/main/javit-satellite) (`javit-satellite/`) | • `JAVIT-satellite-v0.4.2-factory.bin` *(ครั้งแรก)*<br>• `JAVIT-satellite-v0.4.2-app.bin` *(อัปเดต)* | `0x0` *(factory)*<br>`0x10000` *(app)* | [คู่มือต่อสายบอร์ดลูก](javit-satellite/README.md) |
| **2B** | **บอร์ดลูกไร้สาย + จอ OLED 0.96" (`SSD1306` + เสียงลื่น + หรี่แสงกลางคืน 10%)** (`satellite-v0.5.2`) *(แนะนำ)* | [`main`](https://github.com/BellBKT/javit-robot-es3c28p/tree/main/javit-satellite) (`javit-satellite/`) | • `JAVIT-satellite-v0.5.2-factory.bin` *(ครั้งแรก)*<br>• `JAVIT-satellite-v0.5.2-app.bin` *(อัปเดต)*<br>• `JAVIT-satellite-v0.5.2-README.md` *(คู่มือ)* | `0x0` *(factory)*<br>`0x10000` *(app)* | [คู่มือต่อสายบอร์ดลูก + OLED](javit-satellite/README.md) |
| **3** | **บอร์ดใหม่ 7" (`ESP32-S31` 1024×600 แนวนอน)** (`v1.4.0-s31`) | [`esp32s31`](https://github.com/BellBKT/javit-robot-es3c28p/tree/esp32s31) | • `JAVIT-factory-esp32s31.bin` *(ครั้งแรก)*<br>• `JAVIT-app-esp32s31.bin` *(อัปเดต)*<br>• `JAVIT-sdcard-esp32s31.zip` *(แตกซิปใส่ SD)* | `0x0` *(ชิป `esp32s31`)* | [คู่มือติดตั้ง ESP32-S31](https://github.com/BellBKT/javit-robot-es3c28p/blob/esp32s31/INSTALL.md) |

---

## คู่มือบอร์ดหลัก 2.8" (`ES3C28P` — `v4.9.41-main`)
- **รวมฟีเจอร์ครบในไฟล์เดียว**:
  - รองรับบอร์ดลูกไร้สาย (`SatelliteLink` UDP พอร์ต `47810`) และแอปมือถือ Android (`CompanionLink` TCP/UDP พอร์ต `47820`)
  - คำสั่งเสียงเปลี่ยนหน้าหลัก **`โหมดหุ่นยนต์ (Robot GIF) ↔ โหมดคลาสสิค (Line-art)`** (สั่งได้จากทั้งบอร์ดหลักและบอร์ดลูก)
  - ระบบความจำระยะยาวบน SD Card พร้อมไฟล์สำรอง `.bak` + ถามยืนยันก่อนเขียนทับ
  - แก้ตัวหนังสือล้นจอแนวตั้ง 240×320 ครบทุกหน้า + ระบบ Name Gate กันเสียง TV
- **SD Card**: วางโฟลเดอร์ `javit/` (`idle.gif` และท่าต่าง ๆ + `lineart.565`) ไว้หน้าแรกของการ์ด MicroSD (FAT32)
- **วิธีแฟลช**: ใช้ `ESP32-AI FLASHER` หรือ `esptool --chip esp32s3 -p COMx -b 921600 write-flash 0x10000 JAVIT-main-es3c28p-s3p-app.bin`

## โครงสร้างสาขา (Branch) — เหลือแค่ 2 สาขา
- **`main`** — บอร์ดหลัก 2.8" `ES3C28P` + บอร์ดลูก `javit-satellite` (`v0.4.2` / `v0.5.0 OLED`) + แอปมือถือ `mobile-companion`
- **`esp32s31`** — โปรเจกต์แยกสำหรับบอร์ดใหม่ 7" `GUITION JC1060F570C` (`ESP32-S31`, LVGL ไทย + Iron Man + EQ 15 แบนด์ + Tuya + CCTV)

ต่อยอดจาก **PersonalAIBot-ESP32 โดย [skyliner2008](https://github.com/skyliner2008)** (ดู [CREDITS.md](CREDITS.md))
