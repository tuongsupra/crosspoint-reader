# Kế hoạch Phase 6 — Thống kê đọc → dcna-v0.7.0

**Nhánh:** `dcna/phase-6` từ `origin/m4p-custom`.
**Nguyên tắc:** TDD cho mọi logic thuần trong `lib/ReadingStats/`. File gốc chỉ nhận móc ngắn trong `#if CUSTOM_DCNA_FEATURES`.

---

### Task 6.1 — Khảo sát (không sửa code)

- [ ] Tìm điểm chung cho ba trình đọc: `ReaderActivity::loop()` gọi `pageTurn()` / `skipPages()` ở đâu; EPUB, TXT, XTC có đi qua cùng chỗ không? Ghi dòng code.
- [ ] Những đường nhảy trang **không** được tính là đọc: nhảy %, chọn chương, đi theo liên kết, đồng bộ KOReader kéo trang. Liệt kê hàm tương ứng.
- [ ] Đường dẫn thư mục cache của sách (`Epub::getCachePath()`, `Xtc::getCachePath()`, TXT?) và ai xóa nó (Xóa cache, chuyển sách vào `/read`).
- [ ] Chỗ phát hiện "hết sách" (`EndOfBookOptions`, `isAtEndOfBook`) để đánh dấu đọc xong.
- [ ] `StatusBarSettingsActivity` và `renderStatusBar()`: cách thêm một mục hiển thị mới.
- [ ] `HomeActivity`: cách thêm một mục ứng dụng (giống `STR_PLUGINS`, `STR_OPDS_BROWSER`).
- [ ] Ghi bảng kết quả vào Implementation Plan.

### Task 6.2 — Bộ đếm thời gian đọc (thuần, có test)

**Files:** tạo `lib/ReadingStats/SessionClock.{h,cpp}`, test `test/dcna_reading_stats/` (đăng ký trong `test/CMakeLists.txt`).

**Interfaces:**
```cpp
namespace readingstats {
struct PageSpan { uint32_t seconds; bool counted; };
class SessionClock {
 public:
  explicit SessionClock(uint32_t thresholdSec);
  void setThreshold(uint32_t thresholdSec);
  void onPageShown(uint32_t nowMs);              // trang mới hiện (mở sách, lật trang, thức dậy)
  PageSpan onPageLeft(uint32_t nowMs);           // rời trang (lật, đóng sách, ngủ)
  void onPause(uint32_t nowMs);                  // mở menu/overlay: dừng đếm
  void onResume(uint32_t nowMs);
  uint32_t pendingSeconds() const;               // đã đếm, chưa ghi
  uint32_t takePending();                        // lấy ra để ghi, đặt về 0
};
}
```

- [ ] **Test trước** (`SessionClockTest`):
  - hiện trang ở 0 ms, rời ở 42 000 ms, ngưỡng 300 s → `{42, true}`;
  - rời ở 301 000 ms → `{0, false}` (bỏ cả trang);
  - đúng 300 000 ms → tính (ngưỡng tính "≤");
  - `onPause` 10 s, `onResume` sau 5 phút, rời sau 10 s nữa → 20 s;
  - `millis()` tràn số (`0xFFFFFFF0` → `0x10`) → không ra số âm khổng lồ;
  - rời trang khi chưa từng hiện trang → `{0, false}`.
- [ ] FAIL → code → PASS. Commit `test(dcna): reading session clock`.

### Task 6.3 — Lịch sử theo ngày, chuỗi, mục tiêu (thuần, có test)

**Files:** `lib/ReadingStats/DailyLog.{h,cpp}`, `lib/ReadingStats/Streaks.{h,cpp}`, `lib/ReadingStats/Breakdown.{h,cpp}`.

**Interfaces:**
```cpp
namespace readingstats {
struct DayRecord { uint32_t ymd; uint32_t seconds; uint16_t pages; uint8_t hourBuckets[4]; }; // phút theo buổi, kẹp 255
class DailyLog {                     // tối đa 1100 ngày, sắp theo ymd
 public:
  void add(uint32_t ymd, uint8_t hour, uint32_t seconds, uint16_t pages);
  const DayRecord* find(uint32_t ymd) const;
  size_t size() const;
  bool serialize(Writer& w) const;   // header "DCST" + version 1 + count + records
  bool deserialize(Reader& r);       // sai magic/version/độ dài → false, không đụng dữ liệu hiện có
};
struct StreakInfo { uint16_t current; uint16_t longest; uint16_t goalCurrent; uint16_t goalLongest; };
StreakInfo computeStreaks(const DailyLog& log, uint32_t todayYmd, uint16_t goalMinutes); // ngày đọc = ≥ 60 s
struct WeekdayTotals { uint32_t seconds[7]; };      // 0 = Thứ Hai
struct DaypartTotals { uint32_t seconds[4]; };      // sáng 5–11, chiều 11–17, tối 17–22, đêm 22–5
WeekdayTotals byWeekday(const DailyLog& log, uint32_t fromYmd, uint32_t toYmd);
DaypartTotals byDaypart(const DailyLog& log, uint32_t fromYmd, uint32_t toYmd);
uint32_t ymdFromEpoch(int64_t epochLocal);          // epoch đã cộng múi giờ
int weekdayOf(uint32_t ymd);
}
```

