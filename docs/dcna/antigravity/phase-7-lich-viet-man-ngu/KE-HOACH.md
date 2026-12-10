# Kế hoạch Phase 7 — Lịch Việt và màn hình ngủ → dcna-v0.8.0

**Nhánh:** `dcna/phase-7` từ `origin/m4p-custom`.
**Nguyên tắc:** TDD cho `lib/VnCalendar/`. File gốc chỉ nhận móc ngắn trong `#if CUSTOM_DCNA_FEATURES`.

---

### Task 7.1 — Khảo sát (không sửa code)

- [ ] `SleepActivity`: luồng chọn kiểu màn ngủ theo `SETTINGS.sleepScreen`, các hàm `render*SleepScreen`, cách vẽ ảnh bìa (`renderCoverSleepScreen`) và ảnh tùy chỉnh (thư mục nào, chọn ngẫu nhiên thế nào). Ghi dòng code.
- [ ] Kiểu hiển thị mỗi màn ngủ: có `quickResume`/`lastScreen` liên quan? Vẽ xám hay đen trắng?
- [ ] `ClippingStore` / `ClippingsManager`: đọc danh sách clipping của **mọi sách** (không chỉ sách đang mở) bằng cách nào; mỗi clipping có tên sách/tác giả không.
- [ ] Ảnh bìa có sẵn cho từng sách ở đâu (thumbnail trong cache, `HomeCoverCache`, `getBookThumbBmpPath`) và chỉ mục thư viện (`lib/LibraryIndex`) liệt kê sách thế nào.
- [ ] `HalClock::localTime` và `trustedtime::trustedNow` khi vừa thức dậy: đã có giờ đúng chưa (RTC PCF8563)?
- [ ] Ghi bảng kết quả vào Implementation Plan.

### Task 7.2 — Đổi lịch dương ↔ âm (thuần, có test)

**Files:** `lib/VnCalendar/Lunar.{h,cpp}`, `lib/VnCalendar/Astro.{h,cpp}`, test `test/dcna_vn_calendar/`.

**Interfaces:**
```cpp
namespace vncal {
struct SolarDate { int16_t year; uint8_t month, day; };
struct LunarDate { int16_t year; uint8_t month, day; bool leap; bool monthIsLong; };  // monthIsLong: 30 ngày
int32_t jdFromSolar(SolarDate d);
SolarDate solarFromJd(int32_t jd);
LunarDate toLunar(SolarDate d, float tzHours = 7.0f);       // 1900..2100
bool toSolar(LunarDate l, SolarDate& out, float tzHours = 7.0f);
}
```

- [ ] **Test trước** với bảng mốc trong `GHI-CHU-KY-THUAT.md` mục 2:
  - Tết (mùng 1 tháng Giêng) của các năm trong bảng;
  - tháng nhuận 2020 (4), 2023 (2), 2025 (6), 2028 (5): `toLunar` ra `leap=true` đúng tháng;
  - 1985 và 2007: ngày Tết Việt Nam khác Trung Quốc (UTC+7 so với UTC+8);
  - `toSolar(toLunar(d)) == d` cho mọi ngày từ 1/1/2000 đến 31/12/2040 (vòng lặp);
  - `jdFromSolar({2000,1,1}) == 2451545`.
- [ ] FAIL → code → PASS. Commit `test(dcna): Vietnamese lunar calendar conversion`.

### Task 7.3 — Can chi, tiết khí, trực, Hoàng Đạo, giờ hoàng đạo (thuần, có test)

**Files:** `lib/VnCalendar/Almanac.{h,cpp}`.

**Interfaces:**
```cpp
namespace vncal {
struct CanChi { uint8_t can; uint8_t chi; };   // can 0=Giáp..9=Quý, chi 0=Tý..11=Hợi
CanChi dayCanChi(int32_t jd);
CanChi monthCanChi(const LunarDate& l);
CanChi yearCanChi(int16_t lunarYear);
uint8_t solarTerm(int32_t jd, float tzHours = 7.0f);      // 0..23, 0 = Xuân phân (kinh độ 0°)
uint8_t truc(int32_t jd, const LunarDate& l);              // 0=Kiến..11=Bế
uint8_t dayStar(int32_t jd, const LunarDate& l);           // 0=Thanh Long..11=Câu Trần
bool isHoangDao(uint8_t star);
uint16_t auspiciousHoursMask(int32_t jd);                  // bit i = giờ chi i là hoàng đạo (đúng 6 bit)
}
```

