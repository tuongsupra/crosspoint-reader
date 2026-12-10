# Kế hoạch Phase 5 — Mở rộng vùng flash → dcna-v0.6.0

**Nhánh:** `dcna/phase-5` từ `origin/m4p-custom`.
**Nguyên tắc:** thay đổi nhỏ nhất có thể; mọi con số mới phải có test bắt lỗi khi ai đó đổi lại.

---

### Task 5.1 — Khảo sát (không sửa code)

- [ ] Liệt kê mọi chỗ phụ thuộc kích thước slot app: `grep -rn "0x640000\|6553600\|0x650000" scripts flasher test .github platformio.ini src lib docs/dcna`.
- [ ] Đọc `lib/EpdFont/FlashBlobCache.cpp`: điều kiện nào thì nó mở phân vùng `spiffs` trên M4P (có PSRAM)? Ghi kết luận kèm dòng code.
- [ ] Đọc phần OTA của Phase 4 (`src/network/OtaUpdater.cpp` dưới `CUSTOM_DCNA_FEATURES`, `ota.json`): nó so bảng phân vùng thế nào? Kiểm tra kích thước firmware với slot đang chạy (`esp_ota_get_next_update_partition`) hay với hằng số?
- [ ] Ghi bảng kết quả vào Implementation Plan.

### Task 5.2 — Bảng phân vùng mới (có test)

**Files:** tạo `partitions_m4p_dcna.csv`; sửa `platformio.ini` (chỉ env `metalio_eink4_plus_custom`: `board_build.partitions = partitions_m4p_dcna.csv`); test `test/dcna/test_partitions.py`.

- [ ] **Test trước** (`test_partitions.py`) đọc file csv và kiểm tra:
  - có đủ 6 dòng `nvs, otadata, app0, app1, spiffs, coredump`;
  - `nvs` = `0x9000/0x5000`, `otadata` = `0xe000/0x2000`, `coredump` = `0xff0000/0x10000` (giống `partitions.csv`);
  - `app0`, `app1` cùng kích thước `0x7C0000`, offset căn 64 KB (`% 0x10000 == 0`);
  - không phân vùng nào chồng nhau; phân vùng cuối kết thúc đúng `0x1000000` (16 MB);
  - `spiffs` ≥ `0x60000`.
- [ ] Chạy `pytest test/dcna/test_partitions.py` → FAIL (chưa có file). Dán đầu ra.
- [ ] Tạo csv → PASS. Build `pio run -e metalio_eink4_plus_custom`; mở `.pio/build/metalio_eink4_plus_custom/partitions.bin` bằng `python -m esptool image-info` hoặc script đọc bảng (xem `GHI-CHU-KY-THUAT.md` mục 2) và dán bảng.
- [ ] Build env gốc `metalio_eink4_plus`: `partitions.bin` **giống hệt** bản trước (so SHA-256).
- [ ] Commit `build(dcna): larger app slots for the M4P custom build`.

### Task 5.3 — Đóng gói và kiểm tra kích thước

**Files:** `scripts/dcna/make_flash_bundle.py`, `scripts/dcna/verify.sh`, `test/dcna/test_make_flash_bundle.py`.

- [ ] Không ghi cứng nữa: `make_flash_bundle.py` đọc kích thước `app0` từ `partitions.bin` vừa build (hoặc từ csv của env). Thông báo lỗi giữ tiếng Việt, đổi số trong câu theo giá trị đọc được.
- [ ] **Test trước:** firmware dài `0x7C0000 + 1` → `SystemExit` với thông báo chứa `0x7c0000`; dài `0x700000` → đóng gói thành công. Sửa test cũ đang khớp chuỗi `vượt 0x640000`.
- [ ] `verify.sh`: giới hạn kích thước lấy cùng nguồn; in "firmware.bin: X / Y byte (Z%)".
- [ ] `manifest.json`: thêm trường `appSlotSize` (số byte) để trang nạp và OTA hiển thị/kiểm tra. Có test.
- [ ] Commit `build(dcna): read app slot size from the partition table`.

### Task 5.4 — Trang nạp: chặn Cập nhật khi đổi bảng phân vùng

**Files:** `flasher/core.test.mjs` (chủ yếu là test), `flasher/app.js` / `index.html` nếu cần sửa lời nhắn.

- [ ] Viết test cho `updateBlockReason` với hai bảng phân vùng thật: bảng cũ (`partitions.csv`) và bảng mới. Kỳ vọng: trả lý do chặn, `canUpdate` = false. Sinh hai `partitions.bin` mẫu bằng `gen_esp32part.py` của framework hoặc lưu sẵn trong `flasher/fixtures/`.
- [ ] Lời nhắn khi bị chặn phải đúng cho cả máy đang chạy CrossPink lẫn bản DCNA cũ (xem `GHI-CHU-KY-THUAT.md` mục 6) và bảo dùng **Sao lưu toàn bộ** rồi **Cài đầy đủ**. Dùng skill `dcna-ui-string` cho trang web (`.agents/rules/dcna-web-ui.md`).
- [ ] Chạy `node --test flasher/` → PASS. Commit `test(dcna): flasher blocks Update across partition table changes`.

### Task 5.5 — OTA trên máy từ chối bản đổi bảng phân vùng

**Files:** phần OTA DCNA của Phase 4 và test host của nó.

- [ ] Nếu Phase 4 đã có kiểm tra `partitions.sha256` trong `ota.json`: thêm test với cặp bảng cũ/mới → kết quả `NeedsFullInstall` (hoặc tên tương đương). Nếu chưa có: thêm, test trước.
- [ ] Màn hình OTA hiện: "Bản mới cần Cài đầy đủ qua trang nạp web." (EN + VI qua I18n).
- [ ] Kiểm tra kích thước bản mới so với **slot đang chạy** (`esp_partition_t::size`), không so với hằng số.
- [ ] Thêm test cho hàm so phiên bản của Phase 4: `compare(0.10.0, 0.9.0) == 1` (so số, không so chuỗi), vì Phase 9 sẽ phát hành `0.10.0`.
- [ ] Commit `fix(dcna): refuse OTA when the partition table changes`.

### Task 5.6 — Tài liệu và phát hành

- [ ] `docs/dcna/HUONG_DAN.md`: mục mới "Chuyển sang bảng phân vùng mới (bản 0.6.0)": các bước Sao lưu toàn bộ → Cài đầy đủ → kiểm tra; cách cứu máy (Khôi phục bản sao lưu).
- [ ] `docs/dcna/antigravity/BOI-CANH.md`: sửa mục "Thông số phần cứng và flash" sang số mới (chủ dự án duyệt).
- [ ] Chạy toàn bộ mục 5 của `QUY-TAC-CHUNG.md` (skill `dcna-verify`). Ghi: kích thước firmware, slot cũ/mới, % dùng.
- [ ] Thêm vào đầu `docs/dcna/CHANGELOG.md`:
  ```
  ## 0.6.0

  - Nới vùng nhớ cho firmware (từ 6,25 MB lên 7,75 MB) để chuẩn bị các tính năng mới.
  - **Bắt buộc:** dùng **Sao lưu toàn bộ** rồi **Cài đầy đủ** trên trang nạp web. Chế độ Cập nhật và cập nhật trên máy sẽ từ chối bản này.
  - Wi-Fi, cài đặt, sách và tiến độ đọc được giữ nguyên (nằm trên thẻ nhớ). Remote Bluetooth cần ghép đôi lại; nếu đồng hồ sai thì đồng bộ lại qua Wi-Fi.
  ```
- [ ] Báo cáo. **Chờ "push"**.
