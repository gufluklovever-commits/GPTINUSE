# SmartGauge UI Only — CYD 2.8"

แพ็กเกจทดลองเฉพาะ UI สำหรับ ESP32-2432S028R / CYD 320×240 แนวนอน

## สิ่งที่มี
- Gauge Skin 1: ตัวเลข RPM ขนาดใหญ่
- Gauge Skin 2: REV bar 15,000 RPM สีขาว → เหลือง → ส้ม → แดง
- Gauge Skin 3: ตาราง TPS × RPM เลือกดู AFR / INJ / IGN ได้ทีละตาราง
- การ์ด ECU 3 ใบ แตะเพื่อวนเปลี่ยนพารามิเตอร์ที่แสดง
- หน้า DTC จำลอง ปุ่ม READ / CLEAR
- หน้า Settings แยกหมวด Shift RPM, อุณหภูมิ, แรงดันแบตเตอรี่, ความสว่าง และสกิน
- บันทึกค่าหน้าตั้งค่าด้วย Preferences (NVS)
- ค่าเซนเซอร์เป็นข้อมูลจำลองทั้งหมด ยังไม่เชื่อม ECU / K-Line

## ฮาร์ดแวร์ / ไดรเวอร์
ใช้ชุดตั้งค่าเดียวกับโปรเจกต์ CYD ที่ให้มา:
- TFT_eSPI + ILI9341_2_DRIVER
- TFT SPI: MOSI 13, SCLK 14, CS 15, DC 2, RST 12, BL 21
- XPT2046 แบบ bit-bang: CS 33, CLK 25, DIN 32, DOUT 39
- Rotation 1 (320×240 landscape)
- PWM backlight dimming on GPIO 21 (20–100%)
- ค่าคาลิเบรตทัชยึดค่าจาก source reference

## วิธีเปิด / Build
1. แตก ZIP แล้วเปิดโฟลเดอร์นี้ด้วย VS Code + PlatformIO
2. เลือก Environment `cyd-ili9341`
3. Build ก่อน แล้วค่อย Upload ไปยังบอร์ด

คำสั่ง:
```bash
pio run -e cyd-ili9341
pio run -e cyd-ili9341 -t upload
```

## การใช้งานหน้าจอ
- แถบล่าง: GAUGE / DTC / SETUP
- หน้า Gauge: เลือก Skin 1–3 จาก SETUP เท่านั้น
- SKIN3: แตะแถบ AFR / INJ / IGN เพื่อเลือกแสดงทีละตาราง; แตะหัวข้อ TPS MAX / RPM MAX เพื่อปรับช่วงแกน
- แตะการ์ด ECU แต่ละใบเพื่อเลือกค่าถัดไป
- หน้า DTC: READ DTC / CLEAR
- หน้า Setup: แตะแถวเพื่อเลือกหมวด และแตะบริเวณขวาของแถวเพื่อเพิ่มค่า; แตะบรรทัดล่างซ้าย/ขวาเพื่อลด/เพิ่มค่าที่เลือก

> หมายเหตุ: ค่า Brightness ใช้ PWM ที่ GPIO 21 ตามแนวทางใน source reference; หากบอร์ด revision ของคุณไม่รองรับการหรี่ไฟ ให้ปิด `BACKLIGHT_DIMMING` ใน build flags และปรับการตั้งค่านี้ภายหลังตามฮาร์ดแวร์จริง.

## การตั้งค่า UI (Flicker Fix + Setup Update)
- หน้า SETUP หลักมีเฉพาะ GAUGE SKIN และ DISPLAY BRIGHTNESS พร้อมปุ่ม `- / +`
- แถบ MORE SETUP รวม SHIFT RPM, TEMP WARNING, BATTERY WARNING และ UI COLOR THEME
- UI COLOR THEME มี 12 โทนนีออน เปลี่ยนด้วยปุ่ม `- / +` และบันทึกลง Preferences
- ปุ่ม BACK ใน MORE SETUP กลับไปหน้า SETUP หลัก
- ปรับเส้นขอบและน้ำหนักตัวอักษรของส่วนตั้งค่าให้เด่นขึ้น
- ค่าที่ตั้งไว้ (Skin, Brightness, Shift, Warnings, UI Color) ถูกบันทึกใน Preferences



## AFR Display Update
- แสดงค่า AFR ที่มุมขวาบนของกรอบ RPM ทั้ง Skin 1 และ Skin 2
- สีไล่ระดับตามค่า: 15.5 ขึ้นไป = แดง, 12.5 = เขียว, 10.0 ลงไป = น้ำเงินเข้ม พร้อมสีเปลี่ยนผ่าน
- ค่า AFR ในแพ็กเกจนี้เป็นข้อมูลจำลองสำหรับทดสอบ UI เท่านั้น ยังไม่ใช่ค่า AFR จริงจาก wideband/O2 sensor


## TPS × RPM Map Tables (UI preview)

หน้า MAP แสดงตาราง 2 มิติ 3 ชุดแยกกัน ได้แก่ AFR, INJ (ms) และ IGN (deg) โดยแกนแนวนอนคือ RPM และแกนแนวตั้งคือ TPS ค่าเริ่มต้นของช่วงแกนคือ TPS 0–72.5% และ RPM 0–9800

แตะบริเวณหัวข้อ TPS MAX หรือ RPM MAX เพื่อปรับช่วงแกน: แตะฝั่งซ้ายของหัวข้อเพื่อลด และฝั่งขวาเพื่อเพิ่ม ค่าแกนถูกบันทึกใน Preferences ตารางใช้จุดอ้างอิง 4×4 และคำนวณช่องแสดงผล 6×6 ด้วย Bilinear Interpolation ทำให้ค่าระหว่างจุดอ้างอิงไล่ต่อเนื่องเมื่อเปลี่ยนช่วง TPS/RPM

ค่าภายใน AFR / INJ / IGN เป็นข้อมูลจำลองเพื่อแสดงผล UI เท่านั้น ยังไม่ใช่ calibration ของ ECU และไม่มีการเขียนค่าเข้า ECU
