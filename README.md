# DemoOS 2.2

*Hệ điều hành "Demo" 32-bit chạy trong máy ảo*

**DemoOS 2.2** là một hệ điều hành nhỏ do tự viết bằng hợp ngữ (assembly), chạy thẳng trên phần cứng ảo QEMU — không cần Windows / DOS / Linux.

Bản 2.1 nối tiếp bản 2.0 (đồ họa 32-bit 1280x800, chuột thật, cửa sổ kéo/thu/đóng, menu Start, đồng hồ lớn, nghe nhạc, Terminal) với một loạt nâng cấp: chữ sắc nét hơn, compositor nhanh hơn (SSE2) giữ ~60 FPS khi mở nhiều ứng dụng, **thanh taskbar có nút cho từng cửa sổ đang mở**, hai ứng dụng mới (**Máy tính** và **Lịch**), thêm wallpaper **Aurora**, cảnh **TUNNEL** trong Demos, và màn hình **Shutting down** rồi tự tắt máy ảo QEMU. Bản mới nhất còn có: **game Snake**, **menu chuột phải** (desktop / taskbar / cửa sổ / icon), **kéo icon desktop**, phím **Windows** bật/tắt menu Start, và Terminal **mở ứng dụng theo tên**. Bản 2.2 ("như OS thật"): **Task Manager** (đồng hồ CPU/RAM chạy real-time, danh sách process, nút End Task), **màn hình bảo mật Ctrl+Alt+Del** (Lock / Task Manager / Restart / Shut down), **màn hình khoá** với đồng hồ lớn, và lệnh `tmgr` trong Terminal.

## 🚀 Cách chạy

- Cần cài **QEMU** (`qemu-system-i386`). Nháy đúp vào file `Demo OS.bat` trong thư mục dự án (hoặc bản sao trên Desktop).
- Một cửa sổ QEMU hiện ra, vùng vẽ đúng 1280x800 ở tỉ lệ 1:1 (nét, không mờ như cách phóng to cũ).
- Âm thanh: trình mở tự bật loa PC speaker qua SDL (hoặc DirectSound). Nếu máy không có thiết bị âm thanh, chương trình vẫn chạy bình thường (im lặng).
- Tắt máy: mở menu Start → **Shut Down** → màn hình "Shutting down..." chạy ~2 giây rồi QEMU tự thoát. Đóng cửa sổ QEMU cũng tắt ngay. Không ảnh hưởng gì đến Windows thật.

## 🖱️ Cách dùng

- **Di chuột**: con trỏ trong DemoOS đi theo con trỏ chuột thật, theo đúng tỉ lệ cửa sổ (không cần bấm để "grab" chuột). Con trỏ Windows vẫn tự do ra vào cửa sổ; bấm vào cửa sổ QEMU một lần để bàn phím nhận phím.
- **Cột icon bên trái màn hình (9 icon)**: Terminal, Paint, Music, Demos, Calculator, Calendar, Settings, About, Snake — click vào để mở ứng dụng; rê chuột lên icon sẽ hiện thẻ tên. **Kéo icon** để đổi chỗ (thả chuột giữ nguyên vị trí mới; click không kéo vẫn mở app; icon được kẹp trong màn hình).
- **Nút Start** (góc dưới-trái, thanh panel) hoặc **phím Windows**: mở/đóng menu gồm 10 ứng dụng (thêm Task Manager), Restart và Shut Down (có dòng tiêu đề "DemoOS 2.2  Desktop").
- **Ctrl+Alt+Del** (hoặc Ctrl+Shift+Esc): mở **màn hình bảo mật** toàn màn hình kiểu Windows — chọn *Lock* (khoá màn hình, chặn mọi thao tác cho tới khi bấm phím/click để mở), *Task Manager*, *Restart* hoặc *Shut down*; điều khiển bằng chuột, mũi tên + Enter, hoặc Esc để huỷ. Bấm Ctrl+Alt+Del lần nữa khi đang mở để đóng.
- **Menu chuột phải** (context menu):
  - Desktop: *Minimize All*, *Settings*.
  - Nút taskbar: *Focus / Restore*, *Minimize*, *Close*.
  - Cửa sổ (thanh tiêu đề): *Minimize*, *Close*.
  - Icon desktop: *Open*.
  - Click trái ra ngoài để đóng menu; chuột phải chỗ khác sẽ mở menu ở vị trí mới.
