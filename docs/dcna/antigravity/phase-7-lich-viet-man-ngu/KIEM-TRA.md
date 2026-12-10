# Kiểm tra Phase 7

## A. Agent tự kiểm tra

| # | Kiểm tra | Kỳ vọng |
|---|---|---|
| A1 | `ctest -R "Lunar\|Almanac\|Holiday\|VnCal"` | PASS; có bằng chứng FAIL trước khi code |
| A2 | Vòng khứ hồi dương → âm → dương 2000–2040 | 0 lỗi |
| A3 | So 10 ngày với hai lịch vạn niên (trực, sao, giờ hoàng đạo) | khớp; bảng so sánh có trong báo cáo |
| A4 | `ctest` toàn bộ | 100% passed |
| A5 | `pio run -e metalio_eink4_plus_custom` | SUCCESS; kích thước và % slot |
| A6 | `pio run -e metalio_eink4_plus` | SUCCESS; enum màn ngủ gốc không đổi giá trị |
| A7 | `grep -rn "Ho Ngoc Duc\|amlich" lib src` | không có code chép; chỉ có (nếu có) ghi chú nguồn công thức Meeus |
| A8 | Thời gian vẽ màn ngủ | mỗi kiểu mới ≤ thời gian kiểu Ảnh bìa + 1,5 s |
| A9 | `pytest`, `node --test`, `clang-format`, kiểm tra chuỗi UI | sạch |

## B. Bạn tự kiểm tra trên máy (nạp 0.8.0 bằng **Cập nhật**)

### B1. Lịch Việt
- [ ] Màn chính → **Lịch Việt**: mở đúng tháng hiện tại, hôm nay được viền.
- [ ] So hôm nay với tờ lịch treo tường hoặc lịch trên điện thoại: ngày âm, can chi ngày, tiết khí, giờ hoàng đạo **khớp**.
- [ ] Sang tháng 2/2026: 17/2 là mùng 1 Tết Bính Ngọ, có 3 ngày Tết.
- [ ] Sang tháng 7–8/2025: thấy tháng 6 nhuận.
- [ ] Chọn ngày 2/9: có "Quốc khánh". Chọn một ngày thường: "Ngày này không có sự kiện".

### B2. Màn ngủ (Cài đặt → Hiển thị → Màn hình ngủ)
- [ ] **Lịch Việt**: bấm nguồn → tờ lịch hôm nay, chữ rõ, không bị cắt.
- [ ] **Thống kê đọc**: thấy hôm nay/mục tiêu và lịch đọc tháng.
- [ ] **Trích đoạn ngẫu nhiên**: cho ngủ 3 lần, không lặp lại đoạn vừa hiện (khi có ≥ 2 clipping).
- [ ] **Ảnh bìa + Thống kê**: bìa sách đang đọc + thanh tiến độ + mục tiêu.
- [ ] **Ảnh bìa + nền tùy chỉnh**: bìa nằm giữa một ảnh trong thư mục ảnh màn ngủ.
- [ ] **Ghép bìa thư viện**: 15–25 bìa, mỗi lần ngủ một kiểu xếp khác.
- [ ] Thức dậy sau mỗi kiểu: máy mở lại đúng chỗ cũ, nhanh như trước.

### B3. Trường hợp thiếu dữ liệu
- [ ] Xóa hết clipping (hoặc dùng thẻ không có) rồi chọn Trích đoạn: máy hỏi xác nhận; vẫn chọn → màn ngủ mặc định.
- [ ] Dòng trạng thái màn ngủ: nhập "Sách của Thương — nhặt được xin gọi 09xx": hiện ở chân màn ngủ. Nhập chuỗi 64 ký tự rất dài: báo không vừa nếu quá 2 dòng.

### B4. Không hỏng tính năng cũ
- [ ] Các kiểu màn ngủ cũ (Tối, Sáng, Ảnh bìa, Tùy chỉnh…) vẫn chạy như trước.
- [ ] Đồng bộ khi ngủ (Phase 2) vẫn chạy trước khi vẽ màn ngủ.
