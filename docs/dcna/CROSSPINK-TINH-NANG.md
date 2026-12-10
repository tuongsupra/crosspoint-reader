# Tính năng CrossPink cần đưa vào DCNA (F9–F13)

Tài liệu này là **đặc tả có thẩm quyền** cho Phase 5–9. Nó bổ sung cho thiết kế gốc
`docs/superpowers/specs/2026-12-09-crosspoint-m4p-custom-design.md` (F1–F8).

## 0. Nguồn và nguyên tắc

- Nguồn quan sát: firmware `crosspink-9.12.12-light-m4p` (ESP-IDF, project "crosspink", build 08/12/2026,
  ESP32-S31). Ngày 10/12/2026 đã trích danh sách chuỗi giao diện (EN + VI) và khóa cài đặt từ file này.
- CrossPink **không công khai mã nguồn**: repo `ttakashinn/crosspink-releases` chỉ có file firmware đã build.
  Vì vậy:
  - **Không dịch ngược rồi chép code** CrossPink vào repo. Chỉ làm lại *hành vi và giao diện* quan sát được,
    viết code mới trên nền CrossPoint (MIT).
  - Không chép nguyên văn đoạn văn dài của CrossPink. Nhãn ngắn ("Chuỗi ngày đọc", "Giờ hoàng đạo") là thuật
    ngữ thông dụng, dùng được, nhưng phải đi qua bảng thuật ngữ `docs/dcna/THUAT-NGU.md`.
- Chỗ nào đặc tả này chưa đủ chi tiết thì làm **theo kiểu CrossPoint** (component, bố cục, phím) và ghi
  quyết định vào báo cáo. Chủ dự án sẽ so với CrossPink bằng ảnh chụp.

## 1. Đối chiếu tổng thể

| Nhóm CrossPink | Trạng thái trong repo | Xử lý |
|---|---|---|
| Thước dòng, lề H/V, giãn dòng % | Đã làm (0.2.0) | — |
| Tự đồng bộ KOReader khi mở/ngủ/thức | Đã làm (0.3.x) | — |
| Kéo hai mép chỉnh sáng/ấm, OTA | Phase 4 (đã lên kế hoạch) | — |
| Dấu trang, đoạn đánh dấu (clipping), từ điển, chú thích, Calibre, OPDS, remote BLE, lắc lật trang, rung, chế độ đêm, đồng hồ/múi giờ, thư viện có sắp xếp/tìm kiếm | **CrossPoint đã có** | Không làm lại. Phase nào đụng tới thì chỉ móc vào |
| Bảng phân vùng app lớn (CrossPink nặng 7,6 MB) | Chưa: slot app 6,25 MB, còn ~185 KB | **F9a — Phase 5** |
| Thống kê đọc | Chưa có | **F9 — Phase 6** |
| Lịch Việt (âm lịch) + màn hình ngủ mới | Chưa có | **F10, F11 — Phase 7** |
| Yêu thích, Đọc kế tiếp, trạng thái đọc, tìm chương | Chưa có | **F12 — Phase 8** |
| Cài đặt nhanh, vùng chạm, gợn chạm, hiệu ứng lật trang, bộ gõ Telex, chỉnh VCOM | Chưa có | **F13 — Phase 9** |
| Giới hạn sạc pin (CX25601N) | Chưa có | **Không làm**: chip sạc không có datasheet công khai, ghi sai thanh ghi có thể hại pin |
| Thanh điều hướng 5 biểu tượng, dock màn chính, mật độ giao diện, phông giao diện | Chưa có | Để sau 1.0.0 (ngoài phạm vi) |
| Dịch bằng AI, "Vạn Nhẫn Số" (thời tiết, tài chính, từ vựng) | Chưa có | Ngoài phạm vi |

## F9a. Mở rộng vùng flash cho app (Phase 5)

- Lý do: bản 0.3.1 dùng 6 363 200 / 6 553 600 byte (97,1%). F9–F13 sẽ vượt.
- Phân vùng `spiffs` 3,4 MB chỉ được `FlashBlobCache` dùng cho **máy không có PSRAM**. M4P có 16 MB PSRAM
  nên vùng này đang bỏ trống.
