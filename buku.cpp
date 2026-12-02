/*
 * ============================================================================
 * Berkas    : buku.cpp
 * Deskripsi : Implementasi pengelolaan data buku (F1), pencarian buku (F5),
 *             pengurutan manual (F6), dan fitur tambahan Merge Sort rekursif.
 * ============================================================================
 */
#include "sipus.h"
#include <iostream>
#include <iomanip>
#include <cctype>
using namespace std;

// ============================================================================
// F1: KELOLA BUKU & MANAJEMEN MEMORI DINAMIS
// ============================================================================

// Memastikan kode buku sesuai aturan bisnis: 6 karakter berformat "BK-xxx"
bool formatKodeBukuValid(const string& kode) {
    if (kode.size() != 6) return false;
    if (kode.substr(0, 3) != "BK-") return false;
    for (int i = 3; i < 6; i++) {
        // Cast unsigned char wajib sebelum isdigit() untuk cegah UB
        if (!isdigit(static_cast<unsigned char>(kode[i]))) return false;
    }
    return true;
}

// Alokasi array dinamis awal di heap; fallback ke 4 jika kapasitas <= 0
void inisialisasi(DaftarBuku& d, int kapasitasAwal) {
    if (kapasitasAwal <= 0) kapasitasAwal = 4;
    d.data = new Buku[kapasitasAwal];
    d.n = 0;
    d.kapasitas = kapasitasAwal;
}

/*
 * Menggandakan kapasitas array dinamis ketika penuh.
 * Pola 4 langkah: alokasi baru -> salin data -> bebaskan lama -> ganti ptr.
 * Dibuat static agar hanya bisa diakses di dalam berkas buku.cpp.
 */
static void perbesarBuku(DaftarBuku& d) {
    int kapBaru = (d.kapasitas == 0) ? 4 : d.kapasitas * 2;
    Buku* baru = new Buku[kapBaru];
    for (int i = 0; i < d.n; i++) {
        baru[i] = d.data[i];
    }
    delete[] d.data;
    d.data = baru;
    d.kapasitas = kapBaru;
}

// Membebaskan memori heap dan mereset pointer agar bebas dangling pointer
void bebaskan(DaftarBuku& d) {
    delete[] d.data;
    d.data = nullptr;
    d.n = 0;
    d.kapasitas = 0;
}

// Menambah buku baru setelah melewati seluruh validasi & keunikan kode
bool tambahBuku(DaftarBuku& d, const Buku& b) {
    if (!formatKodeBukuValid(b.kode)) return false;
    if (b.judul.empty() || b.penulis.empty()) return false;
    if (b.kategori < 0 || b.kategori >= JML_KATEGORI) return false;
    if (b.tahun <= 0 || b.stok < 0 || b.totalDipinjam < 0) return false;
    if (cariKodeConst(d, b.kode) != nullptr) return false; // Tolak ganda

    if (d.n == d.kapasitas) {
        perbesarBuku(d);
    }
    d.data[d.n] = b;
    d.n++;
    return true;
}

// Memperbarui data buku yang ada (kode tidak diubah karena kunci unik)
bool ubahBuku(DaftarBuku& d, const string& kode, const string& judulBaru,
              const string& penulisBaru, int kategoriBaru, int tahunBaru,
              int stokBaru) {
    Buku* target = cariKode(d, kode);
    if (target == nullptr) return false;
    if (judulBaru.empty() || penulisBaru.empty()) return false;
    if (kategoriBaru < 0 || kategoriBaru >= JML_KATEGORI) return false;
    if (tahunBaru <= 0 || stokBaru < 0) return false;

    target->judul = judulBaru;
    target->penulis = penulisBaru;
    target->kategori = kategoriBaru;
    target->tahun = tahunBaru;
    target->stok = stokBaru;
    return true;
}

/*
 * Menghapus buku berdasarkan kode dengan menggeser elemen kanan ke kiri.
 * Menolak penghapusan apabila buku masih sedang dipinjam (aturan bisnis).
 */
bool hapusBuku(DaftarBuku& d, const string& kode) {
    int idx = -1;
    for (int i = 0; i < d.n; i++) {
        if (d.data[i].kode == kode) {
            idx = i;
            break;
        }
    }
    if (idx == -1) return false;
    if (d.data[idx].sedangDipinjam > 0) return false; // Masih dipinjam

    for (int i = idx; i < d.n - 1; i++) {
        d.data[i] = d.data[i + 1];
    }
    d.n--;
    return true;
}