- [ ] **Test trước:** cộng hai lần cùng ngày; ngày mới chèn đúng thứ tự; vượt 1100 ngày thì bỏ ngày cũ nhất; chuỗi qua ranh giới tháng/năm, năm nhuận (29/2/2028); hôm nay chưa đọc thì chuỗi hiện tại vẫn tính đến hôm qua; chuỗi mục tiêu với mục tiêu 30 phút; `serialize` rồi `deserialize` ra y hệt; file hỏng (cắt ngắn, sai magic) → `false`; `byWeekday` / `byDaypart` với dữ liệu mẫu.
- [ ] FAIL → code → PASS. Commit `test(dcna): daily reading log, streaks and breakdowns`.

### Task 6.4 — Thống kê từng sách và ước tính thời gian còn lại (thuần, có test)

**Files:** `lib/ReadingStats/BookStats.{h,cpp}`.

**Interfaces:**
```cpp
namespace readingstats {
struct BookStats {
  uint32_t seconds = 0, pages = 0, sessions = 0;
  uint32_t startYmd = 0, finishYmd = 0;
  float secPerPage = 0;           // trung bình trượt, chỉ cập nhật từ trang được tính
  void addPage(uint32_t sec);     // cập nhật secPerPage (EMA, alpha 0.1, bỏ trang < 2 s)
  bool hasEstimate() const;       // pages >= 20
  uint32_t estimateSeconds(uint32_t pagesLeft) const;
};
std::string toJson(const BookStats&);           // {"v":1, ...}
bool fromJson(const char* json, BookStats& out);
}
```

- [ ] **Test trước:** 19 trang → `hasEstimate()==false`; 20 trang 30 s/trang → còn 10 trang ≈ 300 s (±10%); trang < 2 s bị bỏ khỏi trung bình (lật nhanh để tìm chỗ); JSON khứ hồi; JSON thiếu khóa → giá trị mặc định; `"v":2` → `false`.
- [ ] Commit `test(dcna): per-book stats and time-left estimate`.

### Task 6.5 — Kho thống kê trên thẻ SD

**Files:** `src/dcna/ReadingStatsStore.{h,cpp}` (dùng `HalStorage`/`FsHelpers` như các store khác).

- [ ] `ReadingStatsStore`: nạp `daily.bin` + `totals.json` khi khởi động (lười: lần đầu cần), cộng dồn trong RAM, `flush()` ghi file tạm rồi đổi tên (ghi an toàn). File đọc lỗi → đổi tên `.bad`, chạy với dữ liệu rỗng, log `LOG_ERR`.
- [ ] Thống kê sách: `stats.json` trong thư mục cache của sách. Xóa cache sách thì mất thống kê sách đó: **chấp nhận**, ghi vào báo cáo và hướng dẫn. (Nếu khảo sát 6.1 thấy có chỗ lưu bền hơn theo sách, đề xuất trong kế hoạch.)
- [ ] Sao lưu: chép `daily.bin` + `totals.json` vào `/.crosspoint/stats/backup/YYYYMMDD/`, giữ 7 thư mục mới nhất. Đặt lại tổng: sao lưu trước rồi mới xóa `totals.json` + `daily.bin`.
- [ ] Commit `feat(dcna): reading stats store on SD`.

### Task 6.6 — Móc vào trình đọc

**Files:** `src/activities/reader/ReaderActivity.{h,cpp}` (móc ≤ 30 dòng), `EpubReaderActivity.cpp`, `TxtReaderActivity`/`XtcReaderActivity` nếu khảo sát cho thấy cần.

