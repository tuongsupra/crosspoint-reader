# Kiểm tra Phase 6

## A. Agent tự kiểm tra

| # | Kiểm tra | Kỳ vọng |
|---|---|---|
| A1 | `ctest -R "SessionClock\|DailyLog\|Streak\|BookStats"` | PASS; có bằng chứng FAIL trước khi code |
| A2 | `ctest` toàn bộ | 100% passed |
| A3 | `pio run -e metalio_eink4_plus_custom` | SUCCESS; ghi kích thước và % slot `0x7C0000` |
| A4 | `pio run -e metalio_eink4_plus` | SUCCESS; không có symbol `readingstats::` được gọi |
| A5 | Đo `renderMs` 20 lần lật, thống kê Bật và Tắt | chênh ≤ 5% |
| A6 | `grep -n "flush" src/dcna/ReadingStatsStore.cpp` + đọc đường gọi | không có đường ghi SD trong `pageTurn` |
| A7 | Test đọc file hỏng | máy chạy tiếp, file cũ đổi tên `.bad` |
| A8 | `pytest`, `node --test`, `clang-format`, kiểm tra chuỗi UI | sạch |

## B. Bạn tự kiểm tra trên máy (nạp 0.7.0 bằng **Cập nhật**)

### B1. Ghi nhận
- [ ] Đồng hồ đúng giờ (Cài đặt → Đồng hồ). Mở một sách, đọc thật 5 phút (lật khoảng 10 trang).
- [ ] Màn chính → **Thống kê đọc**: hôm nay ≈ 5 phút (±1), có 1 ngày đọc, chuỗi = 1.
- [ ] Để một trang mở 6 phút không chạm (ngưỡng 5 phút) rồi lật: thời gian hôm nay **không** tăng thêm 6 phút.
- [ ] Mở menu đọc 3 phút rồi đóng: thời gian không tăng thêm 3 phút.
- [ ] Nhảy tới 50% bằng "Đi tới %": số trang không tăng vọt.

### B2. Lưu và ngủ
- [ ] Đọc 2 phút, bấm nguồn cho ngủ, rút pin/khởi động lại (hoặc chờ máy tắt hẳn), mở lại Thống kê: 2 phút đó vẫn còn.
- [ ] Đổi Ghi thống kê đọc = Tắt, đọc 3 phút: số liệu không đổi.

### B3. Màn hình
- [ ] Lịch đọc tháng này: hôm nay được tô; chạm ô tháng/năm đổi được tháng; phím cạnh −/+ chạy.
- [ ] Đặt mục tiêu 5 phút, đọc đủ 5 phút: ô hôm nay tô đậm, thanh mục tiêu đầy.
- [ ] Biểu đồ theo thứ, theo buổi: có cột đúng thứ và buổi bạn vừa đọc.

### B4. Thống kê sách và thanh trạng thái
- [ ] Đọc 20+ trang một sách. Menu đọc → Thống kê sách: có thời gian còn lại của chương và sách, con số hợp lý.
- [ ] Bật Thanh trạng thái → Thời gian còn lại = Chương: hiện "… phút" ở chân trang.
- [ ] Đọc tới hết một sách ngắn: số sách đã đọc xong tăng 1; mở lại và tới hết lần nữa: **không** tăng nữa.

### B5. Sao lưu và đặt lại
- [ ] Sao lưu thống kê đọc → có thư mục trong `/.crosspoint/stats/backup/` (xem qua Truyền tệp).
- [ ] Đặt lại tổng thống kê → tổng về 0; thống kê từng sách vẫn còn.

### B6. Không hỏng tính năng cũ
- [ ] Readest đồng bộ, thước dòng, đèn Tuya, kéo mép chỉnh đèn, clipping, từ điển vẫn dùng được.
- [ ] Lật 30 trang liên tục: không chậm thấy rõ.