- Bảng mới `partitions_m4p_dcna.csv`, **chỉ** dùng cho env `metalio_eink4_plus_custom`:

| Tên | Kiểu | Offset | Kích thước |
|---|---|---|---|
| nvs | data/nvs | 0x9000 | 0x5000 (giữ nguyên) |
| otadata | data/ota | 0xe000 | 0x2000 (giữ nguyên) |
| app0 | app/ota_0 | 0x10000 | **0x7C0000** (7,75 MB) |
| app1 | app/ota_1 | 0x7D0000 | **0x7C0000** |
| spiffs | data/spiffs | 0xF90000 | 0x60000 (giữ lại để `FlashBlobCache` vẫn chạy nếu cần) |
| coredump | data/coredump | 0xFF0000 | 0x10000 (giữ nguyên) |

- Cài đặt, Wi-Fi, tài khoản KOReader, Tuya, tiến độ nằm trên thẻ SD (`/.crosspoint/*.json`), không bị ảnh
  hưởng. **Nhưng** chế độ Cài đầy đủ xóa toàn bộ flash (`eraseAll`), kể cả NVS: remote Bluetooth phải ghép
  đôi lại, và đồng hồ phải đồng bộ lại qua Wi-Fi (nếu RTC còn chạy thì giờ vẫn đúng).
- Chuyển sang bảng mới **bắt buộc Cài đầy đủ** qua trang nạp. Trang nạp phải tự đọc bảng phân vùng trên máy
  và **chặn chế độ Cập nhật** khi bảng khác với bản sắp nạp. OTA (Phase 4) phải từ chối vì lý do tương tự.

## F9. Thống kê đọc (Phase 6)

**Ghi nhận**
- Một "giây đọc" được tính khi một trang sách đang hiện và người dùng chưa rời trang quá **ngưỡng**.
  Trang mở lâu hơn ngưỡng thì **bỏ hẳn thời gian của trang đó** (không cộng phần đến ngưỡng). Ngưỡng mặc định
  **5 phút**, chọn được 1–10 phút. Ngưỡng không liên quan tới thời gian tự ngủ.
- Đếm cả **số trang đã lật tới** (không đếm lùi, không đếm nhảy chương/nhảy %).
- Áp dụng cho EPUB, TXT, XTC.
- Ngày được tính theo giờ địa phương (múi giờ trong Cài đặt), lấy từ `trustedtime::trustedNow()`. Máy chưa
  có ngày tin cậy thì **vẫn cộng vào tổng** và tổng của sách, nhưng không cộng vào lịch theo ngày.
- Ghi xuống thẻ SD khi: rời sách, vào chế độ ngủ, đổi chương, và tối đa mỗi 5 phút đọc liên tục. Không ghi
  mỗi lần lật trang.

**Dữ liệu** (thẻ SD, có số phiên bản định dạng, có test host)
- `/.crosspoint/stats/daily.bin`: mỗi ngày một bản ghi 16 byte `{ngày (yyyymmdd), giây đọc, số trang, phút
  theo 4 buổi}`, giữ tối đa 3 năm (1100 bản ghi, ~18 KB).
- `/.crosspoint/stats/totals.json`: tổng thời gian, tổng trang, số sách đã đọc xong, chuỗi dài nhất, kỷ lục
  mục tiêu.
- Thống kê từng sách: file `stats.json` trong thư mục cache của sách: tổng giây, số trang, số buổi đọc, ngày
  bắt đầu, ngày đọc xong, tốc độ (trang/phút) trung bình trượt.
- Sao lưu: `/.crosspoint/stats/backup/stats-YYYYMMDD.zip` hoặc thư mục tương đương, giữ **7 bản mới nhất**.

**Màn hình "Thống kê đọc"** (mở từ màn chính và menu đọc)
- Hôm nay: phút đã đọc / mục tiêu (thanh tiến độ).
- Chuỗi ngày đọc hiện tại và dài nhất. Chuỗi tính theo ngày có đọc ≥ 1 phút. Có mục tiêu thì thêm
  "Kỷ lục mục tiêu" (chuỗi ngày đạt mục tiêu).