// Menampilkan seluruh daftar buku dalam format tabel (hanya baca -> const)
void tampilBuku(const DaftarBuku& d) {
    if (d.n == 0) {
        cout << "Belum ada data buku.\n";
        return;
    }
    cout << left
         << setw(8)  << "Kode"
         << setw(26) << "Judul"
         << setw(18) << "Penulis"
         << setw(14) << "Kategori"
         << setw(7)  << "Tahun"
         << setw(6)  << "Stok"
         << setw(8)  << "Dipinjam" << "\n";
    cout << string(87, '-') << "\n";

    for (int i = 0; i < d.n; i++) {
        // substr() menjaga teks panjang agar tidak merusak kelurusan kolom
        cout << left
             << setw(8)  << d.data[i].kode
             << setw(26) << d.data[i].judul.substr(0, 24)
             << setw(18) << d.data[i].penulis.substr(0, 16)
             << setw(14) << NAMA_KATEGORI[d.data[i].kategori]
             << setw(7)  << d.data[i].tahun
             << setw(6)  << d.data[i].stok
             << setw(8)  << d.data[i].totalDipinjam << "\n";
    }
}

// ============================================================================
// F5: PENCARIAN BUKU
// ============================================================================

// Helper internal mengubah teks ke huruf kecil untuk perbandingan tak peka
static string keHurufKecil(const string& s) {
    string hasil = s;
    for (size_t i = 0; i < hasil.size(); i++) {
        hasil[i] = static_cast<char>(
            tolower(static_cast<unsigned char>(hasil[i]))
        );
    }
    return hasil;
}

// Pencarian linear mengembalikan pointer bisa-ubah (ubah/pinjam/kembali)
Buku* cariKode(DaftarBuku& d, const string& kode) {
    for (int i = 0; i < d.n; i++) {
        if (d.data[i].kode == kode) {
            return &d.data[i];
        }
    }
    return nullptr;
}

// Versi hanya-baca agar aman dipanggil dari fungsi berparameter const
const Buku* cariKodeConst(const DaftarBuku& d, const string& kode) {
    for (int i = 0; i < d.n; i++) {
        if (d.data[i].kode == kode) {
            return &d.data[i];
        }
    }
    return nullptr;
}

// Menghitung buku yang judulnya memuat potongan 'kata' (dipakai di uji.cpp)
int hitungCariJudul(const DaftarBuku& d, const string& kata) {
    string pola = keHurufKecil(kata);
    int ketemu = 0;
    for (int i = 0; i < d.n; i++) {
        if (keHurufKecil(d.data[i].judul).find(pola) != string::npos) {
            ketemu++;
        }
    }
    return ketemu;
}

// Mencetak tabel buku yang judulnya cocok (tidak peka huruf besar/kecil)
void cariJudul(const DaftarBuku& d, const string& kata) {
    string pola = keHurufKecil(kata);
    int ketemu = 0;
    for (int i = 0; i < d.n; i++) {
        if (keHurufKecil(d.data[i].judul).find(pola) != string::npos) {
            if (ketemu == 0) { // Cetak header hanya saat hasil pertama ada
                cout << left
                     << setw(8)  << "Kode"
                     << setw(28) << "Judul"
                     << setw(18) << "Penulis"
                     << setw(6)  << "Stok" << "\n";
                cout << string(60, '-') << "\n";
            }
            cout << left
                 << setw(8)  << d.data[i].kode
                 << setw(28) << d.data[i].judul.substr(0, 26)
                 << setw(18) << d.data[i].penulis.substr(0, 16)
                 << setw(6)  << d.data[i].stok << "\n";
            ketemu++;
        }
    }
    if (ketemu == 0) {
        cout << "Tidak ada buku yang cocok dengan kata kunci tersebut.\n";
    }
}

/*
 * Binary Search rekursif berdasarkan kode buku.
 * Prasyarat: array 'arr' HARUS sudah terurut menaik berdasarkan kode.
 * Kompleksitas waktu O(log n), kedalaman call stack maks ceil(log2(n)) + 1.
 */
