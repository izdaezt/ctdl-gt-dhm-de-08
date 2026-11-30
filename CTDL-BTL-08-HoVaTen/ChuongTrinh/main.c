/*
 * BÀI TẬP LỚN CTDL&GT - ĐỀ 08
 * Quản lý kinh doanh cửa hàng thời trang
 * Cấu trúc dữ liệu: Danh sách liên kết đơn
 *   - DSLK SanPham
 *   - DSLK HoaDon, mỗi HoaDon chứa 1 DSLK ChiTiet (nhiều mặt hàng)
 * Biên dịch: gcc -o quanlyshop main.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#ifdef _WIN32
#include <windows.h>
#endif

#define FILE_SP "sanpham.txt"
#define FILE_HD "hoadon.txt"
#define DAI 128

/* ======================= KHAI BAO CAU TRUC ======================= */
typedef struct { int ngay, thang, nam; } Ngay;

typedef struct SanPham {
    char ma[16];
    char ten[64];
    char loai[32];
    char size[8];
    long long giaBan;
    int soLuong;               /* số lượng tồn kho */
    struct SanPham *next;
} SanPham;

typedef struct ChiTiet {
    char maSP[16];
    int soLuong;
    long long donGia;          /* giá tại thời điểm bán */
    struct ChiTiet *next;
} ChiTiet;

typedef struct HoaDon {
    char ma[16];
    Ngay ngay;
    char tenKH[64];
    char sdt[16];
    ChiTiet *dsCT;             /* danh sách mặt hàng của hóa đơn */
    struct HoaDon *next;
} HoaDon;

typedef int (*SoSanhSP)(const SanPham *, const SanPham *);
typedef int (*SoSanhHD)(const HoaDon *, const HoaDon *);

/* ======================= TIỆN ÍCH NHẬP XUẤT ======================= */

/* Đo độ dài chuỗi UTF-8: đếm số ký tự UTF-8 (để căn lề cột có dấu tiếng Việt) */
int doDaiUTF8(const char *s) {
    int n = 0;
    for (; *s; s++) if (((unsigned char)*s & 0xC0) != 0x80) n++;
    return n;
}

/* In chuỗi căn trái: in chuỗi trái, căn lề theo số ký tự (cắt nếu quá dài) */
void inTrai(const char *s, int rong) {
    int dem = 0;
    while (*s && dem < rong) {
        putchar(*s++); 
        while (((unsigned char)*s & 0xC0) == 0x80) putchar(*s++);
        dem++;
    }
    for (; dem < rong; dem++) putchar(' ');
}

/* In chuỗi căn phải: in chuỗi phải */
void inPhai(const char *s, int rong) {
    for (int i = doDaiUTF8(s); i < rong; i++) putchar(' ');
    printf("%s", s);
}

/* Định dạng tiền: 1250000 -> 1.250.000 */
void dinhDangTien(long long v, char *out) {
    char tmp[32];
    int j = 0;
    sprintf(tmp, "%lld", v < 0 ? -v : v);
    int len = (int)strlen(tmp);
    if (v < 0) out[j++] = '-';
    for (int i = 0; i < len; i++) {
        if (i > 0 && (len - i) % 3 == 0) out[j++] = '.';
        out[j++] = tmp[i];
    }
    out[j] = '\0';
}

/* In tiền căn phải */
void inTien(long long v, int rong) {
    char b[32];
    dinhDangTien(v, b);
    inPhai(b, rong);
}

/* In đường gạch ngang */
void gach(int n) {
    for (int i = 0; i < n; i++) putchar('-');
    putchar('\n');
}

/* Làm sạch chuỗi: bỏ ký tự xuống dòng và thay '|' (ký tự phân cách file) bằng khoảng trắng */
void lamSach(char *s) {
    s[strcspn(s, "\r\n")] = '\0';
    for (; *s; s++) if (*s == '|') *s = ' ';
}

/* Đọc một dòng: đọc 1 dòng có lời nhắc */
void docDong(const char *loiNhac, char *buf, int n) {
    printf("%s", loiNhac);
    if (!fgets(buf, n, stdin)) { printf("\n"); exit(0); }   /* hết dữ liệu nhập (EOF) thì thoát */
    lamSach(buf);
}

/* Đọc số nguyên long long; dòng rỗng -> trả về 0 và *rong = 1 */
long long docSo(const char *loiNhac, int *rong) {
    char buf[DAI];
    char *end;
    long long v;
    if (rong) *rong = 0;
    for (;;) {
        docDong(loiNhac, buf, sizeof buf);
        if (buf[0] == '\0' && rong) { *rong = 1; return 0; }
        v = strtoll(buf, &end, 10);
        if (end != buf && *end == '\0' && v >= 0) return v;
        printf("  Giá trị không hợp lệ, vui lòng nhập lại!\n");
    }
}

/* Đọc số nguyên kiểu int */
int docInt(const char *loiNhac) { return (int)docSo(loiNhac, NULL); }

/* Tạm dừng màn hình */
void tamDung(void) {
    char buf[DAI];
    docDong("\nNhấn Enter để tiếp tục...", buf, sizeof buf);
}

/* Giải mã ký tự UTF-8: giải mã 1 ký tự UTF-8 thành mã Unicode và dịch con trỏ sang ký tự kế tiếp */
unsigned giaiMa(const char **p) {
    const unsigned char *s = (const unsigned char *)*p;
    unsigned c = s[0];
    int n = c >= 0xF0 ? 3 : (c >= 0xE0 ? 2 : (c >= 0xC0 ? 1 : 0)), k = 0;
    if (n) c &= (0x3F >> n);
    while (k < n && (s[k + 1] & 0xC0) == 0x80) { c = (c << 6) | (s[k + 1] & 0x3F); k++; }
    *p += k + 1;
    return c;
}

/* Đổi chữ hoa thành chữ thường (gồm cả chữ có dấu tiếng Việt) */
unsigned hoaThanhThuong(unsigned c) {
    if (c >= 'A' && c <= 'Z') return c + 32;
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return c + 32;                 /* À Á Â Ã È É Ê Ì Í Ò Ó Ô Õ Ù Ú Ý */
    if ((c == 0x102 || c == 0x110 || c == 0x128 || c == 0x168)) return c + 1; /* Ă Đ Ĩ Ũ */
    if (c == 0x1A0 || c == 0x1AF) return c + 1;                              /* Ơ Ư */
    if (c >= 0x1EA0 && c <= 0x1EF9 && c % 2 == 0) return c + 1;              /* Ạ Ả Ấ Ầ ... */
    return c;
}

/* Bỏ dấu tiếng Việt: bỏ dấu: ký tự có dấu tiếng Việt (chữ thường) -> chữ cái gốc */
unsigned boDau(unsigned c) {
    const char *nhom[] = {"àáạảãâầấậẩẫăằắặẳẵ", "èéẹẻẽêềếệểễ", "ìíịỉĩ", "òóọỏõôồốộổỗơờớợởỡ", "ùúụủũưừứựửữ", "ỳýỵỷỹ", "đ"};
    const char goc[] = "aeiouyd";
    for (int i = 0; i < 7; i++)
        for (const char *p = nhom[i]; *p;)
            if (giaiMa(&p) == c) return (unsigned)goc[i];
    return c;
}

/* Kiểm tra chuỗi có chứa chuỗi con: tìm chuỗi con, không phân biệt hoa/thường và không phân biệt dấu */
int chuaChuoi(const char *s, const char *mau) {
    if (*mau == '\0') return 1;
    for (; *s; giaiMa(&s)) {
        const char *a = s, *b = mau;
        int khop = 1;
        while (*a && *b) {
            if (boDau(hoaThanhThuong(giaiMa(&a))) != boDau(hoaThanhThuong(giaiMa(&b)))) { khop = 0; break; }
        }
        if (khop && *b == '\0') return 1;
    }
    return 0;
}

