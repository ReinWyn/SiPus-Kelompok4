/*
 * ============================================================================
 * Berkas    : main.cpp
 * Deskripsi : Antarmuka menu interaktif CLI untuk program SiPus.
 *             Menangani validasi seluruh masukan pengguna dan memanggil fungsi
 *             dari modul buku, anggota, dan transaksi.
 * ============================================================================
 */
#include <iostream>
#include <limits>
#include "sipus.h"
using namespace std;

// ============================================================================
// HELPER VALIDASI MASUKAN PENGGUNA
// ============================================================================

/*
 * Membaca bilangan bulat dalam rentang [minVal, maxVal].
 * Membersihkan error flag cin dan sisa buffer input agar program tidak
 * terjebak infinite loop saat pengguna memasukkan huruf.
 */
static int bacaInt(const string& prompt, int minVal, int maxVal) {
    int nilai;
    while (true) {
        cout << prompt;
        if (cin >> nilai) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (nilai >= minVal && nilai <= maxVal) {
                return nilai;
            }
            cout << ">> Nilai harus di antara " << minVal
                 << " dan " << maxVal << ".\n";
        } else {
            if (cin.eof()) return minVal; // Keluar aman jika EOF
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << ">> Masukan tidak valid, harap masukkan angka.\n";
        }
    }
}

// Membaca satu baris teks penuh (termasuk spasi) & menolak masukan kosong
static string bacaTeks(const string& prompt) {
    string s;
    while (true) {
        cout << prompt;
        if (!getline(cin, s)) return "";
        if (!s.empty()) return s;
        cout << ">> Masukan tidak boleh kosong.\n";
    }
}

// Membaca tanggal format "dd mm yyyy" & memvalidasinya lewat tanggalValid()
static Tanggal bacaTanggal(const string& prompt) {
    Tanggal t;
    while (true) {
        cout << prompt;
        if (cin >> t.hari >> t.bulan >> t.tahun) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (tanggalValid(t)) return t;
            cout << ">> Tanggal tidak valid.\n";
        } else {
            if (cin.eof()) return {1, 1, 2026};
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << ">> Format tanggal salah. Gunakan hari bulan tahun"
                 << " (contoh: 3 11 2026).\n";
        }
    }
}

// ============================================================================
// SUB-MENU INTERAKTIF (F1 - F8 & FITUR TAMBAHAN)
// ============================================================================

// Sub-menu F1: Tambah, ubah, hapus, dan tampilkan data buku
static void menuBuku(DaftarBuku& buku) {
    int pil;
    do {
        cout << "\n--- Kelola Buku ---\n"
             << "1. Tambah Buku\n"
             << "2. Ubah Buku\n"
             << "3. Hapus Buku\n"
             << "4. Tampilkan Semua Buku\n"
             << "0. Kembali\n";
        pil = bacaInt("Pilihan: ", 0, 4);

        if (pil == 1) {
            Buku b;
            b.kode    = bacaTeks("Kode buku (BK-xxx) : ");
            b.judul   = bacaTeks("Judul              : ");
            b.penulis = bacaTeks("Penulis            : ");
            cout << "Kategori (0:Pemrograman, 1:Basis Data, 2:Jaringan,"
                 << " 3:Matematika, 4:Umum)\n";
            b.kategori = bacaInt("Pilih kategori     : ", 0,
                                 JML_KATEGORI - 1);
            b.tahun    = bacaInt("Tahun terbit       : ", 1900, 2100);
            b.stok     = bacaInt("Stok               : ", 0, 10000);
            b.totalDipinjam  = 0;
            b.sedangDipinjam = 0;

            if (tambahBuku(buku, b)) {
                cout << ">> Buku berhasil ditambahkan.\n";
            } else {
                cout << ">> Gagal menambah buku (format kode harus BK-xxx"
                     << " dan tidak boleh ganda).\n";
            }
        } else if (pil == 2) {
            string kode = bacaTeks("Kode buku yang diubah : ");
            if (cariKodeConst(buku, kode) == nullptr) {
                cout << ">> Buku tidak ditemukan.\n";
            } else {
                string judul   = bacaTeks("Judul baru    : ");
                string penulis = bacaTeks("Penulis baru  : ");
                cout << "Kategori (0:Pemrograman, 1:Basis Data,"
                     << " 2:Jaringan, 3:Matematika, 4:Umum)\n";
                int kat  = bacaInt("Kategori baru : ", 0, JML_KATEGORI - 1);
                int thn  = bacaInt("Tahun baru    : ", 1900, 2100);
                int stok = bacaInt("Stok baru     : ", 0, 10000);

                if (ubahBuku(buku, kode, judul, penulis, kat, thn, stok)) {
                    cout << ">> Data buku berhasil diperbarui.\n";
                } else {
                    cout << ">> Gagal memperbarui buku.\n";
                }
            }
        } else if (pil == 3) {
            string kode = bacaTeks("Kode buku yang dihapus : ");
            if (hapusBuku(buku, kode)) {
                cout << ">> Buku berhasil dihapus.\n";
            } else {
                cout << ">> Gagal menghapus buku (tidak ditemukan atau"
                     << " masih dipinjam).\n";
            }
        } else if (pil == 4) {
            tampilBuku(buku);
        }
    } while (pil != 0);
}