- **Thanh taskbar** (dải dưới cùng): mỗi cửa sổ đang mở có một nút icon riêng, xếp theo thứ tự mở. Cửa sổ đang hoạt động có vạch sáng xanh bên dưới; cửa sổ đã thu nhỏ bị làm mờ. Click nút taskbar: đưa cửa sổ lên trước; click lần nữa khi nó đang ở trên cùng: thu nhỏ; click tiếp: khôi phục. Đóng cửa sổ thì nút biến mất.
- **Cửa sổ**: kéo thanh tiêu đề để di chuyển; thanh tiêu đề có icon của ứng dụng; nút `__` thu nhỏ; nút `X` đóng; click lại icon / mục menu của một app đang mở để khôi phục và đưa lên focus (không mở trùng). Cửa sổ được xếp lớp thật sự: cửa sổ vừa click luôn nổi lên trên.
- **Bàn phím**: phím được gõ vào CỬA SỔ ĐANG HOẠT ĐỘNG (cửa sổ vừa click / vừa mở). Terminal nhận chữ để gõ lệnh; Calculator nhận số và phép tính; Calendar nhận phím mũi tên và T; Settings nhận các phím mũi tên.
- **Đồng hồ lớn** giữa màn hình: giờ:phút (số to), giây (xanh), bên dưới là ngày tháng đầy đủ (ví dụ "Monday, 28 December 2026"). Cửa sổ che lên đồng hồ; đóng/thu cửa sổ là đồng hồ hiện lại.
- **Thanh panel** có đồng hồ nhỏ chạy theo giờ thật (đồng bộ với đồng hồ lớn).

## 📱 Các ứng dụng

### 💻 Terminal

Cửa sổ dòng lệnh 60x20, gõ bằng bàn phím thật. Hỗ trợ Backspace, Shift, Caps Lock; nội dung tự cuộn khi dài quá 20 dòng.

| Lệnh | Tác dụng |
|---|---|
| `help` | Danh sách lệnh |
| `clear` | Xoá màn hình |
| `echo TEXT` | In ra TEXT (giữ nguyên chữ hoa/thường); `echo` không có TEXT thì in dòng trống |
| `date` | Ngày hiện tại |
| `time` | Giờ hiện tại |
| `ver` | Phiên bản hệ điều hành |
| `ls` | Liệt kê 10 ứng dụng |
| `whoami` | Người dùng hiện tại |
| `uptime` | Thời gian đã chạy |
| `reboot` | Khởi động lại desktop |
| `paint`, `music`, `demos`, `calc`, `cal`, `settings`, `about`, `snake`, `tmgr` | Mở ứng dụng tương ứng (app đã mở thì được khôi phục + focus) |

### 🎨 Paint

Vẽ bằng chuột trên khung 640x400, thanh công cụ 40px ở trên cùng:

- **12 màu** + nút **CLR** (xoá trắng, có thể hoàn tác) + nút **UNDO** (hoàn tác 1 bước: nét vẽ, đường, khung, tô màu, CLR; chữ UNDO mờ khi chưa có gì để hoàn tác).
- **5 công cụ**: `P` bút chì (nét 6px), `E` tẩy (nét 6px), `L` đường thẳng (2px), `R` khung chữ nhật (2px, chỉ viền), `F` tô màu vùng kín (flood fill, quét theo dòng nên tô kín cả khung hình chỉ ~0.2s). Nút đang chọn có viền xanh.
- Kéo chuột để vẽ; với `L`/`R` có xem trước ngay khi kéo (vẽ được mọi hướng), thả chuột là chốt. Màu/đường/khung không bao giờ tràn vào thanh công cụ.

### 🎵 Music

Trình phát chip-tune với danh sách **4 bài**: `Sunrise`, `Moonlight`, `Neon Drive`, `Lullaby`.

- Click vào từng dòng để chọn bài (bài đang chọn có vạch sáng bên trái); nút `<` / `>` để chuyển bài trước/sau; nút PAUSE/PLAY để tạm dừng.
- Visualizer 32 thanh màu nhảy theo nhạc (chỉ vẽ lại vùng thanh nhạc nên rất nhẹ CPU).
- Nhạc phát bằng loa máy thật (PIT channel 2 → PC speaker) và vẫn chạy khi minimise cửa sổ; đóng cửa sổ = tắt tiếng.

### 🎆 Demos

4 hiệu ứng cổ điển của phòng demo, chọn cảnh bằng 4 nút phía dưới cửa sổ:

- **STARS** — sao bắn toé từ tâm màn hình (warp)
- **PLASMA** — màu cầu vồng chuyển động (tính sẵn bảng màu, 60 FPS)
- **BALLS** — các quả bóng nảy
- **TUNNEL** — đường hầm ánh sáng

