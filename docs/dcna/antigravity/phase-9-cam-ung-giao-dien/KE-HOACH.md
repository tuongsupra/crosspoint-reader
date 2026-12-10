# Kế hoạch Phase 9 — Cảm ứng và giao diện → dcna-v0.10.0

**Nhánh:** `dcna/phase-9` từ `origin/m4p-custom`.
**Nguyên tắc:** TDD cho logic thuần; mỗi tính năng tắt được; không sửa `freeink-sdk`.

---

### Task 9.1 — Khảo sát (không sửa code)

- [ ] **Chạm khi đọc:** `detectTouchPageTurn` và các cài đặt `pageTurnGesture`, `previousPageGesture`, `showReaderMenu`, `INVERTED_TAP`. Vùng chạm hiện tại chia theo **chiều ngang** (1/3 trái). Ghi lại mọi chỗ gọi hàm này (EPUB, TXT, XTC).
- [ ] **Vuốt từ mép trên:** `MappedInputManager` có phân biệt điểm bắt đầu vuốt (mép trên) không? Phase 4 đã dùng mép trái/phải thế nào? Màn chính có cử chỉ vuốt xuống nào đang dùng chưa?
- [ ] **Bàn phím:** `KeyboardEntryActivity` nhận phím từ `freeink::ui` thế nào (chuỗi `output` của phím, phím xóa); có chỗ để thêm một nút ngoài bàn phím (ví dụ trên thanh tiêu đề) không, vì không được sửa layout trong SDK.
- [ ] **VCOM:** `EpdiyDriver.cpp` gọi `epd_set_vcom(metalioplus::DEFAULT_VCOM_MV)` (1200 mV). Từ code app có gọi được `epd_set_vcom` (header của EPDiy có trong include path của app không) và giá trị có tác dụng ngay ở lần làm mới sau không? Kết luận: **Làm được** / **Không làm được nếu không sửa SDK**.
- [ ] **Làm mới cục bộ nhanh:** API nào vẽ một vùng nhỏ bằng chế độ nhanh rồi trả về (cho gợn chạm và hiệu ứng lật trang)? Thời gian một lần làm mới nhanh vùng 64×64 và toàn màn.
- [ ] Ghi bảng kết quả vào Implementation Plan.

### Task 9.2 — Vùng chạm dọc (thuần, có test)

**Files:** `src/dcna/TapZones.h` (header-only), test `test/dcna_tap_zones/`; móc trong `ReaderUtils.h` (≤ 10 dòng, dưới cờ).

**Interfaces:**
```cpp
namespace dcna::tapzones {
enum class Layout : uint8_t { Default = 0, TwoVertical = 1, ThreeVertical = 2, ThreeVerticalReversed = 3 };
enum class Result : uint8_t { None, Prev, Next, Menu };
// Default trả None để code CrossPoint gốc tự xử lý như cũ.
Result classify(Layout l, int width, int height, int x, int y, bool menuTapEnabled);
}
```
- Hai vùng dọc: nửa trên = Lùi, nửa dưới = Tiến.
- Ba vùng dọc: 1/3 trên = Lùi, phần còn lại = Tiến; nếu bật menu chạm thì vùng giữa (`isInMenuTapZone`) = Menu.
- Ba vùng dọc đảo: 1/3 trên = Tiến, còn lại = Lùi; vùng giữa như trên.

- [ ] **Test trước:** các điểm biên (y = h/3 − 1, h/3, h/2), màn ngang (width > height), `Default` luôn None, menu tắt thì vùng giữa thuộc Tiến/Lùi.
- [ ] Cài đặt **Vùng chạm khi đọc** (khóa `dcnaTapLayout`, mặc định `Default`) đặt cạnh cài đặt cử chỉ sẵn có. Chỉ áp cho **chạm**; vuốt vẫn theo cài đặt gốc.
- [ ] Commit `feat(dcna): vertical tap zone layouts`.

