# Nhật ký phát hành (DCNA, Metalio E-Ink4-Plus)

Mục `## X.Y.Z` trên cùng là bản sẽ được phát hành khi file này được đẩy lên nhánh `m4p-custom`.

## 0.3.1

- Hiện chi tiết từng bước trạng thái khi tự đồng bộ (**Đang kết nối Wi-Fi...** → **Đã kết nối - Đang đồng bộ...** → **Đang tải tiến độ lên...**) kèm nút **Hủy** (chạm thanh trạng thái khi đang đọc, hoặc chạm/nhấn phím khi vào chế độ ngủ).
- Tăng thời gian chờ tối đa lên 30 giây và bỏ các lượt tải trùng lặp để tự đồng bộ với Readest kịp hoàn tất khi mở sách và khi thức dậy.
- Tăng tốc **Đồng bộ khi vào chế độ ngủ** (bỏ quét Wi-Fi thừa và bước kiểm tra không cần thiết), đồng bộ xong trước khi hiện ảnh bìa ngủ để nhấn nút nguồn đánh thức máy nhạy ngay.
- Nạp từ bản 0.3.0: dùng **Cập nhật** trên trang nạp web (giữ nguyên Wi-Fi và cài đặt).

## 0.3.0

- Tự đồng bộ tiến độ đọc khi mở sách và khi máy thức dậy (chỉ tiến tới, không tự lùi trang).
- Mặc định bật **Đồng bộ khi vào chế độ ngủ** (giữ nguyên nếu bạn đã tắt trước đó).
- Nạp từ bản 0.2.0: dùng **Cập nhật** trên trang nạp web (giữ nguyên Wi-Fi và cài đặt).

## 0.2.0

- Lề trái/phải và lề trên/dưới chỉnh riêng (0–80 px).
- Giãn dòng theo phần trăm (100–200%).
- Thước dòng: chấm/gạch dưới chân chữ, chỉnh được vị trí (-12 đến +12 px) và độ đậm.
- Tắt kiểm tra cập nhật trên máy; cập nhật qua trang nạp web.
- Nạp từ bản 0.1.0: dùng **Cập nhật** trên trang nạp web (giữ nguyên Wi-Fi và cài đặt).

## 0.1.0

- Bản CrossPoint M4P nguyên gốc (nhánh `feat-metalio-eink4plus` @ `82b59e2`), chưa có tính năng riêng.
- Dùng để kiểm tra máy chạy được và thử plugin Readest.
- Lần đầu chuyển từ CrossPink: dùng **Sao lưu toàn bộ** rồi **Cài đầy đủ** trên trang nạp.