- [ ] **Test trước:** công thức can chi ngày với vài ngày mốc trong `GHI-CHU-KY-THUAT.md` mục 3; can chi năm 2024 = Giáp Thìn, 2025 = Ất Tỵ, 2026 = Bính Ngọ; `auspiciousHoursMask` luôn có 6 bit; ngày Tý và ngày Ngọ cùng bộ giờ; tiết khí: Đông chí 2025 rơi vào 21/12 hoặc 22/12 (giờ VN), Xuân phân 2026 ≈ 20/3; Lập xuân 2026 ≈ 4/2.
- [ ] Trực và sao ngày: có hai cách tính trực trong các lịch phổ biến (theo tháng âm hoặc theo tháng tiết khí). Agent so với **hai** lịch vạn niên trên mạng cho 10 ngày bất kỳ, chọn cách khớp, ghi nguồn và kết quả so vào báo cáo. Viết test theo kết quả đã kiểm.
- [ ] Commit `test(dcna): can chi, solar terms, truc and auspicious hours`.

### Task 7.4 — Ngày lễ (thuần, có test)

**Files:** `lib/VnCalendar/Events.{h,cpp}`.

- [ ] Bảng hằng (flash, `constexpr`) theo `GHI-CHU-KY-THUAT.md` mục 4: lễ dương lịch, lễ âm lịch, lễ theo quy tắc (Chủ nhật thứ hai tháng 5, Chủ nhật thứ ba tháng 6), lễ theo tiết khí (Thanh minh, Đông chí). Mỗi lễ có `StrId` (EN + VI).
- [ ] `size_t eventsOn(SolarDate d, StrId* out, size_t max)`; mùng 1 và rằm chỉ thêm khi không trùng lễ có tên riêng (ví dụ rằm tháng Giêng là "Tết Nguyên tiêu").
- [ ] **Test trước:** 2/9 → Quốc khánh; Tết 2026 (17/2/2026) có 3 ngày Tết; 10/3 âm 2026 → Giỗ Tổ; 10/5/2026 → Ngày của Mẹ; tháng nhuận: rằm tháng 6 nhuận năm 2025 **không** lặp lại lễ (ghi quyết định).
- [ ] Commit `test(dcna): Vietnamese holidays`.

### Task 7.5 — Ứng dụng Lịch Việt

**Files:** `src/activities/dcna/VnCalendarActivity.{h,cpp}` (skill `dcna-screen`), móc `HomeActivity`.

- [ ] Lưới tháng dương 7 cột (bắt đầu Thứ Hai), mỗi ô: ngày dương to, ngày âm nhỏ (mùng 1 ghi `1/m`, tháng nhuận thêm "n"), chấm nhỏ nếu có lễ. Hôm nay viền đậm.
- [ ] Đầu màn: "Tháng 12 năm 2026" + "Tháng Mười Một âm (Bính Ngọ)". Chạm tiêu đề để chọn tháng/năm; phím cạnh −/+ hoặc vuốt ngang đổi tháng.
- [ ] Chọn một ngày (chạm hoặc phím) mở **chi tiết**: ngày âm đầy đủ, can chi ngày/tháng/năm, tiết khí, trực, sao (Hoàng Đạo/Hắc Đạo), 6 giờ hoàng đạo (tên chi + khung giờ), danh sách lễ hoặc "Ngày này không có sự kiện".
- [ ] Chưa có ngày tin cậy: mở ở tháng 1/2026 kèm dòng "Chưa có ngày giờ chính xác — hãy chọn ngày".
- [ ] Commit `feat(dcna): Vietnamese calendar app`.

### Task 7.6 — Màn ngủ Lịch Việt và Thống kê đọc

**Files:** `src/dcna/SleepScreensDcna.{h,cpp}` (code vẽ), móc ≤ 20 dòng trong `SleepActivity.cpp`; `CrossPointSettings.h` (thêm cuối enum), `SettingsList.cpp`.

