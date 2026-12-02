/*
 * ============================================================================
 * Berkas    : sipus.h
 * Deskripsi : Header utama SiPus (Sistem Peminjaman Perpustakaan Mini).
 *             Berisi konstanta aturan bisnis, definisi struct data & wadah
 *             array dinamis, serta prototipe seluruh fungsi modul.
 * ============================================================================
 */
#ifndef SIPUS_H
#define SIPUS_H

#include <string>
using namespace std;

// --- Konstanta Aturan Bisnis & Ukuran Tabel Rekap ---
const int JML_KATEGORI = 5;    // Jumlah baris matriks rekap 2D
const int JML_BULAN    = 12;   // Jumlah kolom matriks rekap 2D (Jan..Des)
const int MAKS_PINJAM  = 3;    // Batas maksimal buku dipinjam per anggota
const int DENDA_HARIAN = 1000; // Tarif denda keterlambatan per hari (Rupiah)
const int LAMA_PINJAM  = 7;    // Durasi pinjam standar tanpa denda (hari)

// inline (C++17) mencegah error multiple definition di banyak berkas .cpp
inline const string NAMA_KATEGORI[JML_KATEGORI] = {
    "Pemrograman", "Basis Data", "Jaringan", "Matematika", "Umum"
};

// --- Definisi Tipe Data Entitas (Struct & Struct Bersarang) ---
struct Tanggal {
    int hari, bulan, tahun;
};

struct Buku {
    string kode;            // Kode unik berformat "BK-xxx"
    string judul;
    string penulis;
    int kategori;           // Indeks 0..JML_KATEGORI-1 (NAMA_KATEGORI)
    int tahun;
    int stok;               // Jumlah eksemplar tersedia di rak
    int totalDipinjam;      // Akumulasi histori pinjam (urut populer)
    int sedangDipinjam = 0; // Eksemplar aktif dipinjam (syarat hapus buku)
};

struct Anggota {
    string id;              // ID unik berformat "AG-xxx"
    string nama;
    string prodi;
    int sedangPinjam;       // Jumlah buku aktif dipinjam (0..MAKS_PINJAM)
};

struct Transaksi {
    int nomor;              // Nomor urut transaksi
    string idAnggota;       // Relasi ke Anggota.id
    string kodeBuku;        // Relasi ke Buku.kode
    Tanggal tglPinjam;      // Struct bersarang: tanggal mulai pinjam
    Tanggal tglKembali;     // Struct bersarang: diisi saat buku kembali
    bool selesai;           // false = dipinjam, true = sudah dikembalikan
    int denda;              // Total denda keterlambatan (Rupiah)
};

// --- Pembungkus Array Dinamis (Heap) ---
// Menyimpan pointer data, jumlah elemen terisi (n), dan daya tampung
struct DaftarBuku {
    Buku* data;
    int n, kapasitas;
};

struct DaftarAnggota {
    Anggota* data;
    int n, kapasitas;
};

struct DaftarTransaksi {
    Transaksi* data;
    int n, kapasitas;
};

// ============================================================================
// PROTOTIPE FUNGSI MODUL BUKU (buku.cpp) - F1, F5, F6, Merge Sort
// ============================================================================
bool formatKodeBukuValid(const string& kode);
void inisialisasi(DaftarBuku& d, int kapasitasAwal);
void bebaskan(DaftarBuku& d);
bool tambahBuku(DaftarBuku& d, const Buku& b);
bool ubahBuku(DaftarBuku& d, const string& kode, const string& judulBaru,
              const string& penulisBaru, int kategoriBaru, int tahunBaru,
              int stokBaru);
bool hapusBuku(DaftarBuku& d, const string& kode);
void tampilBuku(const DaftarBuku& d);

// F5: Pencarian buku (linear, substring case-insensitive, binary search)
Buku* cariKode(DaftarBuku& d, const string& kode);
const Buku* cariKodeConst(const DaftarBuku& d, const string& kode);
void cariJudul(const DaftarBuku& d, const string& kata);
int hitungCariJudul(const DaftarBuku& d, const string& kata);
int binarySearchKode(const Buku arr[], int kiri, int kanan,
                     const string& kode);

// F6 & Fitur Tambahan: Pengurutan manual (Selection Sort & Merge Sort)
void urutkanKode(DaftarBuku& d);
void urutkanJudul(DaftarBuku& d);
void urutkanPopuler(DaftarBuku& d);
int urutkanKodeSederhana(DaftarBuku& d);
int mergeSortKode(DaftarBuku& d);

// ============================================================================
// PROTOTIPE FUNGSI MODUL ANGGOTA (anggota.cpp) - F2
// ============================================================================
bool formatIdAnggotaValid(const string& id);
void inisialisasi(DaftarAnggota& d, int kapasitasAwal);
void bebaskan(DaftarAnggota& d);
Anggota* cariAnggota(DaftarAnggota& d, const string& id);
const Anggota* cariAnggotaConst(const DaftarAnggota& d, const string& id);
bool tambahAnggota(DaftarAnggota& d, const Anggota& a);
bool ubahAnggota(DaftarAnggota& d, const string& id,
                 const string& namaBaru, const string& prodiBaru);
void tampilAnggota(const DaftarAnggota& d);

// ============================================================================
// PROTOTIPE FUNGSI MODUL TRANSAKSI (transaksi.cpp) - F3, F4, F7, F8, Berkas
// ============================================================================
bool tanggalValid(const Tanggal& t);
Tanggal tambahHari(const Tanggal& t, int hari);
void inisialisasi(DaftarTransaksi& d, int kapasitasAwal);
void bebaskan(DaftarTransaksi& d);
bool pinjamBuku(DaftarTransaksi& t, DaftarBuku& b, DaftarAnggota& a,
                const string& idAg, const string& kodeBk,
                const Tanggal& tgl);

// F4: Pengembalian & perhitungan denda
int selisihHari(const Tanggal& awal, const Tanggal& akhir);
void hitungKeterlambatan(const Tanggal& tglPinjam,
                         const Tanggal& tglKembali,
                         int& terlambat, int& denda);
bool kembalikanBuku(DaftarTransaksi& t, DaftarBuku& b, DaftarAnggota& a,
                    int nomor, const Tanggal& tgl);

// F7: Rekap 2D kategori x bulan
void isiRekap(const DaftarTransaksi& t, const DaftarBuku& b,
              int rekap[][JML_BULAN]);
void tampilRekap(const int rekap[][JML_BULAN],
                 const string namaKategori[]);

// F8: Laporan rekursif pada array of struct
int totalDendaRekursif(const Transaksi arr[], int n);
void riwayatAnggotaRekursif(const Transaksi arr[], int idx, int n,
                            const string& idAg, int& jumlah);

// Fitur Tambahan: Penyimpanan & pemuatan data berkas teks (<fstream>)
bool simpanData(const DaftarBuku& b, const DaftarAnggota& a,
                const DaftarTransaksi& t, const string& prefix);
bool muatData(DaftarBuku& b, DaftarAnggota& a,
              DaftarTransaksi& t, const string& prefix);

#endif // SIPUS_H