### 🧮 Calculator

Máy tính bỏ túi với bàn phím 4x5 (nút `=` rộng gấp đôi), màn hình 2 chữ số thập phân:

- Cộng, trừ, nhân, chia; đổi dấu `+/-`; phần trăm `%`; `C` xoá về 0.
- Chia cho 0 hoặc tràn số → hiện `Error`; bấm `Esc` hoặc `C` để làm lại.
- Dùng chuột hoặc bàn phím: số, `+ - * /`, `Enter`/`=`, `.`, `Esc`/`C` xoá hết, Backspace xoá chữ số cuối.

### 📅 Calendar

Lịch tháng hiện tại, đọc ngày giờ thật từ đồng hồ máy:

- Lưới tháng với thứ Hai → Chủ Nhật, ngày hôm nay được tô sáng.
- Nút `<` / `>` chuyển tháng (qua năm mới được tính đúng năm nhuận), nút **Today** quay về hôm nay.
- Bàn phím: mũi tên trái/phải chuyển tháng, lên/xuống chuyển năm, `T` về hôm nay.

### 🐍 Snake

Game rắn cổ điển trên lưới 40x25 ô (vừa khít vùng nội dung 640x400 của cửa sổ):

- Mũi tên (hoặc click) để bắt đầu / điều khiển; không cho phép quay đầu 180° trong cùng một bước (kể cả bấm nhanh 2 phím ngược nhau).
- Ăn thức ăn đỏ: điểm +1, rắn dài thêm 1 đốt (tối đa 255 đốt), thức ăn mới không bao giờ sinh đè lên thân.
- Chạm tường hoặc tự cắn thân → **Game Over** (hiện điểm cuối); bấm phím bất kỳ hoặc click để chơi lại.
- Đi vào ô đuôi đang rời ra trong cùng bước là hợp lệ (luật snake cổ điển). Tốc độ ~6.7 bước/giây; cửa sổ thu nhỏ thì game tạm dừng; Restart desktop sẽ đặt lại game.

### 📊 Task Manager

Quản lý tiến trình kiểu Windows:

- **2 đồng hồ chạy thật-time**: CPU và Memory (%, thanh màu) cập nhật mượt mỗi ~66ms bằng sóng tam giác giả lập tải.
- **Danh sách process**: 3 tiến trình hệ thống (System, Desktop Manager, Input Handler) + mọi cửa sổ đang mở (tên app, trạng thái Running, bộ nhớ KB giả lập theo ID cửa sổ). Danh sách tự cập nhật khi mở/đóng cửa sổ.
- Click dòng để chọn (tô sáng), nút **End Task** đóng cửa sổ đó; nút mờ đi khi không chọn gì hoặc chọn phải dòng hệ thống / chính nó (không tự sát được).
- Mở từ menu Start, từ màn hình Ctrl+Alt+Del, hoặc gõ `tmgr` trong Terminal.

### ⚙️ Settings

Tuỳ chỉnh desktop, áp dụng ngay lập tức:

| Tuỳ chọn | Giá trị |
|---|---|
| Wallpaper | Midnight (tím đêm) / Ocean (xanh biển) / Sunset (cam hoàng hôn) / Aurora (cực quang) |
| Desktop clock | On / Off (ẩn/hiện đồng hồ lớn) |
| Animations | On / Off (tạm đứng hình Demos/Music) |

Điều khiển bằng chuột (click ô chọn) hoặc bàn phím: Up/Down chọn dòng, Left/Right đổi giá trị. Thiết lập được giữ đến khi Restart / tắt máy.

### ℹ️ About

Giới thiệu DemoOS và danh sách điểm mới.

## 📁 Cấu trúc thư mục

