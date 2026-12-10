# Kế hoạch Phase 8 — Thư viện → dcna-v0.9.0

**Nhánh:** `dcna/phase-8` từ `origin/m4p-custom`.
**Nguyên tắc:** TDD cho logic thuần. Không viết lại thư viện; chỉ thêm tab, mục menu và bộ lọc.

---

### Task 8.1 — Khảo sát (không sửa code)

- [ ] `LibraryListActivity`: cách khai báo tab (`STR_LIBRARY_TAB_RECENT/TITLE/AUTHOR`), menu giữ dòng (`STORE_OPTIONS`, `OptionPopup`), tìm kiếm, nhóm. Ghi dòng code nơi sẽ thêm tab và mục menu.
- [ ] `lib/LibraryIndex`: mỗi sách có những trường nào (đường dẫn, tên, tác giả, định dạng, thời điểm thêm)? Lọc theo tác giả có sẵn chưa?
- [ ] `EndOfBookOptions`: danh sách "Tiếp tục với" lấy từ đâu; thêm một dòng đầu thế nào.
- [ ] Mọi chỗ **đổi đường dẫn** hoặc **xóa** sách: chuyển vào `/read`, xóa từ thư viện, xóa qua trang web của máy, đổi tên qua web. Liệt kê để cập nhật ba danh sách.
- [ ] `EpubReaderChapterSelectionActivity` (158 dòng): danh sách mục lục dựng thế nào; có ô tìm kiếm dùng chung (như tìm trong thư viện) không.
- [ ] Ghi bảng kết quả vào Implementation Plan.

### Task 8.2 — Danh sách giới hạn và hàng đợi (thuần, có test)

**Files:** `lib/LibraryLists/BookLists.{h,cpp}`, test `test/dcna_library_lists/`.

**Interfaces:**
```cpp
namespace booklists {
enum class Status : uint8_t { Unread = 0, Reading = 1, Finished = 2 };
class PathSet {                  // Yêu thích
 public:
  explicit PathSet(size_t cap);
  bool add(const std::string& path);           // false nếu đầy hoặc đã có
  bool remove(const std::string& path);
  bool contains(const std::string& path) const;
  void renamePath(const std::string& from, const std::string& to);
  void removeMissing(const std::function<bool(const std::string&)>& exists);
};
class Queue {                    // Đọc kế tiếp, giữ thứ tự
 public:
  explicit Queue(size_t cap);
  bool push(const std::string& path);          // thêm cuối; đã có thì false
  bool moveToFront(const std::string& path);
  bool move(size_t from, size_t to);
  std::optional<std::string> front() const;
  bool remove(const std::string& path);
  void renamePath(const std::string& from, const std::string& to);
};
class StatusMap {
 public:
  Status get(const std::string& path) const;   // mặc định Unread
  void set(const std::string& path, Status s);
  void renamePath(const std::string& from, const std::string& to);
};
std::string toJson(...); bool fromJson(...);    // mỗi loại một cặp, {"v":1,...}
}
```

- [ ] **Test trước:** đầy 100 thì `add` trả false; thêm trùng; `moveToFront`; `move` ngoài khoảng → false; `renamePath` cập nhật đúng một mục; `removeMissing`; JSON khứ hồi; JSON hỏng → false và không đổi dữ liệu.
- [ ] FAIL → code → PASS. Commit `test(dcna): favorites, read-next queue and reading status`.

### Task 8.3 — So khớp không dấu (thuần, có test)

**Files:** `lib/LibraryLists/FoldMatch.{h,cpp}` (hoặc dùng hàm có sẵn trong `lib/Utf8`/`LibraryText` nếu khảo sát thấy đã có, khi đó chỉ viết test).

- [ ] `bool foldContains(const char* haystackUtf8, const char* needleUtf8)`: bỏ dấu tiếng Việt, `đ`→`d`, không phân biệt hoa/thường.
- [ ] **Test trước:** "Chương Mười Hai" chứa "muoi hai"; "ĐƯỜNG" chứa "duong"; chuỗi rỗng; ký tự không phải Latin giữ nguyên.
- [ ] Commit `test(dcna): accent-insensitive matching for chapter search`.

### Task 8.4 — Kho dữ liệu và móc đổi đường dẫn

**Files:** `src/dcna/LibraryListsStore.{h,cpp}`; móc vào các chỗ tìm được ở 8.1.