/* Kiểm tra hai chuỗi cùng giá trị: so sánh bằng nhau, không phân biệt hoa/thường */
int cungChuoi(const char *a, const char *b) {
    while (*a && *b)
        if (hoaThanhThuong(giaiMa(&a)) != hoaThanhThuong(giaiMa(&b))) return 0;
    return *a == *b;
}

/* So sánh chữ theo bảng chữ cái tiếng Việt: so sánh để sắp xếp theo bảng chữ cái tiếng Việt (bỏ qua dấu và hoa/thường) */
int soSanhChu(const char *a, const char *b) {
    while (*a && *b) {
        unsigned x = boDau(hoaThanhThuong(giaiMa(&a))), y = boDau(hoaThanhThuong(giaiMa(&b)));
        if (x != y) return x < y ? -1 : 1;
    }
    if (*a != *b) return *a ? 1 : -1;
    return strcmp(a, b);
}

/* ======================= NGÀY THÁNG ======================= */
/* Kiểm tra ngày hợp lệ */
int ngayHopLe(Ngay d) {
    const int ngayTrongThang[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (d.nam < 1900 || d.nam > 2100 || d.thang < 1 || d.thang > 12 || d.ngay < 1) return 0;
    int max = ngayTrongThang[d.thang - 1];
    if (d.thang == 2 && ((d.nam % 4 == 0 && d.nam % 100 != 0) || d.nam % 400 == 0)) max = 29;
    return d.ngay <= max;
}

/* Tạo khóa so sánh ngày */
long khoaNgay(Ngay d) { return d.nam * 10000L + d.thang * 100 + d.ngay; }

/* Đọc ngày tháng: nhập ngày dd/mm/yyyy; dòng rỗng -> trả 0 (giữ giá trị cũ) */
int docNgay(const char *loiNhac, Ngay *d, int choPhepRong) {
    char buf[DAI];
    Ngay t;
    for (;;) {
        docDong(loiNhac, buf, sizeof buf);
        if (buf[0] == '\0' && choPhepRong) return 0;
        if (sscanf(buf, "%d/%d/%d", &t.ngay, &t.thang, &t.nam) == 3 && ngayHopLe(t)) {
            *d = t;
            return 1;
        }
        printf("  Ngày không hợp lệ (dạng dd/mm/yyyy), nhập lại!\n");
    }
}

/* ======================= SẢN PHẨM ======================= */

/* Tìm sản phẩm theo mã (trả về nút) */
SanPham *timSP(SanPham *head, const char *ma) {
    for (; head; head = head->next)
        if (cungChuoi(head->ma, ma)) return head;
    return NULL;
}

/* Thêm sản phẩm vào cuối danh sách: thêm 1 node vào cuối danh sách */
void themCuoiSP(SanPham **head, SanPham *moi) {
    moi->next = NULL;
    if (!*head) { *head = moi; return; }
    SanPham *p = *head;
    while (p->next) p = p->next;
    p->next = moi;
}

/* Đếm số sản phẩm */
int demSP(SanPham *head) {
    int n = 0;
    for (; head; head = head->next) n++;
    return n;
}

/* Nhập một sản phẩm: nhập thông tin 1 sản phẩm; trả về NULL nếu hủy */
SanPham *nhapMotSP(SanPham *head) {
    SanPham *sp = (SanPham *)calloc(1, sizeof(SanPham));
    char buf[DAI];
    for (;;) {
        docDong("  Mã sản phẩm: ", buf, sizeof buf);
        if (buf[0] == '\0') { free(sp); return NULL; }
        if (timSP(head, buf)) { printf("  Mã đã tồn tại, nhập mã khác (Enter để hủy)!\n"); continue; }
        strncpy(sp->ma, buf, sizeof sp->ma - 1);
        break;
    }
    docDong("  Tên sản phẩm: ", sp->ten, sizeof sp->ten);
    docDong("  Loại (Áo/Quần/Váy/Phụ kiện...): ", sp->loai, sizeof sp->loai);
    docDong("  Size (S/M/L/XL...): ", sp->size, sizeof sp->size);
    sp->giaBan = docSo("  Giá bán (VND): ", NULL);
    sp->soLuong = docInt("  Số lượng tồn: ");
    return sp;
}

/* Nhập danh sách n sản phẩm */
void nhapDSSP(SanPham **head) {
    int n = docInt("Nhập số sản phẩm muốn thêm: ");
    for (int i = 1; i <= n; i++) {
        printf("Sản phẩm thứ %d:\n", i);
        SanPham *sp = nhapMotSP(*head);
        if (!sp) { printf("  Đã hủy.\n"); break; }
        themCuoiSP(head, sp);
    }
}

/* In tiêu đề bảng sản phẩm */
void inTieuDeSP(void) {
    gach(100);
    printf("| "); inTrai("STT", 3);
    printf(" | "); inTrai("Mã", 8);
    printf(" | "); inTrai("Tên sản phẩm", 30);
    printf(" | "); inTrai("Loại", 10);
    printf(" | "); inTrai("Size", 4);
    printf(" | "); inPhai("Giá bán", 11);
    printf(" | "); inPhai("Tồn", 5);
    printf(" |\n");
    gach(100);
}

/* In một dòng sản phẩm */
void inDongSP(const SanPham *p, int stt) {
    char so[16];
    sprintf(so, "%d", stt);
    printf("| "); inPhai(so, 3);
    printf(" | "); inTrai(p->ma, 8);
    printf(" | "); inTrai(p->ten, 30);
    printf(" | "); inTrai(p->loai, 10);
    printf(" | "); inTrai(p->size, 4);
    printf(" | "); inTien(p->giaBan, 11);
    sprintf(so, "%d", p->soLuong);
    printf(" | "); inPhai(so, 5);
    printf(" |\n");
}

/* In danh sách sản phẩm */
void inDSSP(SanPham *head) {
    if (!head) { printf("Danh sách sản phẩm rỗng!\n"); return; }
    inTieuDeSP();
    int stt = 1;
    for (SanPham *p = head; p; p = p->next) inDongSP(p, stt++);
    gach(100);
    printf("Tổng cộng: %d sản phẩm\n", stt - 1);
}

/* Thêm sản phẩm */
void themSP(SanPham **head) {
    printf("--- THÊM SẢN PHẨM ---\n");
    SanPham *sp = nhapMotSP(*head);
    if (!sp) { printf("Đã hủy.\n"); return; }
    themCuoiSP(head, sp);
    printf("Đã thêm sản phẩm %s.\n", sp->ma);
}

/* Sửa sản phẩm: Enter để giữ nguyên giá trị cũ */
void suaSP(SanPham *head) {
    char buf[DAI];
    int rong;
    docDong("Nhập mã sản phẩm cần sửa: ", buf, sizeof buf);
    SanPham *sp = timSP(head, buf);
    if (!sp) { printf("Không tìm thấy sản phẩm!\n"); return; }
    printf("(Enter để giữ nguyên giá trị hiện tại)\n");
    printf("  Tên [%s]: ", sp->ten);
    docDong("", buf, sizeof buf); if (buf[0]) strncpy(sp->ten, buf, sizeof sp->ten - 1);
    printf("  Loại [%s]: ", sp->loai);
    docDong("", buf, sizeof buf); if (buf[0]) strncpy(sp->loai, buf, sizeof sp->loai - 1);
    printf("  Size [%s]: ", sp->size);
    docDong("", buf, sizeof buf); if (buf[0]) strncpy(sp->size, buf, sizeof sp->size - 1);
    printf("  Giá bán [%lld]: ", sp->giaBan);
    long long g = docSo("", &rong); if (!rong) sp->giaBan = g;
    printf("  Số lượng tồn [%d]: ", sp->soLuong);
    g = docSo("", &rong); if (!rong) sp->soLuong = (int)g;
    printf("Đã cập nhật sản phẩm.\n");
}

/* Kiểm tra sản phẩm có trong hóa đơn */
int spCoTrongHD(HoaDon *dsHD, const char *ma) {
    for (HoaDon *h = dsHD; h; h = h->next)
        for (ChiTiet *c = h->dsCT; c; c = c->next)
            if (cungChuoi(c->maSP, ma)) return 1;
    return 0;
}

/* Xóa sản phẩm (không cho xóa nếu đã nằm trong hóa đơn) */
void xoaSP(SanPham **head, HoaDon *dsHD) {
    char buf[DAI];
    docDong("Nhập mã sản phẩm cần xóa: ", buf, sizeof buf);
    SanPham *prev = NULL, *p = *head;
    while (p && !cungChuoi(p->ma, buf)) { prev = p; p = p->next; }
    if (!p) { printf("Không tìm thấy sản phẩm!\n"); return; }
    if (spCoTrongHD(dsHD, p->ma)) {
        printf("Không thể xóa: sản phẩm đã có trong hóa đơn!\n");
        return;
    }
    if (prev) prev->next = p->next; else *head = p->next;
    free(p);
    printf("Đã xóa sản phẩm.\n");
}

/* Giải phóng danh sách sản phẩm */
void giaiPhongSP(SanPham **head) {
    while (*head) { SanPham *t = *head; *head = t->next; free(t); }
}

/* ======================= HÓA ĐƠN ======================= */

/* Tìm hóa đơn theo mã (trả về nút) */
HoaDon *timHD(HoaDon *head, const char *ma) {
    for (; head; head = head->next)
        if (cungChuoi(head->ma, ma)) return head;
    return NULL;
}

/* Thêm hóa đơn vào cuối danh sách */
void themCuoiHD(HoaDon **head, HoaDon *moi) {
    moi->next = NULL;
    if (!*head) { *head = moi; return; }
    HoaDon *p = *head;
    while (p->next) p = p->next;
    p->next = moi;
}

/* Đếm số hóa đơn */
int demHD(HoaDon *head) {
    int n = 0;
    for (; head; head = head->next) n++;
    return n;
}

/* Đếm số chi tiết (mặt hàng) của hóa đơn */
int demCT(const HoaDon *h) {
    int n = 0;
    for (ChiTiet *c = h->dsCT; c; c = c->next) n++;
    return n;
}

/* Tính tổng tiền hóa đơn */
long long tongTienHD(const HoaDon *h) {
    long long t = 0;
    for (ChiTiet *c = h->dsCT; c; c = c->next) t += c->donGia * c->soLuong;
    return t;
}

/* Tính tổng số lượng hàng của hóa đơn */
int tongSLHD(const HoaDon *h) {
    int t = 0;
    for (ChiTiet *c = h->dsCT; c; c = c->next) t += c->soLuong;
    return t;
}

/* Tìm chi tiết hóa đơn theo mã sản phẩm */
ChiTiet *timCT(const HoaDon *h, const char *maSP) {
    for (ChiTiet *c = h->dsCT; c; c = c->next)
        if (cungChuoi(c->maSP, maSP)) return c;
    return NULL;
}

/* Thêm chi tiết vào cuối danh sách chi tiết hóa đơn */
void themCuoiCT(HoaDon *h, ChiTiet *moi) {
    moi->next = NULL;
    if (!h->dsCT) { h->dsCT = moi; return; }
    ChiTiet *p = h->dsCT;
    while (p->next) p = p->next;
    p->next = moi;
}

/* Giải phóng danh sách chi tiết hóa đơn */
void giaiPhongCT(ChiTiet *c) {
    while (c) { ChiTiet *t = c; c = c->next; free(t); }
}

/* Giải phóng danh sách hóa đơn */
void giaiPhongHD(HoaDon **head) {
    while (*head) {
        HoaDon *t = *head;
        *head = t->next;
        giaiPhongCT(t->dsCT);
        free(t);
    }
}

/* Thêm mặt hàng vào hóa đơn: thêm 1 mặt hàng vào hóa đơn (trừ tồn kho). Trả về 1 nếu thành công */
int themMatHang(HoaDon *h, SanPham *dsSP) {
    char buf[DAI];
    docDong("    Mã sản phẩm (Enter để kết thúc): ", buf, sizeof buf);
    if (buf[0] == '\0') return 0;
    SanPham *sp = timSP(dsSP, buf);
    if (!sp) { printf("    Không có sản phẩm này!\n"); return -1; }
    printf("    -> %s (giá %lld, tồn %d)\n", sp->ten, sp->giaBan, sp->soLuong);
    if (sp->soLuong <= 0) { printf("    Sản phẩm đã hết hàng!\n"); return -1; }
    int sl;
    do {
        sl = docInt("    Số lượng mua: ");
        if (sl <= 0 || sl > sp->soLuong) printf("    Số lượng phải từ 1 đến %d!\n", sp->soLuong);
    } while (sl <= 0 || sl > sp->soLuong);
    ChiTiet *c = timCT(h, sp->ma);
    if (c) c->soLuong += sl;          /* đã có trong hóa đơn -> cộng dồn */
    else {
        c = (ChiTiet *)calloc(1, sizeof(ChiTiet));
        strcpy(c->maSP, sp->ma);
        c->soLuong = sl;
        c->donGia = sp->giaBan;
        themCuoiCT(h, c);
    }
    sp->soLuong -= sl;
    return 1;
}

/* Thêm (lập) hóa đơn: lập hóa đơn mới (nhiều mặt hàng) */
void themHD(HoaDon **dsHD, SanPham *dsSP) {
    if (!dsSP) { printf("Chưa có sản phẩm để bán!\n"); return; }
    HoaDon *h = (HoaDon *)calloc(1, sizeof(HoaDon));
    char buf[DAI];
    printf("--- LẬP HÓA ĐƠN ---\n");
    for (;;) {
        docDong("  Mã hóa đơn: ", buf, sizeof buf);
        if (buf[0] == '\0') { free(h); printf("Đã hủy.\n"); return; }
        if (timHD(*dsHD, buf)) { printf("  Mã đã tồn tại!\n"); continue; }
        strncpy(h->ma, buf, sizeof h->ma - 1);
        break;
    }
    docNgay("  Ngày lập (dd/mm/yyyy): ", &h->ngay, 0);
    docDong("  Tên khách hàng: ", h->tenKH, sizeof h->tenKH);
    docDong("  Số điện thoại: ", h->sdt, sizeof h->sdt);
    printf("  Nhập các mặt hàng:\n");
    int kq;
    while ((kq = themMatHang(h, dsSP)) != 0) { (void)kq; }
    if (!h->dsCT) { free(h); printf("Hóa đơn không có mặt hàng, đã hủy.\n"); return; }
    themCuoiHD(dsHD, h);
    char t[32];
    dinhDangTien(tongTienHD(h), t);
    printf("Đã lập hóa đơn %s, tổng tiền: %s VND\n", h->ma, t);
}

/* In chi tiết 1 hóa đơn */
void inChiTietHD(const HoaDon *h, SanPham *dsSP) {
    gach(82);
    printf("HÓA ĐƠN: %s        Ngày: %02d/%02d/%04d\n", h->ma, h->ngay.ngay, h->ngay.thang, h->ngay.nam);
    printf("Khách hàng: %s        SDT: %s\n", h->tenKH, h->sdt);
    gach(82);
    printf("| "); inTrai("STT", 3);
    printf(" | "); inTrai("Mã SP", 8);
    printf(" | "); inTrai("Tên sản phẩm", 28);
    printf(" | "); inPhai("SL", 4);
    printf(" | "); inPhai("Đơn giá", 10);
    printf(" | "); inPhai("Thành tiền", 11);
    printf(" |\n");
    gach(82);
    int stt = 1;
    char so[16];
    for (ChiTiet *c = h->dsCT; c; c = c->next) {
        SanPham *sp = timSP(dsSP, c->maSP);
        sprintf(so, "%d", stt++);
        printf("| "); inPhai(so, 3);
        printf(" | "); inTrai(c->maSP, 8);
        printf(" | "); inTrai(sp ? sp->ten : "(đã xóa)", 28);
        sprintf(so, "%d", c->soLuong);
        printf(" | "); inPhai(so, 4);
        printf(" | "); inTien(c->donGia, 10);
        printf(" | "); inTien(c->donGia * c->soLuong, 11);
        printf(" |\n");
    }
    gach(82);
    char t[32];
    dinhDangTien(tongTienHD(h), t);
    printf("TỔNG TIỀN: %s VND\n", t);
}

/* In tiêu đề bảng hóa đơn */
void inTieuDeHD(void) {
    gach(86);
    printf("| "); inTrai("STT", 3);
    printf(" | "); inTrai("Mã HD", 8);
    printf(" | "); inTrai("Ngày", 10);
    printf(" | "); inTrai("Khách hàng", 24);
    printf(" | "); inPhai("Số mặt hàng", 11);
    printf(" | "); inPhai("Tổng tiền", 12);
    printf(" |\n");
    gach(86);
}

/* In một dòng hóa đơn */
void inDongHD(const HoaDon *h, int stt) {
    char so[16];
    sprintf(so, "%d", stt);
    printf("| "); inPhai(so, 3);
    printf(" | "); inTrai(h->ma, 8);
    sprintf(so, "%02d/%02d/%04d", h->ngay.ngay, h->ngay.thang, h->ngay.nam);
    printf(" | "); inTrai(so, 10);
    printf(" | "); inTrai(h->tenKH, 24);
    sprintf(so, "%d", demCT(h));
    printf(" | "); inPhai(so, 11);
    printf(" | "); inTien(tongTienHD(h), 12);
    printf(" |\n");
}

/* In danh sách hóa đơn */
void inDSHD(HoaDon *head) {
    if (!head) { printf("Danh sách hóa đơn rỗng!\n"); return; }
    inTieuDeHD();
    int stt = 1;
    for (HoaDon *h = head; h; h = h->next) inDongHD(h, stt++);
    gach(86);
    printf("Tổng cộng: %d hóa đơn\n", stt - 1);
}

/* Xem chi tiết một hóa đơn */
void xemChiTietHD(HoaDon *dsHD, SanPham *dsSP) {
    char buf[DAI];
    docDong("Nhập mã hóa đơn: ", buf, sizeof buf);
    HoaDon *h = timHD(dsHD, buf);
    if (!h) { printf("Không tìm thấy hóa đơn!\n"); return; }
    inChiTietHD(h, dsSP);
}

/* In chi tiết tất cả hóa đơn */
void inTatCaChiTietHD(HoaDon *dsHD, SanPham *dsSP) {
    if (!dsHD) { printf("Danh sách hóa đơn rỗng!\n"); return; }
    for (HoaDon *h = dsHD; h; h = h->next) { inChiTietHD(h, dsSP); printf("\n"); }
}

/* Sửa hóa đơn: thông tin chung, thêm / xóa / đổi số lượng mặt hàng */
void suaHD(HoaDon *dsHD, SanPham *dsSP) {
    char buf[DAI];
    docDong("Nhập mã hóa đơn cần sửa: ", buf, sizeof buf);
    HoaDon *h = timHD(dsHD, buf);
    if (!h) { printf("Không tìm thấy hóa đơn!\n"); return; }
    for (;;) {
        inChiTietHD(h, dsSP);
        printf("1. Sửa ngày, tên khách, SDT\n");
        printf("2. Thêm mặt hàng\n");
        printf("3. Xóa mặt hàng\n");
        printf("4. Đổi số lượng mặt hàng\n");
        printf("0. Xong\n");
        int ch = docInt("Chọn: ");
        if (ch == 0) return;
        if (ch == 1) {
            printf("(Enter để giữ nguyên)\n");
            docNgay("  Ngày (dd/mm/yyyy): ", &h->ngay, 1);
            printf("  Tên khách [%s]: ", h->tenKH);
            docDong("", buf, sizeof buf); if (buf[0]) strncpy(h->tenKH, buf, sizeof h->tenKH - 1);
            printf("  SDT [%s]: ", h->sdt);
            docDong("", buf, sizeof buf); if (buf[0]) strncpy(h->sdt, buf, sizeof h->sdt - 1);
        } else if (ch == 2) {
            themMatHang(h, dsSP);
        } else if (ch == 3) {
            docDong("  Mã sản phẩm cần xóa khỏi hóa đơn: ", buf, sizeof buf);
            ChiTiet *prev = NULL, *c = h->dsCT;
            while (c && !cungChuoi(c->maSP, buf)) { prev = c; c = c->next; }
            if (!c) { printf("  Không có mặt hàng này trong hóa đơn!\n"); continue; }
            if (!h->dsCT->next) { printf("  Hóa đơn phải còn ít nhất 1 mặt hàng!\n"); continue; }
            SanPham *sp = timSP(dsSP, c->maSP);
            if (sp) sp->soLuong += c->soLuong;          /* trả lại kho */
            if (prev) prev->next = c->next; else h->dsCT = c->next;
            free(c);
            printf("  Đã xóa mặt hàng.\n");
        } else if (ch == 4) {
            docDong("  Mã sản phẩm: ", buf, sizeof buf);
            ChiTiet *c = timCT(h, buf);
            if (!c) { printf("  Không có mặt hàng này trong hóa đơn!\n"); continue; }
            SanPham *sp = timSP(dsSP, c->maSP);
            int ton = sp ? sp->soLuong : 0;
            int sl;
            do {
                sl = docInt("  Số lượng mới: ");
                if (sl <= 0 || sl > c->soLuong + ton)
                    printf("  Số lượng phải từ 1 đến %d!\n", c->soLuong + ton);
            } while (sl <= 0 || sl > c->soLuong + ton);
            if (sp) sp->soLuong += c->soLuong - sl;
            c->soLuong = sl;
        }
    }
}

/* Xóa hóa đơn (hoàn lại tồn kho) */
void xoaHD(HoaDon **head, SanPham *dsSP) {
    char buf[DAI];
    docDong("Nhập mã hóa đơn cần xóa: ", buf, sizeof buf);
    HoaDon *prev = NULL, *h = *head;
    while (h && !cungChuoi(h->ma, buf)) { prev = h; h = h->next; }
    if (!h) { printf("Không tìm thấy hóa đơn!\n"); return; }
    for (ChiTiet *c = h->dsCT; c; c = c->next) {
        SanPham *sp = timSP(dsSP, c->maSP);
        if (sp) sp->soLuong += c->soLuong;
    }
    if (prev) prev->next = h->next; else *head = h->next;
    giaiPhongCT(h->dsCT);
    free(h);
    printf("Đã xóa hóa đơn và hoàn lại tồn kho.\n");
}

/* ======================= ĐỌC / GHI FILE ======================= */

/* Tách dòng theo dấu '|' */
int tach(char *line, char *f[], int max) {
    int n = 0;
    f[n++] = line;
    for (char *p = line; *p && n < max; p++)
        if (*p == '|') { *p = '\0'; f[n++] = p + 1; }
    return n;
}

/* Lưu danh sách sản phẩm ra file: định dạng: mã|tên|loại|size|giá|soluong */
int luuSP(SanPham *head, const char *tenFile) {
    FILE *f = fopen(tenFile, "w");
    if (!f) return 0;
    for (; head; head = head->next)
        fprintf(f, "%s|%s|%s|%s|%lld|%d\n", head->ma, head->ten, head->loai, head->size, head->giaBan, head->soLuong);
    fclose(f);
    return 1;
}

/* Đọc danh sách sản phẩm từ file */
int docSP(SanPham **head, const char *tenFile) {
    FILE *f = fopen(tenFile, "r");
    if (!f) return -1;
    giaiPhongSP(head);
    char line[512], *fl[8];
    int n = 0;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0' || tach(line, fl, 8) < 6) continue;
        SanPham *sp = (SanPham *)calloc(1, sizeof(SanPham));
        strncpy(sp->ma, fl[0], sizeof sp->ma - 1);
        strncpy(sp->ten, fl[1], sizeof sp->ten - 1);
        strncpy(sp->loai, fl[2], sizeof sp->loai - 1);
        strncpy(sp->size, fl[3], sizeof sp->size - 1);
        sp->giaBan = atoll(fl[4]);
        sp->soLuong = atoi(fl[5]);
        themCuoiSP(head, sp);
        n++;
    }
    fclose(f);
    return n;
}