- Tổng thời gian đọc, số sách đã đọc xong, trung bình mỗi ngày (30 ngày gần nhất), số ngày đọc.
- **Lịch đọc**: lưới tháng, đánh dấu ngày có đọc (đậm hơn nếu đạt mục tiêu). Chạm ô tháng/năm để đổi; phím
  cạnh −/+ đổi tháng.
- Biểu đồ cột: thời gian đọc **theo thứ** (T2..CN) và **theo buổi** (sáng/chiều/tối/đêm), cho "Tất cả" hoặc
  30 ngày gần nhất.
- Chưa có dữ liệu thì hiện thông báo rõ ràng, không vẽ biểu đồ rỗng.

**Thống kê một sách** (menu đọc → Thống kê sách, và trong Chi tiết sách): thời gian đã đọc, số buổi, tốc độ,
ngày bắt đầu/đọc xong, **thời gian đọc còn lại** của chương và của sách.

**Thanh trạng thái**: thêm mục "Thời gian còn lại" (chương hoặc sách) vào phần cấu hình thanh trạng thái
sẵn có. Chỉ hiện khi đã có đủ mẫu (≥ 20 trang của sách đó); chưa đủ thì ẩn.

**Cài đặt** (nhóm Đọc sách): Ghi thống kê đọc (Bật), Mục tiêu đọc hàng ngày (Tắt, 5–120 phút, bước 5;
mặc định 30), Ngưỡng thời gian đọc (1–10 phút; mặc định 5), Sao lưu thống kê, Đặt lại tổng thống kê (hỏi
xác nhận; không xóa thống kê từng sách và bản sao lưu), Sửa ngày đọc của một sách (ngày bắt đầu/xong).

## F10. Lịch Việt (Phase 7)

- Thư viện thuần `lib/VnCalendar/` (không phụ thuộc Arduino) có test host:
  - Đổi dương → âm và âm → dương cho năm 1900–2100, múi giờ **UTC+7**, đúng tháng nhuận, tháng đủ/thiếu.
  - Can chi của ngày, tháng, năm; **tiết khí** (24) theo kinh độ Mặt Trời; **trực** (12: Kiến, Trừ, Mãn,
    Bình, Định, Chấp, Phá, Nguy, Thành, Thu, Khai, Bế); sao ngày **Hoàng Đạo/Hắc Đạo** (12: Thanh Long,
    Minh Đường, Thiên Hình, Chu Tước, Kim Quỹ, Kim Đường, Bạch Hổ, Ngọc Đường, Thiên Lao, Nguyên Vũ,
    Tư Mệnh, Câu Trần); **6 giờ hoàng đạo** trong ngày.
  - Viết lại từ công thức thiên văn công khai (Jean Meeus, *Astronomical Algorithms*: trăng mới và kinh độ
    Mặt Trời). **Không chép** mã `amlich` của Hồ Ngọc Đức vì giấy phép của nó chỉ cho dùng phi thương mại,
    không hợp với MIT. Kiểm bằng bảng mốc (Tết Nguyên đán 1990–2050, các năm có tháng nhuận).
- Sự kiện: bảng ngày lễ **dương lịch** (Tết Dương lịch, 3/2, 8/3, 30/4, 1/5, 19/5, 1/6, 27/7, 2/9, 20/10,
  20/11, 22/12, 25/12…) và **âm lịch** (Tết, Rằm tháng Giêng, Giỗ Tổ 10/3, Phật đản 15/4, Đoan ngọ 5/5,
  Vu Lan 15/7, Trung thu 15/8, Ông Táo 23/12, mùng 1 và rằm hằng tháng…). Danh sách đầy đủ trong
  `phase-7-lich-viet-man-ngu/GHI-CHU-KY-THUAT.md`.