// Sub-menu F2: Tambah, ubah, dan tampilkan data anggota
static void menuAnggota(DaftarAnggota& anggota) {
    int pil;
    do {
        cout << "\n--- Kelola Anggota ---\n"
             << "1. Tambah Anggota\n"
             << "2. Ubah Anggota\n"
             << "3. Tampilkan Semua Anggota\n"
             << "0. Kembali\n";
        pil = bacaInt("Pilihan: ", 0, 3);

        if (pil == 1) {
            Anggota a;
            a.id    = bacaTeks("ID anggota (AG-xxx) : ");
            a.nama  = bacaTeks("Nama                : ");
            a.prodi = bacaTeks("Program Studi       : ");
            a.sedangPinjam = 0;

            if (tambahAnggota(anggota, a)) {
                cout << ">> Anggota berhasil ditambahkan.\n";
            } else {
                cout << ">> Gagal menambah anggota (format ID harus AG-xxx"
                     << " dan tidak boleh ganda).\n";
            }
        } else if (pil == 2) {
            string id = bacaTeks("ID anggota yang diubah : ");
            if (cariAnggotaConst(anggota, id) == nullptr) {
                cout << ">> Anggota tidak ditemukan.\n";
            } else {
                string nama  = bacaTeks("Nama baru  : ");
                string prodi = bacaTeks("Prodi baru : ");
                if (ubahAnggota(anggota, id, nama, prodi)) {
                    cout << ">> Data anggota berhasil diperbarui.\n";
                } else {
                    cout << ">> Gagal memperbarui anggota.\n";
                }
            }
        } else if (pil == 3) {
            tampilAnggota(anggota);
        }
    } while (pil != 0);
}

// Sub-menu F6 & Tambahan: Daftar, urutkan buku, & bandingkan Merge Sort
static void menuDaftarBuku(DaftarBuku& buku) {
    int pil;
    do {
        cout << "\n--- Daftar & Urutkan Buku ---\n"
             << "1. Tampilkan Urutan Saat Ini\n"
             << "2. Urutkan Berdasarkan Kode (Selection Sort)\n"
             << "3. Urutkan Berdasarkan Judul\n"
             << "4. Urutkan Berdasarkan Jumlah Dipinjam\n"
             << "5. Urutkan Kode (Merge Sort Rekursif & Bandingkan)\n"
             << "0. Kembali\n";
        pil = bacaInt("Pilihan: ", 0, 5);

        if (pil == 1) {
            tampilBuku(buku);
        } else if (pil == 2) {
            urutkanKode(buku);
            tampilBuku(buku);
        } else if (pil == 3) {
            urutkanJudul(buku);
            tampilBuku(buku);
        } else if (pil == 4) {
            urutkanPopuler(buku);
            tampilBuku(buku);
        } else if (pil == 5) {
            // Salin data agar kedua algoritma diuji pada masukan identik
            DaftarBuku salinan;
            inisialisasi(salinan, buku.kapasitas > 0 ? buku.kapasitas : 4);
            for (int i = 0; i < buku.n; i++) {
                tambahBuku(salinan, buku.data[i]);
            }
            int cmpSederhana = urutkanKodeSederhana(salinan);
            int cmpMerge     = mergeSortKode(buku);
            bebaskan(salinan); // Bebaskan salinan agar bebas bocor memori

            cout << ">> Perbandingan Selection Sort : "
                 << cmpSederhana << "\n";
            cout << ">> Perbandingan Merge Sort     : "
                 << cmpMerge << "\n";
            tampilBuku(buku);
        }
    } while (pil != 0);
}