/* Lưu danh sách hóa đơn ra file: định dạng: HD|mã|dd/mm/yyyy|tenKH|sdt|soChiTiet  rồi mỗi dòng: CT|maSP|soLuong|donGia */
int luuHD(HoaDon *head, const char *tenFile) {
    FILE *f = fopen(tenFile, "w");
    if (!f) return 0;
    for (; head; head = head->next) {
        fprintf(f, "HD|%s|%02d/%02d/%04d|%s|%s|%d\n", head->ma, head->ngay.ngay, head->ngay.thang,
                head->ngay.nam, head->tenKH, head->sdt, demCT(head));
        for (ChiTiet *c = head->dsCT; c; c = c->next)
            fprintf(f, "CT|%s|%d|%lld\n", c->maSP, c->soLuong, c->donGia);
    }
    fclose(f);
    return 1;
}

/* Đọc danh sách hóa đơn từ file */
int docHD(HoaDon **head, const char *tenFile) {
    FILE *f = fopen(tenFile, "r");
    if (!f) return -1;
    giaiPhongHD(head);
    char line[512], *fl[8];
    int n = 0;
    HoaDon *cur = NULL;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;
        int k = tach(line, fl, 8);
        if (strcmp(fl[0], "HD") == 0 && k >= 5) {
            cur = (HoaDon *)calloc(1, sizeof(HoaDon));
            strncpy(cur->ma, fl[1], sizeof cur->ma - 1);
            sscanf(fl[2], "%d/%d/%d", &cur->ngay.ngay, &cur->ngay.thang, &cur->ngay.nam);
            strncpy(cur->tenKH, fl[3], sizeof cur->tenKH - 1);
            strncpy(cur->sdt, fl[4], sizeof cur->sdt - 1);
            themCuoiHD(head, cur);
            n++;
        } else if (strcmp(fl[0], "CT") == 0 && k >= 4 && cur) {
            ChiTiet *c = (ChiTiet *)calloc(1, sizeof(ChiTiet));
            strncpy(c->maSP, fl[1], sizeof c->maSP - 1);
            c->soLuong = atoi(fl[2]);
            c->donGia = atoll(fl[3]);
            themCuoiCT(cur, c);
        }
    }
    fclose(f);
    return n;
}

