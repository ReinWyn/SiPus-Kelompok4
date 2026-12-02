#include "sipus.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <limits>
using namespace std;

static bool kabisat(int tahun) {
    return (tahun % 4 == 0 && tahun % 100 != 0) || (tahun % 400 == 0);
}

static int hariDalamBulan(int bulan, int tahun) {
    int jumlah[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (bulan == 2 && kabisat(tahun)) return 29;
    return jumlah[bulan - 1];
}

bool tanggalValid(const Tanggal& t) {
    if (t.tahun < 1900 || t.tahun > 2100) return false;
    if (t.bulan < 1 || t.bulan > 12) return false;
    if (t.hari < 1 || t.hari > hariDalamBulan(t.bulan, t.tahun)) return false;
    return true;
}

static int keHariJulian(const Tanggal& t) {
    int a = (14 - t.bulan) / 12;
    int y = t.tahun + 4800 - a;
    int m = t.bulan + 12 * a - 3;
    return t.hari + (153 * m + 2) / 5 + 365 * y
           + y / 4 - y / 100 + y / 400 - 32045;
}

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

bool pinjamBuku(DaftarTransaksi& t, DaftarBuku& b, DaftarAnggota& a,
                const string& idAg, const string& kodeBk,
                const Tanggal& tgl) {
    if (!tanggalValid(tgl)) return false;

    Anggota* ag = cariAnggota(a, idAg);
    if (ag == nullptr) return false;

    Buku* bk = cariKode(b, kodeBk);
    if (bk == nullptr) return false;

    if (bk->stok <= 0) return false;
    if (ag->sedangPinjam >= MAKS_PINJAM) return false;

    if (t.n == t.kapasitas) {
        perbesarTransaksi(t);
    }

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

    bk->stok--;
    bk->totalDipinjam++;
    bk->sedangDipinjam++;
    ag->sedangPinjam++;
    return true;
}

int selisihHari(const Tanggal& awal, const Tanggal& akhir) {
    return keHariJulian(akhir) - keHariJulian(awal);
}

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
    if (idx == -1) return false;
    if (t.data[idx].selesai) return false;
    if (selisihHari(t.data[idx].tglPinjam, tgl) < 0) {
        return false;
    }

    int terlambat = 0, denda = 0;
    hitungKeterlambatan(t.data[idx].tglPinjam, tgl, terlambat, denda);

    t.data[idx].tglKembali = tgl;
    t.data[idx].selesai = true;
    t.data[idx].denda = denda;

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

void isiRekap(const DaftarTransaksi& t, const DaftarBuku& b,
              int rekap[][JML_BULAN]) {
  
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

int totalDendaRekursif(const Transaksi arr[], int n) {
    if (n <= 0) return 0;
    return arr[n - 1].denda + totalDendaRekursif(arr, n - 1);
}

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
    
    riwayatAnggotaRekursif(arr, idx + 1, n, idAg, jumlah);
}

static void buangSisaBaris(istream& in) {
    in.ignore(numeric_limits<streamsize>::max(), '\n');
}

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

    auto batalMuat = [&]() {
        bebaskan(tmpB);
        bebaskan(tmpA);
        bebaskan(tmpT);
        return false;
    };

    int jml = 0;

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

    bebaskan(b);
    bebaskan(a);
    bebaskan(t);
    b = tmpB;
    a = tmpA;
    t = tmpT;
    return true;
}