// Sub-menu F3: Pencatatan peminjaman buku baru
static void menuPinjam(DaftarTransaksi& transaksi, DaftarBuku& buku,
                       DaftarAnggota& anggota) {
    string idAg   = bacaTeks("ID anggota           : ");
    string kodeBk = bacaTeks("Kode buku            : ");
    Tanggal tgl   = bacaTanggal("Tanggal (dd mm yyyy) : ");

    if (pinjamBuku(transaksi, buku, anggota, idAg, kodeBk, tgl)) {
        Tanggal batas = tambahHari(tgl, LAMA_PINJAM);
        cout << ">> Berhasil. Nomor transaksi: "
             << transaksi.data[transaksi.n - 1].nomor << "\n";
        cout << ">> Batas kembali: " << batas.hari << "/" << batas.bulan
             << "/" << batas.tahun << " (" << LAMA_PINJAM << " hari)\n";
    } else {
        cout << ">> Peminjaman ditolak (periksa ID anggota, kode buku,"
             << " stok > 0, dan batas maksimal " << MAKS_PINJAM
             << " buku).\n";
    }
}

// Sub-menu F4: Pengembalian buku dan tampilan rincian keterlambatan/denda
static void menuKembali(DaftarTransaksi& transaksi, DaftarBuku& buku,
                        DaftarAnggota& anggota) {
    int nomor   = bacaInt("Nomor transaksi              : ", 1, 1000000);
    Tanggal tgl = bacaTanggal("Tanggal kembali (dd mm yyyy) : ");

    if (kembalikanBuku(transaksi, buku, anggota, nomor, tgl)) {
        // Cari transaksi berdasarkan nomor agar aman dari indeks tak urut
        int idx = -1;
        for (int i = 0; i < transaksi.n; i++) {
            if (transaksi.data[i].nomor == nomor) {
                idx = i;
                break;
            }
        }
        int terlambat = 0, denda = 0;
        if (idx != -1) {
            hitungKeterlambatan(transaksi.data[idx].tglPinjam,
                                transaksi.data[idx].tglKembali,
                                terlambat, denda);
        }
        cout << ">> Pengembalian berhasil.\n";
        cout << ">> Keterlambatan : " << terlambat << " hari\n";
        cout << ">> Denda         : Rp" << denda << "\n";
    } else {
        cout << ">> Pengembalian gagal (nomor tidak ditemukan, sudah"
             << " selesai, atau tanggal tidak valid).\n";
    }
}

// Sub-menu F5: Pencarian buku by potongan judul atau binary search kode
static void menuCariBuku(DaftarBuku& buku) {
    int pil;
    do {
        cout << "\n--- Cari Buku ---\n"
             << "1. Cari Berdasarkan Potongan Judul\n"
             << "2. Cari Berdasarkan Kode (Binary Search Rekursif)\n"
             << "0. Kembali\n";
        pil = bacaInt("Pilihan: ", 0, 2);

        if (pil == 1) {
            string kata = bacaTeks("Kata kunci judul : ");
            cariJudul(buku, kata);
        } else if (pil == 2) {
            string kode = bacaTeks("Kode buku : ");
            urutkanKode(buku); // Prasyarat binary search: data terurut
            int pos = binarySearchKode(buku.data, 0, buku.n - 1, kode);
            if (pos != -1) {
                const Buku& bk = buku.data[pos];
                cout << ">> Ditemukan: " << bk.kode << " | " << bk.judul
                     << " | " << bk.penulis << " | "
                     << NAMA_KATEGORI[bk.kategori] << " | Tahun: "
                     << bk.tahun << " | Stok: " << bk.stok << "\n";
            } else {
                cout << ">> Buku dengan kode " << kode
                     << " tidak ditemukan.\n";
            }
        }
    } while (pil != 0);
}