/* Đọc dữ liệu từ file */
void docFile(SanPham **dsSP, HoaDon **dsHD) {
    int a = docSP(dsSP, FILE_SP), b = docHD(dsHD, FILE_HD);
    if (a < 0) printf("Không mở được file %s (danh sách sản phẩm để trống).\n", FILE_SP);
    else printf("Đã đọc %d sản phẩm từ %s.\n", a, FILE_SP);
    if (b < 0) printf("Không mở được file %s (danh sách hóa đơn để trống).\n", FILE_HD);
    else printf("Đã đọc %d hóa đơn từ %s.\n", b, FILE_HD);
}

/* Lưu dữ liệu ra file */
void luuFile(SanPham *dsSP, HoaDon *dsHD) {
    if (luuSP(dsSP, FILE_SP) && luuHD(dsHD, FILE_HD))
        printf("Đã lưu %d sản phẩm vào %s và %d hóa đơn vào %s.\n", demSP(dsSP), FILE_SP, demHD(dsHD), FILE_HD);
    else printf("Lỗi: không ghi được file!\n");
}

/* ======================= TÌM KIẾM ======================= */

/* Tìm sản phẩm theo tên (chứa chuỗi) */
void timSPTheoTen(SanPham *head) {
    char buf[DAI];
    docDong("Nhập từ khóa trong tên sản phẩm: ", buf, sizeof buf);
    int stt = 0;
    inTieuDeSP();
    for (SanPham *p = head; p; p = p->next)
        if (chuaChuoi(p->ten, buf)) inDongSP(p, ++stt);
    gach(100);
    printf("Tìm thấy %d sản phẩm.\n", stt);
}

