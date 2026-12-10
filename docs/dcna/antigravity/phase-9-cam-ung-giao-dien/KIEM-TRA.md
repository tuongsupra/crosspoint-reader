# Kiểm tra Phase 9

## A. Agent tự kiểm tra

| # | Kiểm tra | Kỳ vọng |
|---|---|---|
| A1 | `ctest -R "TapZones\|QuickTiles\|Telex\|Vcom"` | PASS; có bằng chứng FAIL trước khi code |
| A2 | `ctest` toàn bộ | 100% passed |
| A3 | `pio run -e metalio_eink4_plus_custom` | SUCCESS; kích thước và % slot |
| A4 | `pio run -e metalio_eink4_plus` | SUCCESS; hành vi chạm gốc không đổi |
| A5 | `git diff origin/m4p-custom --stat -- freeink-sdk` | trống (không sửa SDK) |
| A6 | Đo lật trang: gợn chạm Tắt/Bật; hiệu ứng Không/có | số đo trong báo cáo, trong giới hạn của kế hoạch |
| A7 | `pytest`, `node --test`, `clang-format`, kiểm tra chuỗi UI | sạch |

## B. Bạn tự kiểm tra trên máy (nạp 0.10.0 bằng **Cập nhật**)

### B1. Vùng chạm
- [ ] Đặt **Ba vùng dọc**: chạm 1/3 trên → lùi; chạm phần dưới → tiến; chạm giữa → mở menu (nếu đang bật menu chạm).
- [ ] **Ba vùng dọc đảo**: ngược lại. **Hai vùng dọc**: nửa trên lùi, nửa dưới tiến.
- [ ] Vuốt ngang vẫn lật trang như trước. Đặt về **Mặc định** → giống hệt bản 0.9.0.

### B2. Cài đặt nhanh
- [ ] Ở màn chính và khi đọc: vuốt xuống từ mép trên → bảng Cài đặt nhanh mở. Kéo mép trái/phải vẫn chỉnh đèn (không mở nhầm bảng).
- [ ] Đèn: chạm bật/tắt; chỉnh đèn rồi **giữ** mức 1 → lưu; đổi đèn, chạm mức 1 → về đúng mức đã lưu.
- [ ] **Khóa nhanh**: chạm và phím không làm gì; giữ Nguồn 1 giây → mở khóa, máy không đi ngủ.
- [ ] Cỡ chữ −/+ (mở từ trình đọc): trang vẽ lại với cỡ mới.

### B3. Gõ tiếng Việt
- [ ] Tìm kiếm trong Thư viện, gõ `tieengs vieetj` → "tiếng việt". Gõ `nguwowif` → "người".
- [ ] Bấm VI/EN → EN: gõ `as` ra "as".
- [ ] Ô mật khẩu Wi-Fi: gõ `aa` vẫn ra "aa".

### B4. Gợn chạm, VCOM, hiệu ứng
- [ ] Bật Gợn chạm: thấy vòng tròn nhỏ chỗ chạm rồi biến mất; lật trang vẫn nhanh.
- [ ] (Nếu có) Chỉnh VCOM: Thử 1100 và 1300 → trang thử khác nhau; Quay lại → về như cũ; Lưu → khởi động lại vẫn giữ.
- [ ] (Nếu có) Thử bóng mờ: chạy 3 bước, mỗi bước 3 giây.
- [ ] (Nếu có) Hiệu ứng lật trang: thấy hiệu ứng khi chạm lật; lật nhanh liên tục thì không có hiệu ứng.

### B5. Không hỏng tính năng cũ
- [ ] Kéo mép chỉnh đèn (Phase 4), đèn Tuya, đồng bộ Readest, thống kê đọc, lịch, thư viện vẫn chạy.
