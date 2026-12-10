# PROMPT — Phase 8: Thư viện (Yêu thích, Đọc kế tiếp, trạng thái đọc, tìm chương) → dcna-v0.9.0

> Dán toàn bộ nội dung dưới đây vào một hội thoại Antigravity mới (chế độ Planning). Điều kiện: Phase 7 đạt trên máy thật.

---

Bạn là kỹ sư C++ nhúng cấp cao làm việc trong repo `crosspoint-reader` (fork `tuongsupra/crosspoint-reader`, nhánh `m4p-custom`), firmware cho máy Metalio E-Ink4-Plus (ESP32-S31). Báo cáo bằng tiếng Việt; code, bình luận và commit bằng tiếng Anh.

**Đọc trước khi lập kế hoạch:**
1. `docs/dcna/antigravity/QUY-TAC-CHUNG.md` (bắt buộc tuân theo)
2. `docs/dcna/antigravity/BOI-CANH.md`
3. `docs/dcna/CROSSPINK-TINH-NANG.md`: mục **0**, **F12** và "Quyết định đã chốt cho F9–F13"
4. `docs/dcna/antigravity/phase-8-thu-vien/KE-HOACH.md`, `GHI-CHU-KY-THUAT.md`, `KIEM-TRA.md`
5. Trong repo: `src/activities/library/LibraryListActivity.{h,cpp}`; `lib/LibraryIndex/`; `src/RecentBooksStore.{h,cpp}`; `src/activities/reader/EndOfBookOptions.{h,cpp}`; `src/activities/reader/EpubReaderChapterSelectionActivity.cpp`; `src/activities/reader/EpubReaderMenuActivity.cpp`; `src/activities/util/DetailsActivity.cpp`; hàm `moveFinishedBookToReadFolder` trong `EpubReaderActivity.cpp`; `ReadingStatsStore::markFinished` của Phase 6

**Nhiệm vụ:** làm F12 theo đặc tả:
1. **Yêu thích** (tối đa 100) và **Đọc kế tiếp** (hàng đợi có thứ tự, tối đa 128 như CrossPink), có tab riêng trong Thư viện.
2. **Trạng thái đọc** (Chưa đọc / Đang đọc / Đã đọc xong), tự cập nhật và đánh dấu tay; bộ lọc nhanh theo trạng thái và định dạng; tùy chọn ẩn sách đã đọc xong khỏi Gần đây.
3. Màn Hết sách: mục **Mở sách kế tiếp** từ hàng đợi.
4. **Cùng tác giả** từ menu giữ sách; **Tìm chương** trong Mục lục.
5. Phát hành `dcna-v0.9.0` **chỉ khi tôi nói "push"**.

**Ràng buộc quan trọng:**
- Không dịch ngược hay chép code CrossPink.
- Thư viện CrossPoint **đã có** tab Gần đây / Tên sách / Tác giả, sắp xếp, tìm kiếm: chỉ thêm vào, không viết lại. Mọi thay đổi trong file gốc bọc `#if CUSTOM_DCNA_FEATURES`.
- Logic thuần (hàng đợi, danh sách giới hạn, đổi đường dẫn khi sách bị chuyển, lọc, so khớp tên chương bỏ dấu tiếng Việt) ở `lib/LibraryLists/` hoặc `src/dcna/` thuần, có gtest viết **trước**.
- Ba file dữ liệu trong `/.crosspoint/library/` có số phiên bản, ghi an toàn (tmp + rename).
- Dùng skill `dcna-screen`, `dcna-setting`, `dcna-ui-string`.

**Đầu ra bước lập kế hoạch:** Implementation Plan theo các Task trong `KE-HOACH.md`, liệt kê file sẽ tạo/sửa (kèm số dòng ở file gốc), test sẽ viết. Chờ tôi duyệt.

Kết thúc bằng báo cáo theo `docs/dcna/antigravity/MAU-BAO-CAO.md`.