/* Tìm sản phẩm theo mã */
void timSPTheoMa(SanPham *head) {
    char buf[DAI];
    docDong("Nhập mã sản phẩm: ", buf, sizeof buf);
    SanPham *p = timSP(head, buf);
    if (!p) { printf("Không tìm thấy!\n"); return; }
    inTieuDeSP(); inDongSP(p, 1); gach(100);
}

/* Tìm sản phẩm theo khoảng giá */
void timSPTheoGia(SanPham *head) {
    long long a = docSo("Giá từ: ", NULL), b = docSo("Giá đến: ", NULL);
    int stt = 0;
    inTieuDeSP();
    for (SanPham *p = head; p; p = p->next)
        if (p->giaBan >= a && p->giaBan <= b) inDongSP(p, ++stt);
    gach(100);
    printf("Tìm thấy %d sản phẩm.\n", stt);
}

/* Tìm sản phẩm theo loại */
void timSPTheoLoai(SanPham *head) {
    char buf[DAI];
    docDong("Nhập loại sản phẩm: ", buf, sizeof buf);
    int stt = 0;
    inTieuDeSP();
    for (SanPham *p = head; p; p = p->next)
        if (cungChuoi(p->loai, buf)) inDongSP(p, ++stt);
    gach(100);
    printf("Tìm thấy %d sản phẩm.\n", stt);
}

/* Tìm hóa đơn theo mã */
void timHDTheoMa(HoaDon *dsHD, SanPham *dsSP) {
    xemChiTietHD(dsHD, dsSP);
}

/* Tìm hóa đơn theo tên khách hàng */
void timHDTheoKhach(HoaDon *head) {
    char buf[DAI];
    docDong("Nhập tên khách hàng (hoặc một phần): ", buf, sizeof buf);
    int stt = 0;
    inTieuDeHD();
    for (HoaDon *h = head; h; h = h->next)
        if (chuaChuoi(h->tenKH, buf)) inDongHD(h, ++stt);
    gach(86);
    printf("Tìm thấy %d hóa đơn.\n", stt);
}

/* ======================= SẮP XẾP ======================= */

/* So sánh sản phẩm theo giá tăng dần */
int ssGiaTang(const SanPham *a, const SanPham *b) { return a->giaBan > b->giaBan ? 1 : (a->giaBan < b->giaBan ? -1 : 0); }

/* So sánh sản phẩm theo giá giảm dần */
int ssGiaGiam(const SanPham *a, const SanPham *b) { return ssGiaTang(b, a); }

/* So sánh sản phẩm theo tên A-Z */
int ssTenAZ(const SanPham *a, const SanPham *b) { return soSanhChu(a->ten, b->ten); }

/* So sánh sản phẩm theo số lượng tồn giảm dần */
int ssTonGiam(const SanPham *a, const SanPham *b) { return b->soLuong - a->soLuong; }

/* So sánh sản phẩm theo mã tăng dần */
int ssMaTang(const SanPham *a, const SanPham *b) { return strcmp(a->ma, b->ma); }

/* So sánh hóa đơn theo tổng tiền giảm dần */
int ssTongTienGiam(const HoaDon *a, const HoaDon *b) {
    long long x = tongTienHD(a), y = tongTienHD(b);
    return x < y ? 1 : (x > y ? -1 : 0);
}

/* So sánh hóa đơn theo ngày lập tăng dần */
int ssNgayTang(const HoaDon *a, const HoaDon *b) {
    long x = khoaNgay(a->ngay), y = khoaNgay(b->ngay);
    return x > y ? 1 : (x < y ? -1 : 0);
}