### Task 9.3 — Cài đặt nhanh

**Files:** `src/activities/dcna/QuickSettingsActivity.{h,cpp}` (skill `dcna-screen`), `src/dcna/QuickTiles.h` (bố cục ô thuần, có test), móc mở bảng ở màn chính và trình đọc.

- [ ] Ô (lưới 3 cột, ô nào không dùng được trên máy thì ẩn): Đèn nền (chạm bật/tắt; bên dưới 3 mức lưu sẵn, chạm áp dụng, **giữ** để lưu mức hiện tại), Xoay màn hình, Cảm ứng khi đọc (bật/tắt), Rung, Wi-Fi, Bluetooth, Khóa nhanh, Chụp màn hình, Cỡ chữ −/+ (chỉ khi mở từ trình đọc).
- [ ] Mở bằng: vuốt xuống bắt đầu trong dải 8% trên cùng màn hình (ở màn chính và khi đọc), và mục **Cài đặt nhanh** trong menu đọc. Không xung đột với kéo mép trái/phải (Phase 4) và vuốt lên mở menu.
- [ ] **Khóa nhanh**: bỏ qua mọi chạm và phím trừ Nguồn; giữ Nguồn 1 giây để mở khóa (không cho máy ngủ khi giữ để mở khóa); hiện biểu tượng ổ khóa nhỏ ở góc trong lúc khóa.
- [ ] Mức đèn lưu sẵn: khóa `dcnaLightPresets` (3 cặp sáng/ấm). Mức 0% sáng không được lưu ("Tăng độ sáng trên 0% trước khi lưu").
- [ ] **Test trước** cho `QuickTiles`: danh sách ô theo khả năng máy (có/không đèn ấm, có/không BLE) và theo ngữ cảnh (màn chính/đọc).
- [ ] Commit `feat(dcna): quick settings panel and quick lock`.

### Task 9.4 — Bộ gõ Telex (thuần, có test)

**Files:** `lib/VnInput/Telex.{h,cpp}`, test `test/dcna_telex/`; móc trong `KeyboardEntryActivity`.

**Interfaces:**
```cpp
namespace vninput {
// Nhận chuỗi UTF-8 hiện tại và một ký tự ASCII vừa gõ; trả chuỗi mới.
// Chỉ biến đổi "từ" cuối cùng (sau khoảng trắng/dấu câu cuối).
std::string applyTelex(const std::string& textUtf8, char key);
}
```
- Quy tắc: `aa`→â, `aw`→ă, `ee`→ê, `oo`→ô, `ow`→ơ, `uw`→ư, `w` gõ riêng →ư, `uow`→ươ, `dd`→đ; dấu `s` sắc, `f` huyền, `r` hỏi, `x` ngã, `j` nặng, `z` xóa dấu; gõ lại phím dấu đó lần nữa → bỏ dấu và in ra chữ phím (ví dụ `as` + `s` → `as`); giữ hoa/thường (`AA`→Â, `Aa`→Â).
- Vị trí dấu kiểu cũ: `hòa`, `thúy`, `quý`, `giữ`, `người`, `khuyến`.
- [ ] **Test trước** (ít nhất 30 ca): `tieengs vieetj` → "tiếng việt"; `hoaf` → "hòa"; `thuys` → "thúy"; `quys` → "quý"; `nguwowif` → "người"; `dduwowngf` → "đường"; `khuyeens` → "khuyến"; `thuyeets` → "thuyết"; `hoanf` → "hoàn"; `ass` → "as"; `Vieetj` → "Việt"; chuỗi có sẵn ký tự Việt phía trước không bị đụng.
- [ ] Nút **VI/EN** (khóa `dcnaKeyboardVi`, mặc định VI khi ngôn ngữ giao diện là Tiếng Việt): đặt ở chỗ khảo sát 9.1 tìm được, không sửa layout SDK. Ô nhập mật khẩu Wi-Fi/tài khoản **luôn EN** (không biến đổi).
- [ ] Commit `feat(dcna): Vietnamese Telex input for the on-screen keyboard`.