- [ ] `onEnter` (sau khi sách mở): `clock.onPageShown`, tăng `sessions`, ghi `startYmd` nếu trống.
- [ ] Lật **tới** thành công: `onPageLeft` → cộng giây (nếu `counted`) và 1 trang; rồi `onPageShown`. Lật **lùi**: chỉ cộng giây, không cộng trang.
- [ ] Mở menu/overlay/từ điển/clipping: `onPause`; đóng: `onResume`.
- [ ] Nhảy %, chọn chương, liên kết, đồng bộ kéo trang: `onPageLeft` (cộng giây trang cũ) rồi `onPageShown`, **không** cộng trang.
- [ ] `onExit`, `prepareForSleep`, đổi chương, và mỗi 5 phút đọc: `flush()`.
- [ ] Tới hết sách lần đầu: `finishYmd`, tăng "số sách đã đọc xong" (một lần cho mỗi sách).
- [ ] Ghi thống kê đọc = Tắt thì không làm gì (kể cả không mở file).
- [ ] Đo `renderMs` 20 lần lật, Bật và Tắt. Commit `feat(dcna): record reading time and pages`.

### Task 6.7 — Màn hình Thống kê đọc

**Files:** `src/activities/dcna/ReadingStatsActivity.{h,cpp}` (skill `dcna-screen`), móc `HomeActivity` và `EpubReaderMenuActivity`.

- [ ] Phần đầu: Hôm nay `X/Y phút` + thanh; chuỗi hiện tại, chuỗi dài nhất (và kỷ lục mục tiêu nếu có mục tiêu); tổng thời gian; số sách đã đọc xong; trung bình/ngày (30 ngày); số ngày đọc.
- [ ] **Lịch đọc**: lưới 7 cột của tháng, ô có đọc tô xám, đạt mục tiêu tô đậm, hôm nay viền. Chạm ô tháng/năm để chọn (popup), phím cạnh −/+ đổi tháng.
- [ ] Hai biểu đồ cột ngang: theo thứ, theo buổi; nút đổi "30 ngày" / "Tất cả".
- [ ] Không có dữ liệu: thông báo "Chưa có lịch sử đọc theo ngày. Tổng thời gian đọc vẫn được lưu." (qua I18n).
- [ ] Dùng component/list/host sẵn có, vẽ biểu đồ bằng `fillRect` đen/xám. Không vẽ ảnh bitmap mới.
- [ ] Commit `feat(dcna): reading stats screen`.

### Task 6.8 — Thống kê sách và thanh trạng thái

- [ ] Menu đọc → **Thống kê sách**: thời gian đã đọc, số buổi, tốc độ (trang/phút), ngày bắt đầu/xong, thời gian còn lại của chương và sách (ẩn nếu chưa đủ mẫu). Từ đây mở **Sửa ngày đọc** (popup ngày, chỉ lưu khi bấm Lưu).
- [ ] Thanh trạng thái: thêm mục **Thời gian còn lại** (Tắt / Chương / Sách) vào `StatusBarSettingsActivity` và vẽ trong `renderStatusBar()` dạng "12 phút" / "1 giờ 5 phút". Ẩn khi `hasEstimate()==false`.
- [ ] Commit `feat(dcna): book stats and time left in the status bar`.

### Task 6.9 — Cài đặt

**Files:** `CrossPointSettings.{h,cpp}`, `SettingsList.cpp` (skill `dcna-setting`), chuỗi EN/VI.

| Cài đặt | Khóa JSON | Giá trị | Mặc định |
|---|---|---|---|
| Ghi thống kê đọc | `dcnaStatsOn` | Bật/Tắt | Bật |
| Mục tiêu đọc hàng ngày | `dcnaStatsGoalMin` | Tắt, 5–120 bước 5 | 30 |
| Ngưỡng thời gian đọc | `dcnaStatsIdleMin` | 1–10 phút | 5 |
| Thanh trạng thái → Thời gian còn lại | `dcnaStatusTimeLeft` | Tắt / Chương / Sách | Tắt |
| Sao lưu thống kê đọc | (hành động) | — | — |
| Đặt lại tổng thống kê | (hành động, hỏi xác nhận) | — | — |

- [ ] Commit `feat(dcna): reading stats settings`.

### Task 6.10 — Kiểm tra tổng và phát hành

- [ ] Toàn bộ mục 5 của `QUY-TAC-CHUNG.md` (skill `dcna-verify`). Ghi kích thước firmware trước/sau.
- [ ] `docs/dcna/HUONG_DAN.md`: mục "Thống kê đọc".
- [ ] Thêm vào đầu `docs/dcna/CHANGELOG.md`:
  ```
  ## 0.7.0

  - Thống kê đọc: thời gian đọc hôm nay so với mục tiêu, chuỗi ngày đọc, lịch đọc theo tháng, biểu đồ theo thứ và theo buổi.
  - Thống kê từng sách và thời gian đọc còn lại (có thể hiện trên thanh trạng thái).
  - Cài đặt mục tiêu đọc hàng ngày, ngưỡng thời gian đọc, sao lưu và đặt lại thống kê.
  ```
- [ ] Báo cáo. **Chờ "push"**.
