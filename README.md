# JAVIT AI (ES3C28P)

ต่อยอดจาก **PersonalAIBot-ESP32 โดย [skyliner2008](https://github.com/skyliner2008)** ดูรายละเอียดใน [CREDITS.md](CREDITS.md)

- `firmware/` โค้ดหลัก (ดึงจากเจ้าของด้วย git subtree)
- `es3c28p-robot/` ชุดหุ่นยนต์บน Xiaozhi (เก็บสำรอง)

## ปุ่มในแท็บ Actions
- **Build PersonalAIBot**: สร้างไฟล์ `.bin` จาก `firmware/`
- **Check upstream**: เช็กทุกวันจันทร์ว่าเจ้าของอัปเดตหรือไม่ ถ้ามีจะเตรียม branch `upstream-update` ให้กดรวมเอง
  (ตอนรวมให้เลือก **Create a merge commit** ห้ามใช้ Squash)

## หุ่นยนต์แทนดวงตา
คัดลอกโฟลเดอร์ `sdcard/javit` ไปไว้หน้าแรกของการ์ด SD (FAT32) ให้ได้ `javit/idle.gif` ถ้าไม่มีการ์ดหรือไฟล์ จะแสดงดวงตาเดิม

การอัปเดตผ่าน Wi-Fi (`OTA_REPO`) ชี้มาที่ repo นี้แล้ว ส่วนปุ่มอัปเดตในแอปมือถือของเจ้าของยังดาวน์โหลดเฟิร์มแวร์ของเจ้าของ ซึ่งจะทับหุ่นยนต์
