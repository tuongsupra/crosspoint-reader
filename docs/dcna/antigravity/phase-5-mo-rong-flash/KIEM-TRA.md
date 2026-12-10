# Kiểm tra Phase 5

## A. Agent tự kiểm tra

| # | Kiểm tra | Kỳ vọng |
|---|---|---|
| A1 | `pytest test/dcna` | PASS, có `test_partitions.py`; đã dán bằng chứng FAIL trước khi code |
| A2 | `node --test flasher/` | PASS, có test chặn Cập nhật khi bảng phân vùng khác |
| A3 | `ctest` toàn bộ | 100% passed (gồm test OTA DCNA nếu có) |
| A4 | `pio run -e metalio_eink4_plus_custom` | SUCCESS; bảng phân vùng trong `partitions.bin` đúng như F9a |
| A5 | `pio run -e metalio_eink4_plus` | SUCCESS; `partitions.bin` cùng SHA-256 với trước Phase 5 |
| A6 | `grep -rn "0x640000\|6553600" scripts flasher test .github` | không còn chỗ ghi cứng cho bản DCNA (chỗ còn lại phải giải thích) |
| A7 | `scripts/dcna/verify.sh` | in "firmware.bin: X / 8126464 byte" và PASS |
| A8 | Log khởi động khi chạy trên máy (nếu agent có máy) hoặc đọc code | `FlashBlobCache` không lỗi; nếu mở spiffs thì log số slot ≥ 2 |

## B. Bạn tự kiểm tra trên máy

### B1. Chuẩn bị
- [ ] Trên trang nạp, bấm **Sao lưu toàn bộ** khi máy đang chạy 0.5.0. Lưu file `.bin` 16 MB vào chỗ an toàn.
- [ ] Ghi lại: cuốn đang đọc, trang hiện tại, Wi-Fi đã lưu, độ sáng đèn.

### B2. Chặn chế độ Cập nhật
- [ ] Chọn bản **0.6.0** và bấm **Cập nhật** → trang nạp **từ chối** và bảo dùng Cài đầy đủ. Máy không bị ghi gì.
- [ ] Trên máy: Cài đặt → Cập nhật hệ thống → máy báo bản mới cần Cài đầy đủ (không tải).

### B3. Cài đầy đủ
- [ ] Bấm **Cài đầy đủ** bản 0.6.0. Máy khởi động bình thường.
- [ ] Cài đặt → Giới thiệu: `…-dcna.0.6.0`.
- [ ] Wi-Fi, cài đặt chữ, thước dòng, đèn Tuya, tài khoản Readest **còn nguyên**.
- [ ] Đồng hồ: nếu sai giờ thì Cài đặt → Đồng hồ → Đồng bộ qua Wi-Fi. Remote Bluetooth (nếu có) phải ghép đôi lại: đây là điều đã biết trước, không phải lỗi.
- [ ] Mở lại cuốn đang đọc → đúng trang.
- [ ] Đồng bộ Readest, bật đèn Tuya, kéo mép chỉnh đèn: vẫn chạy.

### B4. Sau đó
- [ ] Khi có 0.6.1 hoặc 0.7.0: **Cập nhật** thường (không cần Cài đầy đủ) chạy được.
- [ ] Nếu máy không khởi động: dùng **Khôi phục** với file sao lưu ở B1, rồi gửi agent nhật ký trang nạp.