- **Màn hình "Lịch Việt"** (ứng dụng từ màn chính): lưới tháng dương, mỗi ô có ngày âm nhỏ (mùng 1 ghi
  kèm tháng); ngày hiện tại được đánh dấu; chạm ngày để xem chi tiết (ngày âm, can chi, tiết khí, trực,
  Hoàng/Hắc Đạo, giờ hoàng đạo, sự kiện; không có thì ghi "Ngày này không có sự kiện").

## F11. Màn hình ngủ mới (Phase 7)

Thêm vào danh sách "Màn hình ngủ" sẵn có (giữ nguyên các kiểu cũ và số thứ tự đã lưu):

| Kiểu mới | Hiển thị |
|---|---|
| **Lịch Việt** | Ngày dương to, thứ, ngày âm, can chi, tiết khí, giờ hoàng đạo, sự kiện hôm nay; nếu có thống kê thì thêm chuỗi ngày đọc |
| **Thống kê đọc** | Bảng thống kê rút gọn: hôm nay/mục tiêu, chuỗi, lịch đọc tháng này |
| **Trích đoạn ngẫu nhiên** | Một đoạn đánh dấu (clipping) ngẫu nhiên, kèm tên sách và tác giả; không lặp lại đoạn vừa hiện |
| **Ảnh bìa + Thống kê** | Bìa sách đang đọc, phủ dải tiến độ sách (%) và mục tiêu hôm nay |
| **Ảnh bìa + nền tùy chỉnh** | Bìa sách đặt giữa một ảnh nền lấy từ thư mục ảnh màn ngủ |
| **Ghép bìa thư viện** | 15–25 bìa sách ngẫu nhiên trong thư viện, xếp lưới lệch |

- Thiếu dữ liệu (chưa có ngày tin cậy, chưa có clipping, chưa có sách) thì vẽ màn ngủ mặc định và ghi log.
  Khi người dùng **chọn** kiểu đó trong Cài đặt mà đang thiếu dữ liệu thì hỏi xác nhận như CrossPink.
- **Dòng trạng thái màn ngủ**: tùy chọn chữ riêng tối đa 64 ký tự, tối đa 2 dòng, hiện ở chân mọi kiểu màn
  ngủ; để trống thì ẩn.
- Màn ngủ vẽ **một lần**, không làm chậm việc vào ngủ quá 1,5 giây so với kiểu "Ảnh bìa" (đo trên máy).

## F12. Thư viện (Phase 8)

- **Yêu thích**: thêm/bỏ từ menu giữ sách (Thư viện, Gần đây, Chi tiết sách) và menu đọc. Tối đa 100.
- **Đọc kế tiếp** (hàng đợi): thêm/bỏ, đưa lên đầu, sắp lại thứ tự. Tối đa 128 (giống CrossPink). Đọc xong một sách thì màn
  "Hết sách" có mục **Mở sách kế tiếp** (sách đầu hàng đợi), và sách đó tự rời hàng đợi khi được mở.
- **Trạng thái đọc**: Chưa đọc / Đang đọc / Đã đọc xong. Tự chuyển "Đang đọc" khi mở sách, "Đã đọc xong" khi
  tới hết sách (dùng lại logic "hết sách" sẵn có). Đánh dấu tay: "Đánh dấu đã đọc xong" / "Đánh dấu chưa
  đọc". Đánh dấu đã đọc xong thì cộng số sách đã đọc xong trong thống kê (F9).
- Thư viện có thêm **tab Yêu thích** và **tab Đọc kế tiếp** cạnh các tab sẵn có, và **bộ lọc nhanh** theo
  trạng thái và định dạng (EPUB/TXT/XTC). Tùy chọn **Ẩn sách đã đọc xong khỏi Gần đây**.
- **Cùng tác giả**: từ menu giữ sách, mở danh sách sách cùng tác giả (dùng chỉ mục thư viện sẵn có).
- **Tìm chương**: màn Mục lục có biểu tượng tìm kiếm, lọc theo tên chương (không phân biệt hoa/thường và
  dấu tiếng Việt).