- [ ] Thêm vào **cuối** `SLEEP_SCREEN_MODE` (dưới cờ): `VN_CALENDAR`, `READING_STATS`, `RANDOM_CLIPPING`, `COVER_STATS`, `COVER_ON_CUSTOM`, `COVER_COLLAGE`. `SLEEP_SCREEN_VALUES` có nhãn EN/VI tương ứng.
- [ ] **Lịch Việt**: bố cục kiểu tờ lịch (xem `GHI-CHU-KY-THUAT.md` mục 5): số ngày dương rất to ở giữa, thứ, tháng/năm; hộp âm lịch (ngày, tháng, năm can chi); dòng tiết khí + sao ngày; giờ hoàng đạo; lễ hôm nay; nếu thống kê bật thì "Chuỗi N ngày đọc".
- [ ] **Thống kê đọc**: hôm nay/mục tiêu, chuỗi, lịch đọc tháng này (dùng lại code vẽ của Phase 6, tách thành hàm vẽ dùng chung nếu cần).
- [ ] Commit `feat(dcna): calendar and reading stats sleep screens`.

### Task 7.7 — Màn ngủ Trích đoạn, Ảnh bìa + Thống kê, Ảnh bìa + nền, Ghép bìa

- [ ] **Trích đoạn ngẫu nhiên**: chọn ngẫu nhiên một clipping từ mọi sách; lưu hash của đoạn vừa hiện vào `state.json` (khóa `dcnaLastClipHash`) để lần sau không lặp; vẽ chữ căn giữa, cỡ vừa khung, có tên sách — tác giả bên dưới; đoạn quá dài thì cắt ở ranh giới câu và thêm "…".
- [ ] **Ảnh bìa + Thống kê**: như kiểu "Ảnh bìa" sẵn có, thêm dải dưới: thanh tiến độ sách %, "Hôm nay X/Y phút".
- [ ] **Ảnh bìa + nền tùy chỉnh**: ảnh nền chọn ngẫu nhiên từ thư mục ảnh màn ngủ tùy chỉnh sẵn có; bìa sách thu nhỏ (khoảng 60% chiều cao) đặt giữa, có viền trắng 6 px.
- [ ] **Ghép bìa thư viện**: chọn ngẫu nhiên 15–25 sách có thumbnail; xếp lưới lệch hàng (mỗi hàng lệch nửa ô), cắt vừa ô. Chưa có thumbnail nào thì về mặc định. Giới hạn thời gian vẽ (đọc tối đa 25 file nhỏ).
- [ ] Commit `feat(dcna): clipping, cover-stats, cover-on-background and collage sleep screens`.

### Task 7.8 — Dòng trạng thái màn ngủ, xác nhận khi thiếu dữ liệu

- [ ] Cài đặt **Dòng trạng thái màn ngủ** (khóa `dcnaSleepNote`, chuỗi ≤ 64 ký tự UTF-8): nhập bằng bàn phím trên màn hình; kiểm tra vừa 2 dòng ở cỡ chữ nhỏ nhất, không vừa thì báo "Nội dung không vừa 2 dòng…". Vẽ ở chân mọi kiểu màn ngủ (cả kiểu cũ), để trống thì ẩn.
- [ ] Khi người dùng chọn kiểu Lịch Việt mà chưa có ngày tin cậy, hoặc Trích đoạn mà chưa có clipping: hộp xác nhận "… Vẫn chọn và tạm dùng màn hình mặc định?".
- [ ] Commit `feat(dcna): sleep screen note and missing-data confirmations`.

### Task 7.9 — Kiểm tra tổng và phát hành

- [ ] Toàn bộ mục 5 của `QUY-TAC-CHUNG.md` (skill `dcna-verify`). Kích thước firmware trước/sau.
- [ ] Đo thời gian từ lúc bấm nguồn đến khi màn ngủ vẽ xong cho kiểu Ảnh bìa và 6 kiểu mới (log `SleepActivity`).
- [ ] `docs/dcna/HUONG_DAN.md`: mục "Lịch Việt" và "Màn hình ngủ".
- [ ] Thêm vào đầu `docs/dcna/CHANGELOG.md`:
  ```
  ## 0.8.0

  - Lịch Việt: xem âm lịch, can chi, tiết khí, giờ hoàng đạo và ngày lễ.
  - Màn hình ngủ mới: Lịch Việt, Thống kê đọc, Trích đoạn ngẫu nhiên, Ảnh bìa + Thống kê, Ảnh bìa trên nền tùy chỉnh, Ghép bìa thư viện.
  - Dòng chữ riêng ở chân màn hình ngủ.
  ```
- [ ] Báo cáo. **Chờ "push"**.