/* So sánh hóa đơn theo tên khách hàng A-Z */
int ssKhachAZ(const HoaDon *a, const HoaDon *b) { return soSanhChu(a->tenKH, b->tenKH); }

/* Sắp xếp sản phẩm: sắp xếp chọn (selection sort) trên DSLK bằng cách đổi dữ liệu giữa 2 node */
void sapXepSP(SanPham *head, SoSanhSP cmp) {
    for (SanPham *i = head; i && i->next; i = i->next) {
        SanPham *min = i;
        for (SanPham *j = i->next; j; j = j->next)
            if (cmp(j, min) < 0) min = j;
        if (min != i) {
            SanPham t = *i;
            SanPham *nI = i->next, *nM = min->next;
            *i = *min;   i->next = nI;
            *min = t;    min->next = nM;
        }
    }
}

/* Sắp xếp hóa đơn */
void sapXepHD(HoaDon *head, SoSanhHD cmp) {
    for (HoaDon *i = head; i && i->next; i = i->next) {
        HoaDon *min = i;
        for (HoaDon *j = i->next; j; j = j->next)
            if (cmp(j, min) < 0) min = j;
        if (min != i) {
            HoaDon t = *i;
            HoaDon *nI = i->next, *nM = min->next;
            *i = *min;   i->next = nI;
            *min = t;    min->next = nM;
        }
    }
}

/* ======================= LỚN NHẤT / NHỎ NHẤT ======================= */

/* In sản phẩm có giá trị bằng giá trị cho trước */
void inSPGiaTri(SanPham *head, long long giaTri, int theoGia) {
    inTieuDeSP();
    int stt = 0;
    for (SanPham *p = head; p; p = p->next)
        if ((theoGia ? p->giaBan : p->soLuong) == giaTri) inDongSP(p, ++stt);
    gach(100);
}

/* Tìm sản phẩm có giá trị lớn nhất / nhỏ nhất: mode: 1 = giá cao nhất, 2 = giá thấp nhất, 3 = tồn nhiều nhất, 4 = tồn ít nhất */
void timCucTriSP(SanPham *head, int mode) {
    if (!head) { printf("Danh sách sản phẩm rỗng!\n"); return; }
    int theoGia = (mode == 1 || mode == 2), max = (mode == 1 || mode == 3);
    long long best = theoGia ? head->giaBan : head->soLuong;
    for (SanPham *p = head->next; p; p = p->next) {
        long long v = theoGia ? p->giaBan : p->soLuong;
        if (max ? v > best : v < best) best = v;
    }
    const char *ten[] = {"", "giá bán CAO NHẤT", "giá bán THẤP NHẤT", "tồn kho NHIỀU NHẤT", "tồn kho ÍT NHẤT"};
    char t[32];
    dinhDangTien(best, t);
    printf("Sản phẩm có %s (%s):\n", ten[mode], t);
    inSPGiaTri(head, best, theoGia);
}

/* Tìm hóa đơn có tổng tiền lớn nhất / nhỏ nhất: mode: 1 = hóa đơn có tổng tiền lớn nhất, 2 = nhỏ nhất */
void timCucTriHD(HoaDon *head, SanPham *dsSP, int max) {
    if (!head) { printf("Danh sách hóa đơn rỗng!\n"); return; }
    long long best = tongTienHD(head);
    for (HoaDon *h = head->next; h; h = h->next) {
        long long v = tongTienHD(h);
        if (max ? v > best : v < best) best = v;
    }
    char t[32];
    dinhDangTien(best, t);
    printf("Hóa đơn có tổng tiền %s nhất (%s VND):\n", max ? "LỚN" : "NHỎ", t);
    for (HoaDon *h = head; h; h = h->next)
        if (tongTienHD(h) == best) inChiTietHD(h, dsSP);
}

/* ======================= TỔNG / TRUNG BÌNH / ĐẾM ======================= */

/* Tính tổng, trung bình, đếm */
void tongTrungBinhDem(SanPham *dsSP, HoaDon *dsHD, int mode) {
    char t[32];
    long long s = 0;
    int n = 0;
    switch (mode) {
    case 1:  /* tổng số lượng tồn kho */
        for (SanPham *p = dsSP; p; p = p->next) s += p->soLuong;
        printf("Tổng số lượng sản phẩm tồn kho: %lld\n", s);
        break;
    case 2:  /* tổng giá trị tồn kho */
        for (SanPham *p = dsSP; p; p = p->next) s += p->giaBan * p->soLuong;
        dinhDangTien(s, t);
        printf("Tổng giá trị hàng tồn kho: %s VND\n", t);
        break;
    case 3:  /* giá bán trung bình */
        for (SanPham *p = dsSP; p; p = p->next) { s += p->giaBan; n++; }
        dinhDangTien(n ? s / n : 0, t);
        printf("Giá bán trung bình của %d sản phẩm: %s VND\n", n, t);
        break;
    case 4:  /* đếm sản phẩm hết hàng */
        for (SanPham *p = dsSP; p; p = p->next) if (p->soLuong == 0) n++;
        printf("Số sản phẩm đã hết hàng: %d\n", n);
        break;
    case 5:  /* đếm hóa đơn */
        printf("Tổng số hóa đơn: %d\n", demHD(dsHD));
        break;
    case 6:  /* tổng doanh thu */
        for (HoaDon *h = dsHD; h; h = h->next) s += tongTienHD(h);
        dinhDangTien(s, t);
        printf("Tổng doanh thu: %s VND\n", t);
        break;
    case 7:  /* doanh thu trung bình / hóa đơn */
        for (HoaDon *h = dsHD; h; h = h->next) { s += tongTienHD(h); n++; }
        dinhDangTien(n ? s / n : 0, t);
        printf("Giá trị trung bình mỗi hóa đơn: %s VND\n", t);
        break;
    case 8:  /* tổng số lượng đã bán */
        for (HoaDon *h = dsHD; h; h = h->next) s += tongSLHD(h);
        printf("Tổng số sản phẩm đã bán: %lld\n", s);
        break;
    }
}

/* ======================= THỐNG KÊ THEO ĐIỀU KIỆN ======================= */

/* Thống kê sản phẩm sắp hết hàng: sản phẩm có tồn kho <= ngưỡng */
void thongKeSapHet(SanPham *head) {
    int nguong = docInt("Nhập ngưỡng tồn kho: ");
    int stt = 0;
    inTieuDeSP();
    for (SanPham *p = head; p; p = p->next)
        if (p->soLuong <= nguong) inDongSP(p, ++stt);
    gach(100);
    printf("Có %d sản phẩm tồn kho <= %d.\n", stt, nguong);
}

/* Thống kê hóa đơn có giá trị lớn: hóa đơn có tổng tiền >= X */
void thongKeHDLon(HoaDon *head) {
    long long x = docSo("Nhập giá trị tối thiểu của hóa đơn (VND): ", NULL);
    int stt = 0;
    inTieuDeHD();
    for (HoaDon *h = head; h; h = h->next)
        if (tongTienHD(h) >= x) inDongHD(h, ++stt);
    gach(86);
    printf("Có %d hóa đơn có tổng tiền >= %lld.\n", stt, x);
}

/* Thống kê doanh thu theo tháng: doanh thu từng tháng của 1 năm */
void thongKeThang(HoaDon *head) {
    int nam = docInt("Nhập năm cần thống kê: ");
    long long dt[13] = {0};
    int sl[13] = {0};
    for (HoaDon *h = head; h; h = h->next)
        if (h->ngay.nam == nam) { dt[h->ngay.thang] += tongTienHD(h); sl[h->ngay.thang]++; }
    gach(44);
    printf("| "); inTrai("Tháng", 6); printf(" | "); inPhai("Số HD", 6); printf(" | "); inPhai("Doanh thu", 16); printf(" |\n");
    gach(44);
    long long tong = 0;
    char so[16];
    for (int m = 1; m <= 12; m++) {
        sprintf(so, "%d", m);
        printf("| "); inTrai(so, 6);
        sprintf(so, "%d", sl[m]);
        printf(" | "); inPhai(so, 6);
        printf(" | "); inTien(dt[m], 16); printf(" |\n");
        tong += dt[m];
    }
    gach(44);
    char t[32];
    dinhDangTien(tong, t);
    printf("Tổng doanh thu năm %d: %s VND\n", nam, t);
}