### Task 9.5 — Gợn chạm

- [ ] Khi bật (khóa `dcnaTouchRipple`, mặc định Tắt): mỗi lần chạm được nhận (lật trang, chọn mục), vẽ vòng tròn đường kính 24 px tại điểm chạm bằng làm mới nhanh, sau ≤ 150 ms xóa bằng làm mới nhanh của cùng vùng. Không vẽ khi đang khóa nhanh hoặc trong lúc làm mới toàn màn.
- [ ] Đo: lật trang có bật gợn chạm không chậm hơn quá 150 ms.
- [ ] Commit `feat(dcna): optional touch ripple feedback`.

### Task 9.6 — Chỉnh VCOM và Thử bóng mờ (chỉ khi 9.1 kết luận "Làm được")

**Files:** `src/dcna/Vcom.{h,cpp}` (kẹp giá trị thuần + test), `src/activities/dcna/VcomActivity.{h,cpp}`.

- [ ] Cài đặt → Hệ thống → **Chỉnh VCOM** (mục nâng cao): 900–2200 mV, bước 10, mặc định 1200 (= `DEFAULT_VCOM_MV`). "Thử" áp dụng ngay và vẽ trang thử; Quay lại khôi phục giá trị cũ; chỉ **Lưu** mới ghi (khóa `dcnaVcomMv`, 0 = theo SDK). Áp lại giá trị đã lưu mỗi lần khởi động và thức dậy.
- [ ] **Thử bóng mờ**: chữ đậm + bàn cờ → trắng → xám 50%, mỗi bước 3 giây, để người dùng nhìn bóng mờ.
- [ ] **Test trước:** kẹp 899→900, 2201→2200, 1234→1230; 0 → không gọi đặt VCOM.
- [ ] Nếu 9.1 kết luận "Không làm được": bỏ task này, ghi vào báo cáo kèm phương án (đề xuất PR lên `freeink-sdk` thêm API).
- [ ] Commit `feat(dcna): VCOM adjustment and ghosting test`.

### Task 9.7 — Hiệu ứng lật trang (chỉ khi chủ dự án đã xác nhận danh sách)

- [ ] Cài đặt **Hiệu ứng lật trang** (khóa `dcnaPageEffect`): Không (mặc định) và các hiệu ứng chủ dự án xác nhận. Mỗi hiệu ứng ≤ 3 khung làm mới nhanh, tổng ≤ 400 ms, rồi vẽ trang mới như bình thường.
- [ ] Không chạy khi: lật bằng remote BLE, tự lật trang, lật liên tục (< 600 ms giữa hai lần), hoặc pin < 15%.
- [ ] Commit `feat(dcna): optional page turn effects`.

### Task 9.8 — Kiểm tra tổng và phát hành

- [ ] Toàn bộ mục 5 của `QUY-TAC-CHUNG.md` (skill `dcna-verify`). Kích thước firmware trước/sau.
- [ ] `docs/dcna/HUONG_DAN.md`: mục "Cài đặt nhanh", "Vùng chạm", "Gõ tiếng Việt", (nếu có) "Chỉnh VCOM".
- [ ] Thêm vào đầu `docs/dcna/CHANGELOG.md` (bỏ dòng của tính năng không phát hành):
  ```
  ## 0.10.0

  - Cài đặt nhanh: vuốt xuống từ mép trên để bật/tắt đèn, chọn mức đèn, xoay màn hình, khóa nhanh…
  - Vùng chạm khi đọc theo chiều dọc (hai vùng, ba vùng, ba vùng đảo).
  - Gõ tiếng Việt kiểu Telex trên bàn phím màn hình (nút VI/EN).
  - Tùy chọn gợn chạm, chỉnh VCOM và thử bóng mờ, hiệu ứng lật trang.
  ```
- [ ] Báo cáo. **Chờ "push"**.
