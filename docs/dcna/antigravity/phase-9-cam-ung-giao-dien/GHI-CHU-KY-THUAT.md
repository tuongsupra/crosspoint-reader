# Ghi chú kỹ thuật Phase 9

## 1. Quan sát từ CrossPink

- Nhãn và khóa có trong firmware: "Cài đặt nhanh", "Khóa nhanh" (EN: "Quick lock"), "Chỉnh chữ nhanh",
  "Gợn chạm" (EN: "Touch ripple"), "Hiệu ứng lật trang" (khóa `pageTurnEffect`), "Chỉnh VCOM", "Quét VCOM",
  "Thử bóng mờ", "Chọn VI/EN để đổi bộ gõ" (khóa `keyboardInputMethod`), tên vùng chạm EN: "Two vertical
  tap zones", "Three vertical tap zones", "Three reversed vertical tap zones", "Three tap zones + Swipe",
  "Swipe only".
- Gợi ý của CrossPink (diễn đạt lại): VCOM chỉnh trong khoảng 900–2200 mV, bước 10, thử để xem trước,
  Quay lại khôi phục, chỉ Lưu mới ghi; thử bóng mờ gồm chữ đậm/bàn cờ → trắng → xám 50%, mỗi bước 3 giây;
  giữ một mức đèn để lưu; không lưu được mức đèn 0%.
- Các tên "Wave edge", "Circle opens", "Circle closes", "Center split", "Center close" có trong firmware
  nhưng không rõ thuộc tính năng nào. Xem ghi chú trong `CROSSPINK-TINH-NANG.md` mục F13.
- "Swipe only" đã làm được bằng cài đặt cử chỉ sẵn có của CrossPoint (tắt chạm cho cả tiến và lùi), nên
  Phase 9 không thêm lựa chọn này.

## 2. Phần cứng liên quan (từ `freeink-sdk/docs/metalio-eink4-plus-support.md`)

- Màn hình: TPS65185 (I²C 0x68) cấp nguồn và VCOM qua lớp board của EPDiy (`MetalioPlusBoard`).
  `EpdiyDriver.cpp` đặt VCOM bằng `epd_set_vcom(metalioplus::DEFAULT_VCOM_MV)`, mặc định **1200 mV**
  (`MetalioPlusEpdBoard.h`). Ghi chú của SDK: thử 1200 và 1700 mV cho thang xám gần như nhau.
- Cảm ứng: FT6336U (0x38), có chạm, vuốt, giữ, cử chỉ hai ngón; phím HOME/PREV/NEXT ở viền cũng đi qua
  bộ cảm ứng.
- Rung: motor trên TCA9555 P0.3 (`HapticManager`).

## 3. Telex: ghi chú cài đặt

- Làm trên **từ cuối** của chuỗi: tách theo khoảng trắng/dấu câu cuối, đổi từ đó sang dạng "chữ gốc + dấu
  thanh + dấu mũ", áp phím mới, rồi ghép lại thành UTF-8 dựng sẵn (NFC). Không cần bảng Unicode lớn: 12
  nguyên âm gốc (a ă â e ê i o ô ơ u ư y) × 6 thanh × hoa/thường = 144 ký tự.
- Vị trí dấu (kiểu cũ): nguyên âm có mũ/móc (ă â ê ô ơ ư) nhận dấu; nếu không có: cụm "oa, oe, uy" ở cuối
  từ đặt dấu vào nguyên âm **đầu** (hòa, thúy); có phụ âm cuối thì đặt vào nguyên âm **thứ hai** (hoàn,
  thuyết); "qu", "gi" tính như phụ âm đầu.
- Ô mật khẩu: kiểm tra cờ ẩn ký tự của `KeyboardEntryActivity` (hoặc tham số tương đương); khi đó không
  gọi `applyTelex`.

## 4. Cài đặt nhanh: tránh xung đột cử chỉ

| Cử chỉ | Đang dùng cho | Phase 9 |
|---|---|---|
| Kéo dọc ở mép trái/phải | Chỉnh sáng/ấm đèn (Phase 4) | giữ nguyên |
| Vuốt lên từ mép dưới / trong trang | Mở menu đọc (CrossPoint) | giữ nguyên |
| Vuốt ngang | Lật trang | giữ nguyên |
| Vuốt xuống, bắt đầu trong 8% trên cùng | (chưa dùng: khảo sát 9.1 xác nhận) | mở Cài đặt nhanh |

Nếu khảo sát thấy vuốt xuống đã được dùng, đề xuất cử chỉ khác trong kế hoạch (ví dụ giữ phím HOME ở viền)
và chờ chủ dự án chọn.
