/*
 * ============================================================================
 * Berkas    : transaksi.cpp
 * Deskripsi : Implementasi utilitas tanggal, peminjaman (F3), pengembalian &
 *             denda (F4), rekap 2D (F7), laporan rekursif (F8), serta simpan/
 *             muat berkas teks (Fitur Tambahan).
 * ============================================================================
 */
#include "sipus.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <limits>
using namespace std;

// ============================================================================
// UTILITAS TANGGAL & MANAJEMEN MEMORI TRANSAKSI
// ============================================================================

// Menentukan tahun kabisat (Gregorian: habis dibagi 400, atau 4 bukan 100)
static bool kabisat(int tahun) {
    return (tahun % 4 == 0 && tahun % 100 != 0) || (tahun % 400 == 0);
}

// Mengembalikan jumlah hari sah pada bulan tertentu (termasuk Feb kabisat)
static int hariDalamBulan(int bulan, int tahun) {
    int jumlah[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (bulan == 2 && kabisat(tahun)) return 29;
    return jumlah[bulan - 1];
}

// Memvalidasi rentang tahun, bulan, dan tanggal kalender yang sah
bool tanggalValid(const Tanggal& t) {
    if (t.tahun < 1900 || t.tahun > 2100) return false;
    if (t.bulan < 1 || t.bulan > 12) return false;
    if (t.hari < 1 || t.hari > hariDalamBulan(t.bulan, t.tahun)) return false;
    return true;
}

/*
 * Mengonversi tanggal Gregorian menjadi Julian Day Number (hari absolut).
 * Dipakai agar selisih tanggal lintas bulan/tahun/kabisat cukup dihitung
 * lewat pengurangan dua bilangan bulat secara presisi.
 */
static int keHariJulian(const Tanggal& t) {
    int a = (14 - t.bulan) / 12;
    int y = t.tahun + 4800 - a;
    int m = t.bulan + 12 * a - 3;
    return t.hari + (153 * m + 2) / 5 + 365 * y
           + y / 4 - y / 100 + y / 400 - 32045;
}

// Menghitung tanggal batas kembali dengan menambahkan hari secara kalender
Tanggal tambahHari(const Tanggal& t, int hari) {
    Tanggal hasil = t;
    for (int i = 0; i < hari; i++) {
        hasil.hari++;
        if (hasil.hari > hariDalamBulan(hasil.bulan, hasil.tahun)) {
            hasil.hari = 1;
            hasil.bulan++;
            if (hasil.bulan > 12) {
                hasil.bulan = 1;
                hasil.tahun++;
            }
        }
    }
    return hasil;
}

void inisialisasi(DaftarTransaksi& d, int kapasitasAwal) {
    if (kapasitasAwal <= 0) kapasitasAwal = 4;
    d.data = new Transaksi[kapasitasAwal];
    d.n = 0;
    d.kapasitas = kapasitasAwal;
}

static void perbesarTransaksi(DaftarTransaksi& d) {
    int kapBaru = (d.kapasitas == 0) ? 4 : d.kapasitas * 2;
    Transaksi* baru = new Transaksi[kapBaru];
    for (int i = 0; i < d.n; i++) {
        baru[i] = d.data[i];
    }
    delete[] d.data;
    d.data = baru;
    d.kapasitas = kapBaru;
}

void bebaskan(DaftarTransaksi& d) {
    delete[] d.data;
    d.data = nullptr;
    d.n = 0;
    d.kapasitas = 0;
}

// ============================================================================
// F3: PEMINJAMAN BUKU
// ============================================================================

/*
 * Memproses peminjaman buku baru.
 * Menggunakan pointer ke elemen Buku & Anggota asli agar perubahan stok,
 * counter sedangDipinjam, totalDipinjam, dan sedangPinjam langsung sinkron.
 */
bool pinjamBuku(DaftarTransaksi& t, DaftarBuku& b, DaftarAnggota& a,
                const string& idAg, const string& kodeBk,
                const Tanggal& tgl) {
    if (!tanggalValid(tgl)) return false;

    Anggota* ag = cariAnggota(a, idAg);
    if (ag == nullptr) return false;                // Anggota tidak ada

    Buku* bk = cariKode(b, kodeBk);
    if (bk == nullptr) return false;                // Buku tidak ditemukan

    if (bk->stok <= 0) return false;                // Stok habis
    if (ag->sedangPinjam >= MAKS_PINJAM) return false; // Capai batas 3

    if (t.n == t.kapasitas) {
        perbesarTransaksi(t);
    }

    // Buat record transaksi baru dengan status belum selesai
    Transaksi tr;
    tr.nomor = t.n + 1;
    tr.idAnggota = idAg;
    tr.kodeBuku = kodeBk;
    tr.tglPinjam = tgl;
    tr.tglKembali = {0, 0, 0};
    tr.selesai = false;
    tr.denda = 0;

    t.data[t.n] = tr;
    t.n++;

    // Perbarui state buku dan anggota secara bersamaan
    bk->stok--;
    bk->totalDipinjam++;
    bk->sedangDipinjam++;
    ag->sedangPinjam++;
    return true;
}

// ============================================================================
// F4: PENGEMBALIAN BUKU & PERHITUNGAN DENDA
// ============================================================================

// Mengembalikan selisih hari (negatif jika tanggal akhir mendahului awal)
int selisihHari(const Tanggal& awal, const Tanggal& akhir) {
    return keHariJulian(akhir) - keHariJulian(awal);
}

// Menghitung hari telat & denda lewat parameter keluaran (pass-by-reference)
void hitungKeterlambatan(const Tanggal& tglPinjam,
                         const Tanggal& tglKembali,
                         int& terlambat, int& denda) {
    int lama = selisihHari(tglPinjam, tglKembali);
    if (lama > LAMA_PINJAM) {
        terlambat = lama - LAMA_PINJAM;
        denda = terlambat * DENDA_HARIAN;
    } else {
        terlambat = 0;
        denda = 0;
    }
}

// Memproses pengembalian berdasarkan nomor transaksi & update stok/pinjaman
bool kembalikanBuku(DaftarTransaksi& t, DaftarBuku& b, DaftarAnggota& a,
                    int nomor, const Tanggal& tgl) {
    if (!tanggalValid(tgl)) return false;

    int idx = -1;
    for (int i = 0; i < t.n; i++) {
        if (t.data[i].nomor == nomor) {
            idx = i;
            break;
        }
    }
    if (idx == -1) return false;                       // Transaksi tak ada
    if (t.data[idx].selesai) return false;             // Sudah selesai
    if (selisihHari(t.data[idx].tglPinjam, tgl) < 0) { // Tanggal mundur
        return false;
    }

    int terlambat = 0, denda = 0;
    hitungKeterlambatan(t.data[idx].tglPinjam, tgl, terlambat, denda);

    t.data[idx].tglKembali = tgl;
    t.data[idx].selesai = true;
    t.data[idx].denda = denda;

    // Kembalikan stok buku dan kurangi jumlah pinjaman aktif
    Buku* bk = cariKode(b, t.data[idx].kodeBuku);
    if (bk != nullptr) {
        bk->stok++;
        if (bk->sedangDipinjam > 0) bk->sedangDipinjam--;
    }

    Anggota* ag = cariAnggota(a, t.data[idx].idAnggota);
    if (ag != nullptr && ag->sedangPinjam > 0) {
        ag->sedangPinjam--;
    }
    return true;
}

// ============================================================================
// F7: LAPORAN REKAP 2D (KATEGORI x BULAN)
// ============================================================================

// Mengisi matriks rekap[5][12] dari histori transaksi (kategori x bulan)
void isiRekap(const DaftarTransaksi& t, const DaftarBuku& b,
              int rekap[][JML_BULAN]) {
    // Nolkan seluruh sel matriks sebelum dihitung ulang
    for (int i = 0; i < JML_KATEGORI; i++) {
        for (int j = 0; j < JML_BULAN; j++) {
            rekap[i][j] = 0;
        }
    }
    for (int i = 0; i < t.n; i++) {
        const Buku* bk = cariKodeConst(b, t.data[i].kodeBuku);
        if (bk != nullptr) {
            int kat = bk->kategori;
            int bln = t.data[i].tglPinjam.bulan - 1; // Bulan 1..12 -> 0..11
            if (kat >= 0 && kat < JML_KATEGORI &&
                bln >= 0 && bln < JML_BULAN) {
                rekap[kat][bln]++;
            }
        }
    }
}

// Menampilkan tabel rekap 2D beserta total baris, kolom, & kategori populer
void tampilRekap(const int rekap[][JML_BULAN],
                 const string namaKategori[]) {
    const string namaBulan[JML_BULAN] = {
        "Jan", "Feb", "Mar", "Apr", "Mei", "Jun",
        "Jul", "Agu", "Sep", "Okt", "Nov", "Des"
    };
    int totalKolom[JML_BULAN] = {0};
    int totalSemua = 0;
    int idxPopuler = 0;
    int maksKat = -1;

    cout << "\nREKAP PEMINJAMAN PER KATEGORI DAN BULAN\n";
    cout << left << setw(14) << "Kategori";
    for (int j = 0; j < JML_BULAN; j++) {
        cout << right << setw(5) << namaBulan[j];
    }
    cout << right << setw(7) << "Total" << "\n";
    cout << string(81, '-') << "\n";

    for (int i = 0; i < JML_KATEGORI; i++) {
        int totalBaris = 0;
        cout << left << setw(14) << namaKategori[i];
        for (int j = 0; j < JML_BULAN; j++) {
            cout << right << setw(5) << rekap[i][j];
            totalBaris += rekap[i][j];
            totalKolom[j] += rekap[i][j];
        }
        cout << right << setw(7) << totalBaris << "\n";
        totalSemua += totalBaris;

        if (totalBaris > maksKat) {
            maksKat = totalBaris;
            idxPopuler = i;
        }
    }

    cout << string(81, '-') << "\n";
    cout << left << setw(14) << "Total";
    for (int j = 0; j < JML_BULAN; j++) {
        cout << right << setw(5) << totalKolom[j];
    }
    cout << right << setw(7) << totalSemua << "\n";

    if (totalSemua == 0) {
        cout << ">> Kategori terpopuler: Belum ada transaksi\n";
    } else {
        cout << ">> Kategori terpopuler: " << namaKategori[idxPopuler]
             << " (" << maksKat << " peminjaman)\n";
    }
}

// ============================================================================
// F8: FUNGSI REKURSIF PADA ARRAY OF STRUCT
// ============================================================================

/*
 * Menjumlahkan seluruh denda transaksi secara rekursif dari akhir ke awal.
 * Base case     : n <= 0 -> kembalikan 0.
 * Recursive step: arr[n-1].denda + totalDendaRekursif(arr, n - 1).
 */
int totalDendaRekursif(const Transaksi arr[], int n) {
    if (n <= 0) return 0;
    return arr[n - 1].denda + totalDendaRekursif(arr, n - 1);
}

/*
 * Mencetak riwayat transaksi satu anggota secara rekursif dari idx ke n-1.
 * Parameter 'jumlah' (pass-by-reference) menghitung transaksi yang cocok.
 */
void riwayatAnggotaRekursif(const Transaksi arr[], int idx, int n,
                            const string& idAg, int& jumlah) {
    if (idx >= n) return; // Base case: seluruh elemen telah ditelusuri

    if (arr[idx].idAnggota == idAg) {
        jumlah++;
        cout << "#" << arr[idx].nomor
             << " | Buku: " << arr[idx].kodeBuku
             << " | Pinjam: " << arr[idx].tglPinjam.hari << "/"
             << arr[idx].tglPinjam.bulan << "/" << arr[idx].tglPinjam.tahun
             << " | Status: " << (arr[idx].selesai ? "Selesai" : "Dipinjam")
             << " | Denda: Rp" << arr[idx].denda << "\n";
    }
    // Recursive step: lanjutkan pemeriksaan ke indeks berikutnya
    riwayatAnggotaRekursif(arr, idx + 1, n, idAg, jumlah);
}

// ============================================================================
// FITUR TAMBAHAN: PENYIMPANAN & PEMUATAN BERKAS (<fstream>)
// ============================================================================

// Helper buang sisa karakter hingga akhir baris (aman lintas CRLF / LF)
static void buangSisaBaris(istream& in) {
    in.ignore(numeric_limits<streamsize>::max(), '\n');
}

// Menyimpan buku, anggota, dan transaksi ke 3 berkas teks sesuai prefix
bool simpanData(const DaftarBuku& b, const DaftarAnggota& a,
                const DaftarTransaksi& t, const string& prefix) {
    ofstream fb(prefix + "_buku.txt");
    ofstream fa(prefix + "_anggota.txt");
    ofstream ft(prefix + "_transaksi.txt");
    if (!fb || !fa || !ft) return false;

    fb << b.n << "\n";
    for (int i = 0; i < b.n; i++) {
        fb << b.data[i].kode << "\n"
           << b.data[i].judul << "\n"
           << b.data[i].penulis << "\n"
           << b.data[i].kategori << " " << b.data[i].tahun << " "
           << b.data[i].stok << " " << b.data[i].totalDipinjam << " "
           << b.data[i].sedangDipinjam << "\n";
    }

    fa << a.n << "\n";
    for (int i = 0; i < a.n; i++) {
        fa << a.data[i].id << "\n"
           << a.data[i].nama << "\n"
           << a.data[i].prodi << "\n"
           << a.data[i].sedangPinjam << "\n";
    }

    ft << t.n << "\n";
    for (int i = 0; i < t.n; i++) {
        ft << t.data[i].nomor << "\n"
           << t.data[i].idAnggota << "\n"
           << t.data[i].kodeBuku << "\n"
           << t.data[i].tglPinjam.hari << " "
           << t.data[i].tglPinjam.bulan << " "
           << t.data[i].tglPinjam.tahun << "\n"
           << t.data[i].tglKembali.hari << " "
           << t.data[i].tglKembali.bulan << " "
           << t.data[i].tglKembali.tahun << "\n"
           << (t.data[i].selesai ? 1 : 0) << " "
           << t.data[i].denda << "\n";
    }
    return true;
}

/*
 * Memuat data dari 3 berkas teks ke wadah sementara terlebih dahulu.
 * Bersifat atomik: jika berkas rusak di tengah jalan, data lama tetap aman
 * dan memori sementara langsung dibebaskan tanpa memory leak.
 */
bool muatData(DaftarBuku& b, DaftarAnggota& a, DaftarTransaksi& t,
              const string& prefix) {
    ifstream fb(prefix + "_buku.txt");
    ifstream fa(prefix + "_anggota.txt");
    ifstream ft(prefix + "_transaksi.txt");
    if (!fb || !fa || !ft) return false;

    DaftarBuku tmpB;
    DaftarAnggota tmpA;
    DaftarTransaksi tmpT;
    inisialisasi(tmpB, 4);
    inisialisasi(tmpA, 4);
    inisialisasi(tmpT, 4);

    // Lambda pembersihan terpusat bila terjadi kegagalan baca berkas
    auto batalMuat = [&]() {
        bebaskan(tmpB);
        bebaskan(tmpA);
        bebaskan(tmpT);
        return false;
    };

    int jml = 0;

    // 1. Muat data buku
    if (!(fb >> jml) || jml < 0) return batalMuat();
    buangSisaBaris(fb);
    for (int i = 0; i < jml; i++) {
        Buku bk;
        if (!getline(fb, bk.kode) || !getline(fb, bk.judul) ||
            !getline(fb, bk.penulis)) {
            return batalMuat();
        }
        if (!(fb >> bk.kategori >> bk.tahun >> bk.stok
                 >> bk.totalDipinjam >> bk.sedangDipinjam)) {
            return batalMuat();
        }
        buangSisaBaris(fb);
        tambahBuku(tmpB, bk);
    }

    // 2. Muat data anggota
    if (!(fa >> jml) || jml < 0) return batalMuat();
    buangSisaBaris(fa);
    for (int i = 0; i < jml; i++) {
        Anggota ag;
        if (!getline(fa, ag.id) || !getline(fa, ag.nama) ||
            !getline(fa, ag.prodi)) {
            return batalMuat();
        }
        if (!(fa >> ag.sedangPinjam)) return batalMuat();
        buangSisaBaris(fa);
        tambahAnggota(tmpA, ag);
    }

    // 3. Muat data transaksi
    if (!(ft >> jml) || jml < 0) return batalMuat();
    buangSisaBaris(ft);
    for (int i = 0; i < jml; i++) {
        Transaksi tr;
        int selesaiInt = 0;
        if (!(ft >> tr.nomor)) return batalMuat();
        buangSisaBaris(ft);
        if (!getline(ft, tr.idAnggota) || !getline(ft, tr.kodeBuku)) {
            return batalMuat();
        }
        if (!(ft >> tr.tglPinjam.hari >> tr.tglPinjam.bulan
                 >> tr.tglPinjam.tahun)) {
            return batalMuat();
        }
        if (!(ft >> tr.tglKembali.hari >> tr.tglKembali.bulan
                 >> tr.tglKembali.tahun)) {
            return batalMuat();
        }
        if (!(ft >> selesaiInt >> tr.denda)) return batalMuat();
        buangSisaBaris(ft);

        tr.selesai = (selesaiInt != 0);
        if (tmpT.n == tmpT.kapasitas) {
            perbesarTransaksi(tmpT);
        }
        tmpT.data[tmpT.n] = tr;
        tmpT.n++;
    }

    // Bebaskan data lama sebelum mengganti pointer dengan data hasil muat
    bebaskan(b);
    bebaskan(a);
    bebaskan(t);
    b = tmpB;
    a = tmpA;
    t = tmpT;
    return true;
}