/* Thống kê sản phẩm theo loại: số mẫu, tổng tồn, giá trị tồn */
void thongKeTheoLoai(SanPham *head) {
    gach(66);
    printf("| "); inTrai("Loại", 14); printf(" | "); inPhai("Số mẫu", 7); printf(" | "); inPhai("Tổng tồn", 9);
    printf(" | "); inPhai("Giá trị tồn", 16); printf(" |\n");
    gach(66);
    for (SanPham *p = head; p; p = p->next) {
        int daXet = 0;                           /* chỉ xử lý lần xuất hiện đầu tiên của mỗi loại */
        for (SanPham *q = head; q != p; q = q->next) if (cungChuoi(q->loai, p->loai)) { daXet = 1; break; }
        if (daXet) continue;
        int mau = 0, ton = 0;
        long long gt = 0;
        for (SanPham *q = p; q; q = q->next)
            if (cungChuoi(q->loai, p->loai)) { mau++; ton += q->soLuong; gt += q->giaBan * q->soLuong; }
        char so[16];
        printf("| "); inTrai(p->loai, 14);
        sprintf(so, "%d", mau); printf(" | "); inPhai(so, 7);
        sprintf(so, "%d", ton); printf(" | "); inPhai(so, 9);
        printf(" | "); inTien(gt, 16); printf(" |\n");
    }
    gach(66);
}

/* Thống kê số lượng bán theo sản phẩm: số lượng đã bán và doanh thu của từng sản phẩm */
void thongKeBanTheoSP(SanPham *dsSP, HoaDon *dsHD) {
    gach(70);
    printf("| "); inTrai("Mã", 8); printf(" | "); inTrai("Tên sản phẩm", 28); printf(" | ");
    inPhai("Đã bán", 6); printf(" | "); inPhai("Doanh thu", 14); printf(" |\n");
    gach(70);
    for (SanPham *p = dsSP; p; p = p->next) {
        int sl = 0;
        long long dt = 0;
        for (HoaDon *h = dsHD; h; h = h->next) {
            ChiTiet *c = timCT(h, p->ma);
            if (c) { sl += c->soLuong; dt += c->soLuong * c->donGia; }
        }
        char so[16];
        printf("| "); inTrai(p->ma, 8); printf(" | "); inTrai(p->ten, 28);
        sprintf(so, "%d", sl); printf(" | "); inPhai(so, 6);
        printf(" | "); inTien(dt, 14); printf(" |\n");
    }
    gach(70);
}

/* Thống kê chi tiêu theo khách hàng: tổng chi tiêu và số hóa đơn của từng khách hàng */
void thongKeTheoKhach(HoaDon *head) {
    gach(60);
    printf("| "); inTrai("Khách hàng", 26); printf(" | "); inPhai("Số HD", 6); printf(" | "); inPhai("Tổng chi tiêu", 16); printf(" |\n");
    gach(60);
    for (HoaDon *h = head; h; h = h->next) {
        int daXet = 0;
        for (HoaDon *q = head; q != h; q = q->next) if (cungChuoi(q->tenKH, h->tenKH)) { daXet = 1; break; }
        if (daXet) continue;
        int n = 0;
        long long s = 0;
        for (HoaDon *q = h; q; q = q->next)
            if (cungChuoi(q->tenKH, h->tenKH)) { n++; s += tongTienHD(q); }
        char so[16];
        printf("| "); inTrai(h->tenKH, 26);
        sprintf(so, "%d", n); printf(" | "); inPhai(so, 6);
        printf(" | "); inTien(s, 16); printf(" |\n");
    }
    gach(60);
}

/* Thống kê hóa đơn trong khoảng ngày: hóa đơn trong khoảng ngày và doanh thu */
void thongKeKhoangNgay(HoaDon *head) {
    Ngay a, b;
    docNgay("Từ ngày (dd/mm/yyyy): ", &a, 0);
    docNgay("Đến ngày (dd/mm/yyyy): ", &b, 0);
    int stt = 0;
    long long s = 0;
    inTieuDeHD();
    for (HoaDon *h = head; h; h = h->next)
        if (khoaNgay(h->ngay) >= khoaNgay(a) && khoaNgay(h->ngay) <= khoaNgay(b)) {
            inDongHD(h, ++stt);
            s += tongTienHD(h);
        }
    gach(86);
    char t[32];
    dinhDangTien(s, t);
    printf("Có %d hóa đơn, doanh thu %s VND.\n", stt, t);
}

/* ======================= MENU ======================= */

/* Menu quản lý sản phẩm */
void menuSanPham(SanPham **dsSP, HoaDon *dsHD) {
    for (;;) {
        printf("\n=== QUẢN LÝ SẢN PHẨM ===\n");
        printf("1. Nhập danh sách sản phẩm\n");
        printf("2. In danh sách sản phẩm\n");
        printf("3. Thêm sản phẩm\n");
        printf("4. Sửa sản phẩm\n");
        printf("5. Xóa sản phẩm\n");
        printf("0. Quay lại\n");
        int c = docInt("Chọn: ");
        if (c == 0) return;
        printf("\n");
        switch (c) {
            case 1: nhapDSSP(dsSP); break;
            case 2: inDSSP(*dsSP); break;
            case 3: themSP(dsSP); break;
            case 4: suaSP(*dsSP); break;
            case 5: xoaSP(dsSP, dsHD); break;
            default: printf("Lựa chọn không hợp lệ!\n");
        }
        tamDung();
    }
}

/* Menu quản lý hóa đơn */
void menuHoaDon(HoaDon **dsHD, SanPham *dsSP) {
    for (;;) {
        printf("\n=== QUẢN LÝ HÓA ĐƠN ===\n");
        printf("1. Lập hóa đơn mới\n");
        printf("2. In danh sách hóa đơn\n");
        printf("3. Xem chi tiết 1 hóa đơn\n");
        printf("4. In chi tiết tất cả hóa đơn\n");
        printf("5. Sửa hóa đơn\n");
        printf("6. Xóa hóa đơn\n");
        printf("0. Quay lại\n");
        int c = docInt("Chọn: ");
        if (c == 0) return;
        printf("\n");
        switch (c) {
            case 1: themHD(dsHD, dsSP); break;
            case 2: inDSHD(*dsHD); break;
            case 3: xemChiTietHD(*dsHD, dsSP); break;
            case 4: inTatCaChiTietHD(*dsHD, dsSP); break;
            case 5: suaHD(*dsHD, dsSP); break;
            case 6: xoaHD(dsHD, dsSP); break;
            default: printf("Lựa chọn không hợp lệ!\n");
        }
        tamDung();
    }
}

/* Menu tìm kiếm */
void menuTimKiem(SanPham *dsSP, HoaDon *dsHD) {
    for (;;) {
        printf("\n=== TÌM KIẾM ===\n");
        printf("1. Tìm sản phẩm theo tên\n");
        printf("2. Tìm sản phẩm theo mã\n");
        printf("3. Tìm sản phẩm theo khoảng giá\n");
        printf("4. Tìm sản phẩm theo loại\n");
        printf("5. Tìm hóa đơn theo mã\n");
        printf("6. Tìm hóa đơn theo tên khách hàng\n");
        printf("0. Quay lại\n");
        int c = docInt("Chọn: ");
        if (c == 0) return;
        printf("\n");
        switch (c) {
            case 1: timSPTheoTen(dsSP); break;
            case 2: timSPTheoMa(dsSP); break;
            case 3: timSPTheoGia(dsSP); break;
            case 4: timSPTheoLoai(dsSP); break;
            case 5: timHDTheoMa(dsHD, dsSP); break;
            case 6: timHDTheoKhach(dsHD); break;
            default: printf("Lựa chọn không hợp lệ!\n");
        }
        tamDung();
    }
}