```
os.img         "đĩa mềm" ảo chứa hệ điều hành (để khởi động)
boot.asm       stage 1 (512 byte): nạp kernel, tự nhận geometry đĩa mềm
kernel.asm     kernel 32-bit: khởi tạo phần cứng (kể cả SSE2/x87), gọi các module
defs.inc       hằng số + macro vẽ
video.inc      vẽ cơ bản: fill_rect/blit_rect (SSE2), draw_text (8-bit
               coverage), draw_text_clock, sprite_blit, draw_line
core.inc       VBE, định thời PIT, loa, chuột, hàng đợi bàn phím,
               đọc RTC (giờ + ngày tháng), dịch phím
intr.inc       IDT + PIC + xử lý ngắt IRQ0 (timer) / IRQ1 (bàn phím) /
               IRQ12 (chuột)
gui.inc        desktop, icon kéo được, menu chuột phải, đồng hồ lớn, cửa sổ,
               taskbar, menu Start (phím Windows), compositor theo vùng hư hại,
               vòng lặp vẽ chính, shutdown
apps.inc       nội dung các ứng dụng (Terminal, Paint, Music + 4 bài
               nhạc, Demos, Settings, About, Calculator, Calendar, Snake,
               Task Manager)
gen_assets.py  sinh font / 13 icon / con trỏ / bảng phím (keymap.asm)
assets.inc     nhúng các file .bin (font, icon, con trỏ) vào kernel
keymap.asm     bảng scancode -> ký tự (thường + Shift), tự sinh
sine.asm       bảng sin dùng cho màu / hiệu ứng
build.ps1      build (NASM -> os.img)
launch.ps1     mở QEMU kèm âm thanh, căn cửa sổ 1280x800 giữa màn hình
Demo OS.bat    lối tắt cho Windows: gọi launch.ps1
font_*.bin, icons32.bin, icons48.bin, cursor.bin  asset đã sinh
```

## ⚙️ Kỹ thuật (tóm tắt)