int binarySearchKode(const Buku arr[], int kiri, int kanan,
                     const string& kode) {
    if (kiri > kanan) return -1;               // Base case 1: tidak ketemu

    int tengah = kiri + (kanan - kiri) / 2;    // Cegah overflow indeks
    if (arr[tengah].kode == kode) return tengah; // Base case 2: ketemu

    // Recursive step: persempit pencarian ke separuh kiri atau kanan
    if (kode < arr[tengah].kode) {
        return binarySearchKode(arr, kiri, tengah - 1, kode);
    }
    return binarySearchKode(arr, tengah + 1, kanan, kode);
}

// ============================================================================
// F6: PENGURUTAN MANUAL (SELECTION SORT - MENUKAR RECORD UTUH)
// ============================================================================

// Selection Sort menaik by kode; mengembalikan jumlah perbandingan
int urutkanKodeSederhana(DaftarBuku& d) {
    int perbandingan = 0;
    for (int i = 0; i < d.n - 1; i++) {
        int idxMin = i;
        for (int j = i + 1; j < d.n; j++) {
            perbandingan++;
            if (d.data[j].kode < d.data[idxMin].kode) {
                idxMin = j;
            }
        }
        if (idxMin != i) {
            Buku tmp = d.data[i]; // Tukar seluruh struct Buku sekaligus
            d.data[i] = d.data[idxMin];
            d.data[idxMin] = tmp;
        }
    }
    return perbandingan;
}

void urutkanKode(DaftarBuku& d) {
    urutkanKodeSederhana(d);
}

// Selection Sort menaik berdasarkan judul (tidak peka huruf besar/kecil)
void urutkanJudul(DaftarBuku& d) {
    for (int i = 0; i < d.n - 1; i++) {
        int idxMin = i;
        for (int j = i + 1; j < d.n; j++) {
            if (keHurufKecil(d.data[j].judul) <
                keHurufKecil(d.data[idxMin].judul)) {
                idxMin = j;
            }
        }
        if (idxMin != i) {
            Buku tmp = d.data[i];
            d.data[i] = d.data[idxMin];
            d.data[idxMin] = tmp;
        }
    }
}

// Selection Sort menurun berdasarkan jumlah dipinjam (terpopuler di atas)
void urutkanPopuler(DaftarBuku& d) {
    for (int i = 0; i < d.n - 1; i++) {
        int idxMaks = i;
        for (int j = i + 1; j < d.n; j++) {
            if (d.data[j].totalDipinjam > d.data[idxMaks].totalDipinjam) {
                idxMaks = j;
            }
        }
        if (idxMaks != i) {
            Buku tmp = d.data[i];
            d.data[i] = d.data[idxMaks];
            d.data[idxMaks] = tmp;
        }
    }
}

// ============================================================================
// FITUR TAMBAHAN: MERGE SORT REKURSIF (O(n log n))
// ============================================================================

// Tahap conquer: gabungkan dua sub-array terurut memakai buffer 'temp'
static void mergeKode(Buku arr[], Buku temp[], int kiri, int tengah,
                      int kanan, int& perbandingan) {
    int i = kiri;
    int j = tengah + 1;
    int k = kiri;

    while (i <= tengah && j <= kanan) {
        perbandingan++;
        if (arr[i].kode <= arr[j].kode) {
            temp[k++] = arr[i++];
        } else {
            temp[k++] = arr[j++];
        }
    }
    while (i <= tengah) temp[k++] = arr[i++];
    while (j <= kanan)  temp[k++] = arr[j++];

    for (int p = kiri; p <= kanan; p++) {
        arr[p] = temp[p];
    }
}

// Tahap divide rekursif: pecah rentang hingga tersisa maksimal 1 elemen
static void mergeSortRekursif(Buku arr[], Buku temp[], int kiri,
                              int kanan, int& perbandingan) {
    if (kiri >= kanan) return; // Base case: 0 atau 1 elemen sudah terurut

    int tengah = kiri + (kanan - kiri) / 2;
    mergeSortRekursif(arr, temp, kiri, tengah, perbandingan);
    mergeSortRekursif(arr, temp, tengah + 1, kanan, perbandingan);
    mergeKode(arr, temp, kiri, tengah, kanan, perbandingan);
}

// Wrapper Merge Sort: alokasi buffer 'temp' sekali saja agar hemat heap
int mergeSortKode(DaftarBuku& d) {
    if (d.n <= 1) return 0;
    int perbandingan = 0;
    Buku* temp = new Buku[d.n];
    mergeSortRekursif(d.data, temp, 0, d.n - 1, perbandingan);
    delete[] temp; // Wajib dibebaskan agar tidak terjadi memory leak
    return perbandingan;
}
