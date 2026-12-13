# JAVIT AI (ES3C28P)

ต่อยอดจาก **PersonalAIBot-ESP32 โดย [skyliner2008](https://github.com/skyliner2008)** ดูรายละเอียดใน [CREDITS.md](CREDITS.md)

- `firmware/` โค้ดหลัก (ดึงจากเจ้าของด้วย git subtree)
- `es3c28p-robot/` ชุดหุ่นยนต์บน Xiaozhi (เก็บสำรอง)

## ปุ่มในแท็บ Actions
- **Build PersonalAIBot**: สร้างไฟล์ `.bin` จาก `firmware/`
- **Check upstream**: เช็กทุกวันจันทร์ว่าเจ้าของอัปเดตหรือไม่ ถ้ามีจะเตรียม branch `upstream-update` ให้กดรวมเอง
  (ตอนรวมให้เลือก **Create a merge commit** ห้ามใช้ Squash)

ข้อควรระวัง: โค้ดยังตั้งให้อัปเดตผ่าน Wi-Fi จาก repo ของเจ้าของ (`OTA_REPO` ใน `firmware/src/app/AppConfig.h`)
