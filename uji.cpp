/*
 * ============================================================================
 * Berkas    : uji.cpp
 * Deskripsi : Pengujian otomatis (26 kasus uji) mencakup seluruh fitur wajib
 *             F1-F8, fitur tambahan (Merge Sort & fstream), validasi kasus
 *             penolakan, serta verifikasi pembebasan memori dinamis.
 * ============================================================================
 */
#include <iostream>
#include "sipus.h"
using namespace std;

int lulus = 0, gagal = 0;

// Helper pencatat hasil setiap kasus uji
void cek(bool kondisi, const string& nama) {
    cout << (kondisi ? "[LULUS] " : "[GAGAL] ") << nama << "\n";
    kondisi ? lulus++ : gagal++;
}

int main() {
    DaftarBuku d;
    DaftarAnggota a;
    DaftarTransaksi t;

    // Kapasitas awal 2 agar mekanisme pembesaran otomatis pasti terpicu
    inisialisasi(d, 2);
    inisialisasi(a, 2);
    inisialisasi(t, 2);

    // --- Pengujian F1: Kelola Buku & Validasi ---
    tambahBuku(d, {"BK-002", "Struktur Data", "Wati", 0, 2024, 3, 0, 0});
    tambahBuku(d, {"BK-001", "Algoritma", "Budi", 0, 2023, 1, 0, 0});
    tambahBuku(d, {"BK-003", "Basis Data", "Sari", 1, 2022, 2, 0, 0});
    tambahBuku(d, {"BK-004", "Jaringan Komputer", "Andi", 2, 2021, 0, 0, 0});
    cek(d.n == 4 && d.kapasitas >= 4,
        "F1: array dinamis buku membesar otomatis");

    Buku ganda = {"BK-001", "X", "Y", 0, 2020, 1, 0, 0};
    cek(!tambahBuku(d, ganda), "F1: kode buku ganda ditolak");

    Buku formatSalah = {"B001", "X", "Y", 0, 2020, 1, 0, 0};
    cek(!tambahBuku(d, formatSalah), "F1: format kode buku salah ditolak");

    cek(ubahBuku(d, "BK-003", "Basis Data Lanjut", "Sari", 1, 2023, 2) &&
        cariKode(d, "BK-003")->judul == "Basis Data Lanjut",
        "F1: ubah data buku berhasil");

    // --- Pengujian F2: Kelola Anggota & Validasi ---
    tambahAnggota(a, {"AG-001", "Rina", "Teknik Komputer", 0});
    tambahAnggota(a, {"AG-002", "Doni", "Teknologi Informasi", 0});
    tambahAnggota(a, {"AG-003", "Lina", "Informatika", 0});
    cek(a.n == 3 && a.kapasitas >= 3,
        "F2: array dinamis anggota membesar otomatis");

    cek(!tambahAnggota(a, {"AG-001", "Duplikat", "TI", 0}),
        "F2: ID anggota ganda ditolak");

    cek(ubahAnggota(a, "AG-002", "Doni Pratama", "Sistem Informasi") &&
        cariAnggota(a, "AG-002")->nama == "Doni Pratama",
        "F2: ubah data anggota berhasil");

    // --- Pengujian F3: Peminjaman Buku & Aturan Bisnis ---
    Tanggal tglPinjam = {3, 11, 2026};
    cek(pinjamBuku(t, d, a, "AG-001", "BK-001", tglPinjam) &&
        cariKode(d, "BK-001")->stok == 0 &&
        cariAnggota(a, "AG-001")->sedangPinjam == 1,
        "F3: peminjaman valid memperbarui stok & anggota");

    cek(!pinjamBuku(t, d, a, "AG-001", "BK-004", tglPinjam),
        "F3: peminjaman buku stok 0 ditolak");
    cek(!pinjamBuku(t, d, a, "AG-999", "BK-002", tglPinjam),
        "F3: peminjaman anggota tidak ada ditolak");
    cek(!hapusBuku(d, "BK-001"),
        "F1: buku yang sedang dipinjam tidak boleh dihapus");

    // Penuhi kuota 3 buku untuk AG-001 lalu uji penolakan buku ke-4
    pinjamBuku(t, d, a, "AG-001", "BK-002", tglPinjam);
    pinjamBuku(t, d, a, "AG-001", "BK-003", tglPinjam);
    cek(!pinjamBuku(t, d, a, "AG-001", "BK-002", tglPinjam),
        "F3: peminjaman buku ke-4 ditolak (batas 3)");

    // --- Pengujian F4: Pengembalian & Perhitungan Denda ---
    Tanggal tepatWaktu = {10, 11, 2026}; // Selisih tepat 7 hari -> Rp0
    cek(kembalikanBuku(t, d, a, 1, tepatWaktu) &&
        t.data[0].denda == 0 &&
        cariKode(d, "BK-001")->stok == 1,
        "F4: pengembalian tepat waktu denda Rp0");

    Tanggal terlambat = {13, 11, 2026};  // Telat 3 hari -> Rp3000
    cek(kembalikanBuku(t, d, a, 2, terlambat) && t.data[1].denda == 3000,
        "F4: pengembalian terlambat 3 hari denda Rp3000");

    cek(!kembalikanBuku(t, d, a, 1, terlambat),
        "F4: pengembalian transaksi selesai ditolak");

    Tanggal mundur = {1, 11, 2026};
    cek(!kembalikanBuku(t, d, a, 3, mundur),
        "F4: tanggal kembali sebelum tanggal pinjam ditolak");

    cek(hapusBuku(d, "BK-004") && cariKode(d, "BK-004") == nullptr,
        "F1: hapus buku tidak dipinjam berhasil");

    // --- Pengujian F7: Rekap 2D Kategori x Bulan ---
    int rekap[JML_KATEGORI][JML_BULAN];
    isiRekap(t, d, rekap);
    cek(rekap[0][10] == 2 && rekap[1][10] == 1,
        "F7: rekap 2D kategori x bulan akurat");

    // --- Pengujian F8: Fungsi Rekursif Total Denda & Riwayat Anggota ---
    cek(totalDendaRekursif(t.data, t.n) == 3000,
        "F8: total denda rekursif akurat");

    int jmlRiwayat = 0;
    riwayatAnggotaRekursif(t.data, 0, t.n, "AG-001", jmlRiwayat);
    cek(jmlRiwayat == 3, "F8: riwayat transaksi anggota rekursif akurat");
