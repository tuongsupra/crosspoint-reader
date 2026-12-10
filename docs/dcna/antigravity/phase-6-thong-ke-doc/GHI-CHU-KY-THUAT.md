# Ghi chú kỹ thuật Phase 6

## 1. Quan sát từ CrossPink (chuỗi giao diện và khóa cài đặt trích từ firmware)

- Khóa cài đặt: `trackReadingStats`, `dailyReadingGoalMinutes`, `readingIdleTimeThresholdUnits`,
  `statusBarTimeLeft`, `dashboardShowStreak`. File dữ liệu có tên `daily_history`, `daily_stats`.
- Nhãn (bản EN có "Reading statistics"): "Ghi thống kê đọc", "Mục tiêu đọc hàng ngày", "Mục tiêu hôm nay", "Ngưỡng thời gian
  đọc", "Chuỗi ngày đọc", "Chuỗi %u ngày", "Chưa có chuỗi đọc", "Số ngày đọc", "Tổng thời gian đọc", "Thời
  gian đọc còn lại", "Thời gian đọc theo thứ", "Thời gian đọc theo buổi", "Trang/phút", "Lịch đọc sách",
  "Sửa ngày đọc", "Ngày bắt đầu", "Ngày hoàn thành", "Sao lưu thống kê đọc", "Đặt lại tổng thống kê".
- Dòng tóm tắt dạng: "%u ngày đọc · Chuỗi dài nhất: %u" và "%u ngày đọc · Kỷ lục mục tiêu %u ngày qua: %u".
- Hành vi ngưỡng (câu gợi ý của CrossPink, diễn đạt lại): thời gian của trang vượt ngưỡng bị bỏ; ngưỡng
  này khác với thời gian tự ngủ.
- Khi không có lịch sử theo ngày: tổng thời gian vẫn được lưu.
- Có nút tắt "Chỉ sao lưu thống kê tích lũy của máy, không gồm thống kê từng sách" và giữ 7 bản sao lưu.

Các nhãn trên dùng làm gợi ý. Chuỗi cuối cùng đi qua `docs/dcna/THUAT-NGU.md` và skill `dcna-ui-string`.

## 2. Thời gian và ngày

- `trustedtime::trustedNow()` trả epoch UTC hoặc 0. Đổi sang ngày địa phương: dùng `HalClock::localTime`
  (đã áp múi giờ của Cài đặt → Đồng hồ). Hàm thuần `ymdFromEpoch` nhận epoch **đã cộng** độ lệch múi giờ
  để test được trên host.
- Một buổi đọc kéo qua nửa đêm: phần giây ghi vào ngày tại thời điểm **rời trang**. Chấp nhận sai lệch tối
  đa một trang.
- `millis()` dùng cho đếm giây (không bị ảnh hưởng khi đồng bộ giờ). Khi máy ngủ rồi thức, gọi
  `onPageShown` lại; không tính thời gian ngủ.

## 3. Ghi thẻ SD

- Mỗi lần `flush()` ghi tối đa 3 file nhỏ (`daily.bin` ~13 KB khi đầy, `totals.json`, `stats.json` của
  sách). Ghi vào `*.tmp` rồi `rename` để không hỏng khi mất nguồn.
- Thời điểm ghi: rời sách, vào ngủ (trong `prepareForSleep`, trước khi Phase 2 đồng bộ), đổi chương, mỗi
  5 phút đọc liên tục. Không ghi trong `pageTurn`.
- Định dạng `daily.bin`: `magic "DCST"`, `u16 version = 1`, `u16 reserved`, `u32 count`, rồi `count` bản
  ghi `DayRecord` cố định 16 byte, little-endian. Thêm trường sau này thì tăng version và có hàm chuyển đổi.

## 4. Đọc xong sách

- Đánh dấu "đã đọc xong" khi lần đầu tới màn hết sách (`isAtEndOfBook()` thành true). Cờ lưu trong
  `stats.json` của sách (`finishYmd != 0`) để không cộng hai lần.
- Phase 8 sẽ thêm "Đánh dấu đã đọc xong" thủ công và gọi cùng một hàm `markFinished(bookPath)` của store.
  Đặt sẵn hàm này ở Phase 6.

## 5. Bộ nhớ và kích thước

- `DailyLog` 1100 bản ghi × 16 byte ≈ 17,6 KB: giữ trong **PSRAM** (dùng cấp phát PSRAM như các bộ đệm lớn
  khác của M4P, xem `.agents/rules/hardware-resources.md`), chỉ nạp khi mở màn Thống kê hoặc khi `flush()`
  lần đầu trong phiên. Phần cộng dồn của phiên đọc chỉ là vài số nguyên.
- Ước tính tăng firmware: 30–60 KB (màn hình + chuỗi + JSON). Ghi số thật vào báo cáo.

## 6. Vẽ biểu đồ trên e-ink

- Cột ngang, chiều dài theo tỉ lệ cột lớn nhất; nhãn trái (T2..CN / Sáng, Chiều, Tối, Đêm), số phút bên
  phải. Màu: đen cho cột, `Color::LightGray` cho nền khung nếu cần.
- Lưới lịch: ô 7×6; ngày có đọc dùng `fillRectDither(..., Color::LightGray)`, đạt mục tiêu dùng
  `Color::DarkGray` hoặc đen với chữ trắng. Tham khảo cách CrossPoint vẽ ô chọn trong danh sách.
