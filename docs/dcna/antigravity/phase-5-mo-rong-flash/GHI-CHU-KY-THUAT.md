# Ghi chú kỹ thuật Phase 5

## 1. Hiện trạng (đo ngày 10/12/2026 từ gh-pages)

| Bản | firmware.bin | % slot 0x640000 | Còn trống |
|---|---|---|---|
| 0.1.0 | 6 353 056 | 96,9% | ~195 KB |
| 0.2.0 | 6 350 064 | 96,9% | ~198 KB |
| 0.3.0 | 6 360 768 | 97,1% | ~188 KB |
| 0.3.1 | 6 363 200 | 97,1% | ~185 KB |

Firmware CrossPink bản "light" cho M4P nặng **7 617 600 byte**, nghĩa là CrossPink đã dùng slot app lớn hơn
`0x640000`. Bảng mới (`0x7C0000` = 8 126 464 byte) đủ chỗ cho cỡ đó và còn dư khoảng 500 KB.

Bảng hiện tại (`partitions.csv`, đọc từ `partitions.bin` của bản 0.1.0):

```
nvs       data nvs      0x9000    0x5000
otadata   data ota      0xe000    0x2000
app0      app  ota_0    0x10000   0x640000
app1      app  ota_1    0x650000  0x640000
spiffs    data spiffs   0xc90000  0x360000
coredump  data coredump 0xff0000  0x10000
```

## 2. Đọc bảng phân vùng từ `partitions.bin`

Mỗi mục 32 byte: magic `AA 50`, type (1 byte), subtype (1 byte), offset (u32 LE), size (u32 LE), tên 16 byte.
Kết thúc khi gặp magic khác (`EB EB` là MD5). Script Python ngắn để in bảng:

```python
import struct, sys
d = open(sys.argv[1], "rb").read()
for i in range(0, len(d), 32):
    e = d[i:i + 32]
    if e[:2] != b"\xaa\x50":
        break
    off, size = struct.unpack("<II", e[4:12])
    print(e[12:28].rstrip(b"\0").decode(), hex(e[2]), hex(e[3]), hex(off), hex(size))
```

Có thể đặt script này vào `scripts/dcna/` và dùng trong test.

## 3. `FlashBlobCache` và vùng spiffs

`lib/EpdFont/FlashBlobCache.h` ghi rõ: chỉ máy **không có PSRAM** mới chép font layout vào phân vùng
`spiffs`. Slot 128 KB, cần tối thiểu 2 slot (`kMinSlots`) cộng 1 sector thư mục. `0x60000` (384 KB) cho
`size / kSlotSize = 3` vùng, trừ vùng thư mục còn 2 slot: vừa đủ. Agent phải đọc code để xác nhận M4P có đi
vào nhánh này hay không và ghi vào báo cáo.

## 4. Vì sao Cập nhật bị chặn là đúng

Chế độ Cập nhật chỉ ghi `firmware.bin` vào `0x10000` và đổi `otadata`. Nếu máy còn bảng cũ (`app0` dài
`0x640000`) mà firmware mới dài hơn thì bootloader sẽ từ chối ảnh (dài quá phân vùng) và máy không khởi
động. `flasher/core.js` đã có `updateBlockReason({ devicePartitions, releasePartitions, ... })` so bảng
trên máy (đọc ở `0x8000`) với bảng của bản mới. Phase 5 chỉ cần test chứng minh nó chặn đúng trường hợp
này và lời nhắn dễ hiểu.

## 5. NVS và dữ liệu người dùng

- `buildPlan(manifest, "full")` trả `eraseAll: true`: Cài đầy đủ **xóa toàn bộ flash**, kể cả NVS. Mất:
  ghép đôi remote BLE, mốc giờ tin cậy (`trustedtime`). Giờ vẫn đúng nếu RTC PCF8563 còn chạy; nếu không,
  đồng bộ lại qua Wi-Fi. Hướng dẫn người dùng phải nói điều này.
- Giữ nguyên offset của `nvs` vẫn cần thiết: các lần **Cập nhật** sau 0.6.0 không xóa NVS.
- Cài đặt, Wi-Fi, KOReader, Tuya, tiến độ: các file JSON trong `/.crosspoint/` trên thẻ SD, không mất.

## 6. Lời nhắn chặn Cập nhật

`updateBlockReason` hiện chỉ có một lời nhắn cho bảng phân vùng khác: "Máy đang chạy firmware khác (ví dụ
CrossPink)…". Từ 0.6.0, máy chạy bản DCNA cũ (0.5.0) cũng rơi vào nhánh này, nên lời nhắn phải đúng cho cả
hai trường hợp, ví dụ: "Bảng phân vùng trên máy khác với bản này (máy đang chạy CrossPink hoặc bản DCNA cũ
hơn 0.6.0). Hãy dùng Sao lưu toàn bộ rồi Cài đầy đủ."
