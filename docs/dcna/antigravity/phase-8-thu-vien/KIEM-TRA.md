# Kiểm tra Phase 8

## A. Agent tự kiểm tra

| # | Kiểm tra | Kỳ vọng |
|---|---|---|
| A1 | `ctest -R "BookLists\|FoldMatch"` | PASS; có bằng chứng FAIL trước khi code |
| A2 | `ctest` toàn bộ | 100% passed |
| A3 | `pio run -e metalio_eink4_plus_custom` | SUCCESS; kích thước và % slot |
| A4 | `pio run -e metalio_eink4_plus` | SUCCESS; thư viện gốc không có tab mới |
| A5 | Danh sách mọi chỗ đổi/xóa đường dẫn sách (từ 8.1) | mỗi chỗ đều gọi cập nhật ba danh sách; có test |
| A6 | `pytest`, `node --test`, `clang-format`, kiểm tra chuỗi UI | sạch |

## B. Bạn tự kiểm tra trên máy (nạp 0.9.0 bằng **Cập nhật**)

### B1. Yêu thích và Đọc kế tiếp
- [ ] Thư viện → giữ một sách → **Thêm vào Yêu thích**. Tab Yêu thích có sách đó. Bỏ ra → mất.
- [ ] Thêm 3 sách vào **Đọc kế tiếp**. Tab Đọc kế tiếp đúng thứ tự thêm. Đưa sách thứ 3 lên đầu → thứ tự đổi.
- [ ] Đọc tới hết một sách ngắn → màn Hết sách có **Mở sách kế tiếp: <tên sách đầu hàng>**. Mở → sách đó rời hàng đợi.

### B2. Trạng thái
- [ ] Sách chưa mở bao giờ: Chưa đọc. Mở → Đang đọc. Đọc hết → Đã đọc xong.
- [ ] Giữ sách → **Đánh dấu chưa đọc**: trạng thái đổi, mở lại vẫn đúng trang cũ.
- [ ] Bộ lọc nhanh: chỉ Đã đọc xong + EPUB → danh sách đúng; Xóa bộ lọc → đủ sách.
- [ ] Bật **Ẩn sách đã đọc xong khỏi Gần đây** → sách đã đọc xong biến khỏi Gần đây (vẫn còn ở Tên sách).

### B3. Đổi đường dẫn
- [ ] Bật "Chuyển sách đọc xong vào /read", đọc hết một sách đang nằm trong Yêu thích → vẫn còn trong Yêu thích và mở được.
- [ ] Xóa một sách nằm trong Đọc kế tiếp → không còn dòng hỏng trong tab.

### B4. Cùng tác giả, tìm chương
- [ ] Giữ một sách có tác giả → **Cùng tác giả** → danh sách đúng.
- [ ] Mở sách nhiều chương → Mục lục → tìm "chuong 1" (không dấu) → thấy "Chương 1", "Chương 10"…

### B5. Không hỏng tính năng cũ
- [ ] Sắp xếp, tìm kiếm, nhóm trong thư viện vẫn như trước. Thống kê đọc (Phase 6) vẫn cộng sách đã đọc xong đúng một lần.