- [ ] Nạp `/.crosspoint/library/{favorites,readnext,status}.json` khi cần lần đầu; ghi an toàn; đọc lỗi → đổi tên `.bad`.
- [ ] Mọi chỗ chuyển/đổi tên sách gọi `renamePath`; xóa sách gọi `remove`. Có test cho hàm cập nhật ba danh sách cùng lúc.
- [ ] Commit `feat(dcna): library lists store`.

### Task 8.5 — Trạng thái đọc tự động và đánh dấu tay

- [ ] Mở sách → `Reading` (nếu đang `Unread`). Tới hết sách → `Finished` và gọi `ReadingStatsStore::markFinished` (đã có từ Phase 6, chỉ cộng một lần).
- [ ] Menu giữ sách (Thư viện, Gần đây) và menu đọc: **Đánh dấu đã đọc xong** / **Đánh dấu chưa đọc**. Đánh dấu chưa đọc **không** xóa tiến độ đọc, chỉ đổi trạng thái (ghi vào báo cáo).
- [ ] Cài đặt "Chuyển sách đọc xong vào /read" sẵn có: đánh dấu tay cũng kích hoạt nếu cài đặt bật (đề xuất trong kế hoạch, chờ chủ dự án duyệt).
- [ ] Commit `feat(dcna): automatic and manual reading status`.

### Task 8.6 — Tab Yêu thích, tab Đọc kế tiếp, bộ lọc nhanh

**Files:** `LibraryListActivity.cpp` (móc), màn con mới trong `src/activities/dcna/` nếu cần.

- [ ] Thêm tab **Yêu thích** và **Đọc kế tiếp** sau các tab sẵn có. Tab trống hiện hướng dẫn ngắn ("Thêm sách từ menu của sách trong Thư viện.").
- [ ] Tab Đọc kế tiếp: giữ một dòng → menu có Đưa lên đầu, Di chuyển lên/xuống, Bỏ khỏi Đọc kế tiếp.
- [ ] Menu giữ sách ở mọi tab: Thêm vào/Bỏ khỏi Yêu thích, Thêm vào/Bỏ khỏi Đọc kế tiếp, Cùng tác giả, Đánh dấu…
- [ ] **Bộ lọc nhanh** (một nút trên thanh tiêu đề hoặc giữ tiêu đề tab): Trạng thái (Tất cả / Chưa đọc / Đang đọc / Đã đọc xong) × Định dạng (Tất cả / EPUB / TXT / XTC). Đang lọc thì tiêu đề có dấu hiệu; "Xóa bộ lọc" một chạm.
- [ ] Cài đặt **Ẩn sách đã đọc xong khỏi Gần đây** (khóa `dcnaHideFinishedRecent`, mặc định Tắt).
- [ ] Commit `feat(dcna): favorites and read-next tabs with quick filters`.

### Task 8.7 — Hết sách: Mở sách kế tiếp; Cùng tác giả

- [ ] `EndOfBookOptions`: nếu hàng đợi có sách thì dòng đầu là "Mở sách kế tiếp: <tên>". Mở sách từ hàng đợi thì sách đó rời hàng đợi.
- [ ] **Cùng tác giả**: danh sách sách cùng trường tác giả trong chỉ mục (so khớp không dấu, bỏ khoảng trắng thừa). Không có tác giả → mục menu ẩn.
- [ ] Commit `feat(dcna): open next from queue and same-author list`.

### Task 8.8 — Tìm chương

- [ ] Màn Mục lục EPUB có nút/biểu tượng tìm: mở bàn phím, lọc danh sách theo `foldContains`, giữ thứ bậc (hiện mục con khớp kèm tên mục cha mờ). Không thấy → "Không có chương nào khớp".
- [ ] Commit `feat(dcna): search chapters in the table of contents`.

### Task 8.9 — Kiểm tra tổng và phát hành

- [ ] Toàn bộ mục 5 của `QUY-TAC-CHUNG.md` (skill `dcna-verify`). Kích thước firmware trước/sau.
- [ ] `docs/dcna/HUONG_DAN.md`: mục "Thư viện: Yêu thích, Đọc kế tiếp, trạng thái".
- [ ] Thêm vào đầu `docs/dcna/CHANGELOG.md`:
  ```
  ## 0.9.0

  - Thư viện có thêm Yêu thích và Đọc kế tiếp; đọc xong một sách có thể mở ngay sách kế tiếp.
  - Trạng thái đọc (chưa đọc, đang đọc, đã đọc xong), đánh dấu tay, lọc nhanh theo trạng thái và định dạng.
  - Xem sách cùng tác giả; tìm chương trong mục lục.
  ```
- [ ] Báo cáo. **Chờ "push"**.