// Sub-menu F7 & F8: Rekap 2D & laporan rekursif (hanya baca -> const)
static void menuLaporan(const DaftarTransaksi& transaksi,
                        const DaftarBuku& buku) {
    int pil;
    do {
        cout << "\n--- Laporan & Statistik ---\n"
             << "1. Rekap Peminjaman per Kategori x Bulan\n"
             << "2. Total Denda Seluruh Transaksi (Rekursif)\n"
             << "3. Riwayat Transaksi Anggota (Rekursif)\n"
             << "0. Kembali\n";
        pil = bacaInt("Pilihan: ", 0, 3);

        if (pil == 1) {
            int rekap[JML_KATEGORI][JML_BULAN];
            isiRekap(transaksi, buku, rekap);
            tampilRekap(rekap, NAMA_KATEGORI);
        } else if (pil == 2) {
            int total = totalDendaRekursif(transaksi.data, transaksi.n);
            cout << ">> Total denda seluruh transaksi: Rp" << total << "\n";
        } else if (pil == 3) {
            string idAg = bacaTeks("ID anggota : ");
            int jumlah = 0;
            riwayatAnggotaRekursif(transaksi.data, 0, transaksi.n,
                                   idAg, jumlah);
            if (jumlah == 0) {
                cout << ">> Tidak ada riwayat transaksi untuk anggota "
                     << idAg << ".\n";
            }
        }
    } while (pil != 0);
}

// Sub-menu Fitur Tambahan: Simpan & muat data ke/dari berkas teks
static void menuBerkas(DaftarBuku& buku, DaftarAnggota& anggota,
                       DaftarTransaksi& transaksi) {
    int pil;
    do {
        cout << "\n--- Penyimpanan Berkas ---\n"
             << "1. Simpan Data ke Berkas\n"
             << "2. Muat Data dari Berkas\n"
             << "0. Kembali\n";
        pil = bacaInt("Pilihan: ", 0, 2);

        if (pil == 1) {
            string prefix = bacaTeks(
                "Prefix nama berkas (contoh: data_sipus) : "
            );
            if (simpanData(buku, anggota, transaksi, prefix)) {
                cout << ">> Data berhasil disimpan.\n";
            } else {
                cout << ">> Gagal menyimpan data.\n";
            }
        } else if (pil == 2) {
            string prefix = bacaTeks(
                "Prefix nama berkas (contoh: data_sipus) : "
            );
            if (muatData(buku, anggota, transaksi, prefix)) {
                cout << ">> Data berhasil dimuat.\n";
            } else {
                cout << ">> Gagal memuat data (berkas tidak ditemukan"
                     << " atau rusak).\n";
            }
        }
    } while (pil != 0);
}

// ============================================================================
// FUNGSI UTAMA (ENTRY POINT)
// ============================================================================
int main() {
    DaftarBuku buku;
    DaftarAnggota anggota;
    DaftarTransaksi transaksi;

    // Kapasitas awal 4 sesuai syarat tugas besar agar resizing teruji
    inisialisasi(buku, 4);
    inisialisasi(anggota, 4);
    inisialisasi(transaksi, 4);

    int pilihan;
    do {
        cout << "\n===== SiPus: Perpustakaan Mini =====\n"
             << "1. Kelola Buku         5. Kembalikan Buku\n"
             << "2. Kelola Anggota      6. Cari Buku\n"
             << "3. Daftar Buku         7. Laporan Bulanan\n"
             << "4. Pinjam Buku         8. Simpan/Muat Berkas\n"
             << "0. Keluar\n";
        pilihan = bacaInt("Pilihan: ", 0, 8);

        switch (pilihan) {
            case 1: menuBuku(buku); break;
            case 2: menuAnggota(anggota); break;
            case 3: menuDaftarBuku(buku); break;
            case 4: menuPinjam(transaksi, buku, anggota); break;
            case 5: menuKembali(transaksi, buku, anggota); break;
            case 6: menuCariBuku(buku); break;
            case 7: menuLaporan(transaksi, buku); break;
            case 8: menuBerkas(buku, anggota, transaksi); break;
            case 0: cout << "Terima kasih telah menggunakan SiPus.\n"; break;
        }
    } while (pilihan != 0);

    // Wajib bebaskan seluruh heap sebelum keluar (lulus ASan/Valgrind)
    bebaskan(buku);
    bebaskan(anggota);
    bebaskan(transaksi);
    return 0;
}
