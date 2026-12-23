# JAVIT AI — ศูนย์รวมเฟิร์มแวร์พร้อมใช้งาน (จัดระเบียบเหลือ 3 ชุดหลัก)

เลือกดาวน์โหลดเฟิร์มแวร์ที่ผ่านการทดสอบและพร้อมใช้งานจริงได้จากหน้า **[Releases](https://github.com/BellBKT/javit-robot-es3c28p/releases)** ตามตารางนี้ครับ:

| # | อุปกรณ์ | สาขา (Branch) | ไฟล์พร้อมแฟลชในหน้า Releases | ตำแหน่งแฟลช |
|---|---|---|---|---|
| **1** | **บอร์ดหลัก 2.8" (`ES3C28P` จอแนวตั้ง) + แอป Android** | [`main`](https://github.com/BellBKT/javit-robot-es3c28p/tree/main) (`firmware/`) | **`JAVIT-main-es3c28p-s3p-app.bin`** *(อัปเดตไม่ล้างค่า)*<br>**`JAVIT-main-es3c28p-s3p-factory.bin`** *(แฟลชครั้งแรก)*<br>**`JAVIT-Mobile-Companion.apk`** *(แอปมือถือ)* | `0x10000` *(app)*<br>`0x0` *(factory)* |
| **2** | **บอร์ดลูกไร้สาย (`ESP32-S3 Super Mini` 4MB/2MB)** | [`main`](https://github.com/BellBKT/javit-robot-es3c28p/tree/main/javit-satellite) (`javit-satellite/`) | **`JAVIT-satellite-v0.4.2-factory.bin`** *(แฟลชครั้งแรก)*<br>**`JAVIT-satellite-v0.4.2-app.bin`** *(อัปเดตไม่ล้าง Wi-Fi)* | `0x0` *(factory)*<br>`0x10000` *(app)* |
| **3** | **บอร์ดใหม่ 7" (`ESP32-S31` 1024×600 แนวนอน)** | [`esp32s31`](https://github.com/BellBKT/javit-robot-es3c28p/tree/esp32s31) | **`JAVIT-factory-esp32s31.bin`** *(แฟลชครั้งแรก)*<br>**`JAVIT-sdcard-esp32s31.zip`** *(แตกซิปใส่ SD)* | `0x0` *(ชิป `esp32s31`)* |

---

## โครงสร้างสาขา (Branch) — เหลือแค่ 2 สาขา
- **`main`** — บอร์ดหลัก 2.8" `ES3C28P` (รวม Satellite + Companion + Robot/Classic + Memory `.bak` + จอแนวตั้ง) + บอร์ดลูก `javit-satellite` + แอปมือถือ `mobile-companion`
- **`esp32s31`** — โปรเจกต์แยกสำหรับบอร์ดใหม่ 7" `GUITION JC1060F570C` (`ESP32-S31`, LVGL ไทย + Iron Man + EQ 15 แบนด์ + Tuya + CCTV)

ต่อยอดจาก **PersonalAIBot-ESP32 โดย [skyliner2008](https://github.com/skyliner2008)** (ดู [CREDITS.md](CREDITS.md))
