/*
 * ============================================================================
 * Berkas    : anggota.cpp
 * Deskripsi : Implementasi pengelolaan data anggota (F2) dengan array of
 *             struct dinamis dan validasi format ID "AG-xxx".
 * ============================================================================
 */
#include "sipus.h"
#include <iostream>
#include <iomanip>
#include <cctype>
using namespace std;

// Memastikan ID anggota sesuai aturan bisnis: 6 karakter berformat "AG-xxx"
bool formatIdAnggotaValid(const string& id) {
    if (id.size() != 6) return false;
    if (id.substr(0, 3) != "AG-") return false;
    for (int i = 3; i < 6; i++) {
        if (!isdigit(static_cast<unsigned char>(id[i]))) return false;
    }
    return true;
}

// Mengalokasikan array dinamis awal untuk data anggota
void inisialisasi(DaftarAnggota& d, int kapasitasAwal) {
    if (kapasitasAwal <= 0) kapasitasAwal = 4;
    d.data = new Anggota[kapasitasAwal];
    d.n = 0;
    d.kapasitas = kapasitasAwal;
}

// Menggandakan kapasitas array dinamis anggota ketika penuh
static void perbesarAnggota(DaftarAnggota& d) {
    int kapBaru = (d.kapasitas == 0) ? 4 : d.kapasitas * 2;
    Anggota* baru = new Anggota[kapBaru];
    for (int i = 0; i < d.n; i++) {
        baru[i] = d.data[i];
    }
    delete[] d.data;
    d.data = baru;
    d.kapasitas = kapBaru;
}

// Membebaskan memori heap daftar anggota dan mereset pointer ke nullptr
void bebaskan(DaftarAnggota& d) {
    delete[] d.data;
    d.data = nullptr;
    d.n = 0;
    d.kapasitas = 0;
}

// Mencari anggota dan mengembalikan pointer bisa-ubah (ubah/pinjam/kembali)
Anggota* cariAnggota(DaftarAnggota& d, const string& id) {
    for (int i = 0; i < d.n; i++) {
        if (d.data[i].id == id) {
            return &d.data[i];
        }
    }
    return nullptr;
}

// Versi hanya-baca agar aman dipanggil dari fungsi berparameter const
const Anggota* cariAnggotaConst(const DaftarAnggota& d, const string& id) {
    for (int i = 0; i < d.n; i++) {
        if (d.data[i].id == id) {
            return &d.data[i];
        }
    }
    return nullptr;
}

// Menambah anggota baru setelah validasi format ID, keunikan, & pinjaman
bool tambahAnggota(DaftarAnggota& d, const Anggota& a) {
    if (!formatIdAnggotaValid(a.id)) return false;
    if (a.nama.empty() || a.prodi.empty()) return false;
    if (a.sedangPinjam < 0 || a.sedangPinjam > MAKS_PINJAM) return false;
    if (cariAnggotaConst(d, a.id) != nullptr) return false; // Tolak ganda

    if (d.n == d.kapasitas) {
        perbesarAnggota(d);
    }
    d.data[d.n] = a;
    d.n++;
    return true;
}

// Memperbarui nama dan program studi anggota berdasarkan ID
bool ubahAnggota(DaftarAnggota& d, const string& id,
                 const string& namaBaru, const string& prodiBaru) {
    Anggota* target = cariAnggota(d, id);
    if (target == nullptr) return false;
    if (namaBaru.empty() || prodiBaru.empty()) return false;

    target->nama = namaBaru;
    target->prodi = prodiBaru;
    return true;
}

// Menampilkan seluruh daftar anggota dalam format tabel (parameter const)
void tampilAnggota(const DaftarAnggota& d) {
    if (d.n == 0) {
        cout << "Belum ada data anggota.\n";
        return;
    }
    cout << left
         << setw(10) << "ID"
         << setw(26) << "Nama"
         << setw(24) << "Prodi"
         << setw(10) << "Pinjaman" << "\n";
    cout << string(70, '-') << "\n";

    for (int i = 0; i < d.n; i++) {
        cout << left
             << setw(10) << d.data[i].id
             << setw(26) << d.data[i].nama.substr(0, 24)
             << setw(24) << d.data[i].prodi.substr(0, 22)
             << setw(10) << d.data[i].sedangPinjam << "\n";
    }
}
