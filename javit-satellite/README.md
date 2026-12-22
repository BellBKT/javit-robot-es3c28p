# JAVIT Satellite (บอร์ดลูก ไมค์ + ลำโพง)

บอร์ด: ESP32-S3 Super Mini (ESP32-S3FH4R2, Flash 4MB, PSRAM 2MB)

## การต่อสาย
| อุปกรณ์ | ขา |
|---|---|
| INMP441 | VDD=3V3, GND, SCK=GP4, WS=GP5, SD=GP6, L/R=GND |
| MAX98357A | VIN=5V, GND, BCLK=GP7, LRC=GP8, DIN=GP9, SD=GP10, GAIN=ปล่อยลอย |
| ปุ่ม | GP1 ↔ GND |
| LED | WS2812 บนบอร์ด (GP48) |

## ขั้นที่ 1: ทดสอบ loopback
```
pio run -e loopback -t upload
pio device monitor
```
1. เปิดเครื่องแล้วต้องได้ยิน **บี๊ป** 1 ครั้ง และ LED เป็นสีฟ้า
2. กดปุ่มค้างแล้วพูด LED จะเป็นสีเขียว และ Serial แสดงแถบระดับเสียง
3. ปล่อยปุ่มแล้วจะได้ยินเสียงตัวเอง LED เป็นสีม่วง

## แก้ปัญหา
| อาการ | สาเหตุที่น่าจะเป็น |
|---|---|
| ไม่มีบี๊ป | สาย BCLK/LRC/DIN, ขา SD ของแอมป์, ไฟ 5V, สายลำโพง |
| MIC เป็น 0 ตลอด | สาย SCK/WS/SD ของไมค์ หรือ L/R ไม่ได้ต่อ GND (ลองย้าย L/R ไปต่อ 3V3 แล้วเปลี่ยนเป็น `I2S_STD_SLOT_RIGHT`) |
| เสียงเบา | ลด `kMicShift` (เช่น 13 หรือ 12) |
| เสียงแตก | เพิ่ม `kMicShift` (เช่น 15) |
| LED แดง | อ่านข้อความ ERROR ใน Serial |
| ไม่เห็นพอร์ต | กดปุ่ม BOOT ค้างไว้ แล้วกด RESET เพื่อเข้าโหมดอัปโหลด |