- **Hợp ngữ x86 32-bit** (protected mode, địa chỉ phẳng), hợp dịch NASM. Kernel ~448 KB nạp từ đĩa mềm ảo (boot sector tự nạp theo sector).
- **Đồ họa**: Bochs VBE linear framebuffer 1280x800x32 — pixel-perfect. Các lệnh sao chép khối (fill_rect/blit_rect) và plasma dùng SSE2 (`movdqu`), bật ở kernel.asm.
- **Input**: bàn phím PS/2 qua NGẮT IRQ1 — IRQ1 đưa scancode + trạng thái Shift/Caps/Ctrl vào hàng đợi vòng 64 mục; vòng lặp chính lấy phím ra và dịch thành ký tự ASCII (hoặc mã đặc biệt cho Enter/Backspace/mũi tên). Chuột dùng thiết bị "vmmouse" (toạ độ tuyệt đối của QEMU qua cổng vmport 0x5658): con trỏ guest khớp thẳng với con trỏ host, không cần QEMU chiếm (grab) chuột nên không bao giờ bị kẹt hay lệch; nếu máy ảo không có vmmouse thì tự quay về chuột PS/2 IRQ12.
- **Font / icon / con trỏ**: bitmap tự sinh. Chữ được vẽ khử răng cưa bằng coverage 8-bit (mỗi pixel alpha 0..255, gamma-sharpen 1.85) pha lên nền nên sắc nét, không bị vỡ nét: UI = Segoe UI Semibold 17px; tiêu đề = Bold 18px; terminal = Consolas 16px; đồng hồ lớn = Bold 112px (`font_clock.bin`); ngày = Semibold 21px (`font_date.bin`). Icon (48px trong menu Start, 32px trên desktop/taskbar/thanh tiêu đề) và con trỏ dùng sprite pha alpha.
- **Vòng lặp sự kiện "ngủ" bằng HLT**: CPU thức dậy khi có chuột/bàn phím hoặc tick 60 Hz của PIT channel 0 (IRQ0) → idle gần như không tốn CPU (~1–2%).
- **Compositor theo vùng hư hại (damage rect)**: mỗi thay đổi chỉ đánh dấu hình chữ nhật bị ảnh hưởng; vùng đó được dựng theo thứ tự: nền tĩnh BG_BASE → đồng hồ lớn giữa màn hình → cửa sổ (đúng thứ tự lớp) → menu Start → taskbar động → đồng hồ panel → LFB. Kéo cửa sổ/di chuột mượt ~60 fps, kể cả khi mở đủ 6 cửa sổ.
- **Cửa sổ**: mỗi cửa sổ có buffer 640x440 riêng (cấp phát động khi mở, giữ nguyên khi đổi thứ tự lớp); thứ tự lớp thay đổi bằng cách hoán đổi toàn bộ struct trong bảng cửa sổ. Mỗi cửa sổ có ID lúc tạo để nút taskbar giữ nguyên thứ tự.
- **Con trỏ**: save-under (cursor_bg) — ẩn trước khi vẽ lại, hiện sau cùng, nên chỉ cần 1 buffer màn hình (LFB) + 1 buffer nền tĩnh.
- **Nền tĩnh** (hình nền + icon desktop + panel gradient) vẽ lại khi đổi Wallpaper trong Settings.
- **Đồng hồ thật** đọc từ RTC (kể cả ngày/tháng/thứ), cập nhật mỗi giây qua damage rect nhỏ; QEMU chạy với `-rtc base=localtime` nên hiển thị đúng giờ máy thật. Lưu ý: RTC của QEMU trả mọi thanh ghi giờ/ngày ở dạng BCD (dù thanh ghi B báo DM=1), nên kernel luôn giải mã BCD và chờ hết cờ UIP trước khi đọc. Khi tắt Desktop clock thì vùng này không vẽ nữa.
- **Calculator** dùng số nguyên dấu phẩy tĩnh (nhân 100) cho cộng/trừ, và lệnh x87 (`fild/fmul/fdiv/fistp`) cho nhân/chia, kiểm tra tràn số và chia cho 0.
- **Calendar** tính thứ bằng thuật toán Sakamoto, kiểm tra năm nhuận, ngày hôm nay lấy từ RTC.
- **Nhạc chip-tune**: dữ liệu nốt (số chia PIT + độ dài theo tick 60 Hz) cho 4 bài, phát bằng PIT channel 2 → PC speaker thật. QEMU được bật `-machine pcspk-audiodev=snd0 -audiodev sdl,id=snd0` để tiếng loa đi ra loa thật của máy; dữ liệu âm thanh đã được kiểm chứng bằng cách ghi ra file WAV (đúng tần số các nốt).
- **Snake**: lưới 40x25 ô 16px, thân rắn lưu trong ring buffer 256 ô (mỗi ô 1 word: `cx | cy<<8`), đầu là chỉ số ring. Mỗi bước `snk_step` tính ô mới, kiểm tra tường/thân (bỏ qua ô đuôi đang rời ra), ăn thì tăng điểm/độ dài và sinh thức ăn mới bằng LCG có kiểm tra không đè thân. Game chỉ vẽ lại khi bàn cờ đổi (qua damage rect như mọi app khác), phím mũi tên đi qua keymap mở rộng (mã 128–131).
- **Bàn phím mở rộng (E0)**: `kbd_handler` nhận tiền tố E0 cho phím Windows (E0 5B/5C → cờ `win_key_pressed`, bật/tắt Start menu), Ctrl phải (E0 1D/9D → modifier Ctrl, không kẹt), phím mũi tên (E0 48/4B/4D/50 → mã 128–131), bỏ qua mã nhả và fake-Shift của PrintScreen. Phím **Del** cũng đi qua đường E0 (E0 53 — QEMU gửi Delete ở dạng extended), nên hotkey bảo mật phải bắt cả hai đường: E0 53 và 53.
- **Màn hình bảo mật / khoá**: `Ctrl+Alt+Del` (hoặc `Ctrl+Shift+Esc`) đặt cờ `sec_hotkey` trong IRQ1; vòng lặp chính nhận và mở overlay modal vẽ thẳng lên LFB, **đoạn hoàn toàn input** cho tới khi đóng (moá cửa sổ phía sau không nhận click/phím). Màn hình khoá giữ đồng hồ chạy và mở bằng phím/click bất kỳ. `soft_restart` reset sạch mọi trạng thái modal.
- **Restart** = khởi động lại mềm trong guest (xoá cửa sổ, dừng nhạc, xoá màn hình Terminal, đặt lại taskbar/Calculator/Calendar, đưa icon về cột mặc định, xoá trạng thái Snake/context menu, vẽ lại desktop) — KHÔNG reset phần cứng, nên chuột và bàn phím vẫn hoạt động bình thường ngay sau đó.
- **Shut Down** = hiện màn hình splash "Shutting down..." với thanh tiến trình chạy ~2 giây (dùng tick 60 Hz, HLT), sau đó gửi lệnh ACPI S5 (`out 0x604, 0x2000`) để QEMU tự thoát (kèm cổng Bochs 0x8900 dự phòng), cuối cùng vòng lặp HLT.

## 🔨 Tự build lại (tuỳ chọn)

Repo đã kèm sẵn `os.img` nên chỉ cần QEMU là chạy được ngay. Muốn build lại từ mã nguồn: cần **NASM** (trong PATH hoặc `C:\Program Files\NASM`), rồi chạy trong thư mục dự án:

```powershell
powershell -ExecutionPolicy Bypass -File build.ps1
```

Nó sẽ tạo lại `os.img` từ mã nguồn. Muốn sinh lại font/icon/keymap (cần Python + Pillow):

```powershell
python gen_assets.py
```

rồi build lại như trên.
