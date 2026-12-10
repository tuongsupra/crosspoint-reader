# Ghi chú kỹ thuật Phase 8

## 1. Quan sát từ CrossPink

- Nhãn tiếng Việt có trong firmware: "Yêu thích", "Thêm vào yêu thích", "Danh sách yêu thích đã đầy",
  "Thêm vào Đọc kế tiếp", "Bỏ khỏi Đọc kế tiếp", "Đọc kế tiếp đã đầy (128 sách)", "Không thể đọc hoặc lưu Đọc
  kế tiếp", "Đọc lại", "Trạng thái đọc", "Tất cả trạng thái", "Ẩn sách đã đọc xong", "Ẩn EPUB đã đọc xong
  khỏi thẻ Gần đây", "Lọc nhanh trong thư viện", "Cùng tác giả", "Tìm toàn thư viện", "Tìm trong thư mục",
  "Tìm chương".
- Chỉ thấy bản tiếng Anh: "Mark as finished", "Mark book as unread", "Clear filters", "No favorite books",
  "No chapters match your search", "Tap the search icon to find a chapter". Bản tiếng Việt do DCNA tự đặt
  theo `THUAT-NGU.md`.
- Khóa cài đặt: `librarySortMode`, `librarySortDescending`, `libraryViewMode`, `libraryDefaultTab`,
  `m4pLibraryQuickFilters`, `libraryScanEpub/Txt/Xtc/Markdown`.
- CrossPink nhắc người dùng "Sách đã đọc. Hãy đánh dấu chưa bắt đầu trước khi thêm" khi thêm sách đã đọc
  xong vào Đọc kế tiếp. DCNA: **cho phép** thêm (đọc lại), không chặn. Ghi quyết định vào báo cáo.

## 2. Khóa theo đường dẫn

- Khóa là đường dẫn tuyệt đối trên thẻ (`/Books/abc.epub`), giống `RecentBooksStore`.
- Sách đổi tên/chuyển chỗ: phải gọi `renamePath`. Nếu sót một chỗ, `removeMissing` khi mở tab sẽ dọn mục
  không còn file (kiểm tra tồn tại bằng `Storage.exists`, chỉ chạy khi mở tab, không chạy lúc khởi động).

## 3. Định dạng file

```json
{"v":1,"items":["/Books/a.epub","/Books/b.epub"]}                       // favorites.json, readnext.json
{"v":1,"items":{"/Books/a.epub":2,"/Books/c.txt":1}}                    // status.json (0/1/2)
```

`status.json` chỉ lưu sách khác `Unread`. Trạng thái `Reading` có thể suy ra từ tiến độ, nhưng lưu riêng
để "Đánh dấu chưa đọc" không phải xóa tiến độ.

## 4. Bộ nhớ

- 100 + 128 đường dẫn + vài trăm trạng thái: vài KB, giữ trong RAM thường được; nếu khảo sát thấy DRAM chật,
  dùng PSRAM. Không nạp khi khởi động: nạp lần đầu khi mở Thư viện, menu sách hoặc màn Hết sách.
