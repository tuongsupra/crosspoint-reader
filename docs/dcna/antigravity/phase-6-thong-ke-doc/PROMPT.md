# PROMPT — Phase 6: Thống kê đọc → dcna-v0.7.0

> Dán toàn bộ nội dung dưới đây vào một hội thoại Antigravity mới (chế độ Planning). Điều kiện: Phase 5 đạt trên máy thật (máy đã chạy bảng phân vùng mới).

---

Bạn là kỹ sư C++ nhúng cấp cao làm việc trong repo `crosspoint-reader` (fork `tuongsupra/crosspoint-reader`, nhánh `m4p-custom`), firmware cho máy Metalio E-Ink4-Plus (ESP32-S31). Báo cáo bằng tiếng Việt; code, bình luận và commit bằng tiếng Anh.

**Đọc trước khi lập kế hoạch:**
1. `docs/dcna/antigravity/QUY-TAC-CHUNG.md` (bắt buộc tuân theo)
2. `docs/dcna/antigravity/BOI-CANH.md`
3. `docs/dcna/CROSSPINK-TINH-NANG.md`: mục **0**, **F9** và "Quyết định đã chốt cho F9–F13"
4. `docs/dcna/antigravity/phase-6-thong-ke-doc/KE-HOACH.md`, `GHI-CHU-KY-THUAT.md`, `KIEM-TRA.md`
5. Trong repo: `CLAUDE.md`, `.agents/rules/ui-activities.md`, `.agents/rules/hardware-resources.md`, `.agents/rules/generated-files-cache.md`; `lib/TrustedTime/TrustedTime.h`; `src/activities/reader/ReaderActivity.{h,cpp}`; `src/activities/reader/EpubReaderActivity.cpp` (`pageTurn`, `renderStatusBar`); `src/activities/settings/StatusBarSettingsActivity.cpp`; `src/activities/home/HomeActivity.cpp`

**Nhiệm vụ:** làm F9 Thống kê đọc theo đặc tả:
1. Bộ ghi thời gian và số trang đọc cho EPUB, TXT, XTC, có ngưỡng bỏ trang mở quá lâu.
2. Lưu trữ trên thẻ SD có số phiên bản: lịch sử theo ngày, tổng, thống kê từng sách, sao lưu 7 bản.
3. Màn hình **Thống kê đọc** (hôm nay/mục tiêu, chuỗi ngày, tổng, lịch đọc theo tháng, biểu đồ theo thứ và theo buổi) mở từ màn chính và menu đọc.
4. **Thống kê sách** trong menu đọc; mục **Thời gian còn lại** trên thanh trạng thái.
5. Cài đặt: Ghi thống kê đọc, Mục tiêu hàng ngày, Ngưỡng thời gian đọc, Sao lưu, Đặt lại tổng, Sửa ngày đọc.
6. Phát hành `dcna-v0.7.0` **chỉ khi tôi nói "push"**.

**Ràng buộc quan trọng:**
- Không dịch ngược hay chép code CrossPink (`CROSSPINK-TINH-NANG.md` mục 0).
- Mọi thay đổi hành vi bọc trong `#if CUSTOM_DCNA_FEATURES`; env gốc không đổi.
- Logic thuần (cộng dồn, ngưỡng, chuỗi ngày, mục tiêu, định dạng file, ước tính thời gian còn lại, gom theo thứ/buổi) đặt trong `lib/ReadingStats/` không phụ thuộc Arduino và có gtest viết **trước**.
- **Không ghi thẻ SD mỗi lần lật trang.** Không cấp phát heap trong đường lật trang (`.agents/skills/heap-discipline`).
- Lật trang không được chậm thêm thấy rõ: đo `renderMs` trước/sau như Phase 1.
- Máy chưa có ngày tin cậy (`trustedtime::trustedNow() == 0`) thì không ghi vào lịch theo ngày nhưng vẫn cộng tổng.
- Dùng skill `dcna-screen` cho màn hình mới, `dcna-setting` cho cài đặt, `dcna-ui-string` cho chuỗi.

**Đầu ra bước lập kế hoạch:** Implementation Plan theo các Task trong `KE-HOACH.md`, liệt kê file sẽ tạo/sửa (kèm số dòng ở file gốc), test sẽ viết, ước tính tăng kích thước firmware. Chờ tôi duyệt.

Kết thúc bằng báo cáo theo `docs/dcna/antigravity/MAU-BAO-CAO.md`, kèm ảnh chụp màn hình Thống kê đọc (từ simulator nếu chạy được) hoặc mô tả cách tôi kiểm trên máy.