- Dữ liệu: `/.crosspoint/library/favorites.json`, `readnext.json`, `status.json`, khóa theo đường dẫn sách;
  cập nhật đường dẫn khi sách bị chuyển (ví dụ tính năng "chuyển sách đã đọc xong vào /read" sẵn có).

## F13. Cảm ứng và giao diện (Phase 9)

- **Cài đặt nhanh**: bảng mở bằng vuốt xuống từ mép trên (ở màn chính và khi đọc) và từ menu đọc. Các ô:
  Đèn nền (bật/tắt + 3 mức lưu sẵn; giữ một mức để lưu mức hiện tại), Xoay màn hình, Cảm ứng bật/tắt, Rung,
  Wi-Fi, Bluetooth, Khóa nhanh (khóa cảm ứng và phím trừ Nguồn; giữ Nguồn để mở), Chụp màn hình, Cỡ chữ −/+
  (chỉ khi đang đọc).
- **Vùng chạm khi đọc** (thêm lựa chọn cho cài đặt chạm sẵn có): Trái/phải (hiện tại), Hai vùng dọc
  (nửa trên lùi, nửa dưới tiến), Ba vùng dọc (1/3 trên lùi, còn lại tiến, giữa mở menu), Ba vùng dọc đảo.
  ("Chỉ vuốt" đã làm được bằng cài đặt cử chỉ sẵn có của CrossPoint nên không thêm.)
- **Gợn chạm**: vẽ vòng tròn nhỏ tại điểm chạm bằng làm mới cục bộ nhanh rồi xóa đi, để biết máy đã nhận
  chạm. Mặc định Tắt.
- **Hiệu ứng lật trang**: Không (mặc định), Mép sóng, Vòng tròn mở, Vòng tròn đóng, Tách giữa, Khép giữa.
  Mỗi hiệu ứng tối đa 3 khung làm mới nhanh, tổng ≤ 400 ms. Không chạy khi lật bằng remote BLE liên tục.
  (Firmware CrossPink có các tên "Wave edge", "Circle opens", "Circle closes", "Center split", "Center
  close", nhưng chuỗi không cho biết chúng thuộc hiệu ứng lật trang hay gợn chạm. Chủ dự án xác nhận bằng
  cách xem lại máy CrossPink hoặc ảnh chụp trước khi giao Task 9.7.)
- **Bộ gõ tiếng Việt Telex** cho bàn phím trên màn hình: phím **VI/EN** đổi bộ gõ, Telex chuẩn (aa→â,
  aw→ă, dd→đ, s/f/r/x/j cho dấu, w cho ư/ơ, z xóa dấu, gõ lặp phím dấu để hủy). Chỉ một kiểu đặt dấu: kiểu
  cũ **òa, úy** (giống mặc định của Unikey), không có tùy chọn. Logic thuần, có test.
- **Chỉnh VCOM** (Cài đặt → Hệ thống → Màn hình, mục nâng cao): 900–2200 mV, bước 10; "Thử" để xem trước,
  Quay lại để khôi phục, chỉ "Lưu" mới ghi nhớ. Kèm **Thử bóng mờ**: chữ đậm/bàn cờ → trắng → xám 50%,
  mỗi bước 3 giây. Chỉ làm nếu SDK cho đặt VCOM lúc chạy qua TPS65185; nếu không thì dừng và báo cáo.

## Quyết định đã chốt cho F9–F13

1. Mọi tính năng mới nằm trong `#if CUSTOM_DCNA_FEATURES`; env gốc `metalio_eink4_plus` không đổi.
2. Mọi logic thuần (thống kê, lịch, Telex, hàng đợi, vùng chạm) ở file riêng và có gtest viết trước.
3. Dữ liệu người dùng ở thẻ SD, mỗi file có số phiên bản; đọc lỗi thì giữ nguyên file cũ (đổi tên `.bad`)
   và chạy tiếp với dữ liệu rỗng, không làm treo máy.
4. Chuỗi giao diện EN + VI qua I18n và bảng thuật ngữ; không chép câu dài của CrossPink.
5. Không làm giới hạn sạc pin. Không làm thanh điều hướng/dock màn chính trong đợt này.