/* Menu sắp xếp */
void menuSapXep(SanPham *dsSP, HoaDon *dsHD) {
    for (;;) {
        printf("\n=== SẮP XẾP ===\n");
        printf("1. Sản phẩm theo giá tăng dần\n");
        printf("2. Sản phẩm theo giá giảm dần\n");
        printf("3. Sản phẩm theo tên A-Z\n");
        printf("4. Sản phẩm theo số lượng tồn giảm dần\n");
        printf("5. Sản phẩm theo mã\n");
        printf("6. Hóa đơn theo tổng tiền giảm dần\n");
        printf("7. Hóa đơn theo ngày lập tăng dần\n");
        printf("8. Hóa đơn theo tên khách hàng A-Z\n");
        printf("0. Quay lại\n");
        int c = docInt("Chọn: ");
        if (c == 0) return;
        printf("\n");
        switch (c) {
            case 1: sapXepSP(dsSP, ssGiaTang); inDSSP(dsSP); break;
            case 2: sapXepSP(dsSP, ssGiaGiam); inDSSP(dsSP); break;
            case 3: sapXepSP(dsSP, ssTenAZ); inDSSP(dsSP); break;
            case 4: sapXepSP(dsSP, ssTonGiam); inDSSP(dsSP); break;
            case 5: sapXepSP(dsSP, ssMaTang); inDSSP(dsSP); break;
            case 6: sapXepHD(dsHD, ssTongTienGiam); inDSHD(dsHD); break;
            case 7: sapXepHD(dsHD, ssNgayTang); inDSHD(dsHD); break;
            case 8: sapXepHD(dsHD, ssKhachAZ); inDSHD(dsHD); break;
            default: printf("Lựa chọn không hợp lệ!\n");
        }
        tamDung();
    }
}

/* Menu lớn nhất / nhỏ nhất */
void menuCucTri(SanPham *dsSP, HoaDon *dsHD) {
    for (;;) {
        printf("\n=== LỚN NHẤT / NHỎ NHẤT ===\n");
        printf("1. Sản phẩm có giá bán cao nhất\n");
        printf("2. Sản phẩm có giá bán thấp nhất\n");
        printf("3. Sản phẩm tồn kho nhiều nhất\n");
        printf("4. Sản phẩm tồn kho ít nhất\n");
        printf("5. Hóa đơn có tổng tiền lớn nhất\n");
        printf("6. Hóa đơn có tổng tiền nhỏ nhất\n");
        printf("0. Quay lại\n");
        int c = docInt("Chọn: ");
        if (c == 0) return;
        printf("\n");
        if (c >= 1 && c <= 4) timCucTriSP(dsSP, c);
        else if (c == 5) timCucTriHD(dsHD, dsSP, 1);
        else if (c == 6) timCucTriHD(dsHD, dsSP, 0);
        else printf("Lựa chọn không hợp lệ!\n");
        tamDung();
    }
}

/* Menu tổng / trung bình / đếm */
void menuTong(SanPham *dsSP, HoaDon *dsHD) {
    for (;;) {
        printf("\n=== TỔNG / TRUNG BÌNH / ĐẾM ===\n");
        printf("1. Tổng số lượng tồn kho\n");
        printf("2. Tổng giá trị hàng tồn kho\n");
        printf("3. Giá bán trung bình của sản phẩm\n");
        printf("4. Đếm sản phẩm hết hàng\n");
        printf("5. Đếm số hóa đơn\n");
        printf("6. Tổng doanh thu\n");
        printf("7. Giá trị trung bình mỗi hóa đơn\n");
        printf("8. Tổng số sản phẩm đã bán\n");
        printf("0. Quay lại\n");
        int c = docInt("Chọn: ");
        if (c == 0) return;
        printf("\n");
        if (c >= 1 && c <= 8) tongTrungBinhDem(dsSP, dsHD, c);
        else printf("Lựa chọn không hợp lệ!\n");
        tamDung();
    }
}

/* Menu thống kê theo điều kiện */
void menuThongKe(SanPham *dsSP, HoaDon *dsHD) {
    for (;;) {
        printf("\n=== THỐNG KÊ THEO ĐIỀU KIỆN ===\n");
        printf("1. Sản phẩm có tồn kho <= ngưỡng\n");
        printf("2. Hóa đơn có tổng tiền >= X\n");
        printf("3. Doanh thu theo tháng trong năm\n");
        printf("4. Thống kê sản phẩm theo loại\n");
        printf("5. Số lượng đã bán & doanh thu theo sản phẩm\n");
        printf("6. Chi tiêu theo khách hàng\n");
        printf("7. Hóa đơn trong khoảng ngày\n");
        printf("0. Quay lại\n");
        int c = docInt("Chọn: ");
        if (c == 0) return;
        printf("\n");
        switch (c) {
            case 1: thongKeSapHet(dsSP); break;
            case 2: thongKeHDLon(dsHD); break;
            case 3: thongKeThang(dsHD); break;
            case 4: thongKeTheoLoai(dsSP); break;
            case 5: thongKeBanTheoSP(dsSP, dsHD); break;
            case 6: thongKeTheoKhach(dsHD); break;
            case 7: thongKeKhoangNgay(dsHD); break;
            default: printf("Lựa chọn không hợp lệ!\n");
        }
        tamDung();
    }
}

/* Menu chính: in menu chính */
void menuChinh(void) {
    printf("\n==========================================\n");
    printf("   QUẢN LÝ KINH DOANH CỬA HÀNG THỜI TRANG\n");
    printf("==========================================\n");
    printf("1. Quản lý sản phẩm\n");
    printf("2. Quản lý hóa đơn\n");
    printf("3. Tìm kiếm\n");
    printf("4. Sắp xếp\n");
    printf("5. Lớn nhất / Nhỏ nhất\n");
    printf("6. Tổng / Trung bình / Đếm\n");
    printf("7. Thống kê theo điều kiện\n");
    printf("8. Đọc dữ liệu từ file\n");
    printf("9. Lưu dữ liệu ra file\n");
    printf("0. Thoát\n");
}

/* Hàm chính của chương trình */
int main(void) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);    /* Hỗ trợ in ra UTF-8 */
    SetConsoleCP(CP_UTF8);          /* Hỗ trợ nhập UTF-8 */
#endif
    SanPham *dsSP = NULL;
    HoaDon *dsHD = NULL;
    docFile(&dsSP, &dsHD);                       /* tự động đọc dữ liệu khi khởi động */
    for (;;) {  /* For ;; dùng cho các vòng lặp mà điều kiện thoát nằm giữa thân vòng. */
        menuChinh();
        int c = docInt("Chọn chức năng: ");
        switch (c) {
            case 1: menuSanPham(&dsSP, dsHD); break;
            case 2: menuHoaDon(&dsHD, dsSP); break;
            case 3: menuTimKiem(dsSP, dsHD); break;
            case 4: menuSapXep(dsSP, dsHD); break;
            case 5: menuCucTri(dsSP, dsHD); break;
            case 6: menuTong(dsSP, dsHD); break;
            case 7: menuThongKe(dsSP, dsHD); break;
            case 8: docFile(&dsSP, &dsHD); tamDung(); break;
            case 9: luuFile(dsSP, dsHD); tamDung(); break;
            case 0: {
                char buf[DAI];
                docDong("Lưu dữ liệu trước khi thoát? (c/k): ", buf, sizeof buf);
                if (buf[0] == 'c' || buf[0] == 'C') luuFile(dsSP, dsHD);
                giaiPhongSP(&dsSP);
                giaiPhongHD(&dsHD);
                printf("Tạm biệt!\n");
                return 0;
            }
            default: printf("Lựa chọn không hợp lệ!\n");
        }
    }
}
