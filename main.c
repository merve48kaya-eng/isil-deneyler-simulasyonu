/*
 * Bursa Teknik Üniversitesi - Bilgisayar Mühendisliği
 * Algoritmalar ve Programlama - Proje Ödevi (2026-2027 Güz)
 * Konu : Isıl Deneyler Konsol Simülasyonu (8 malzeme, 9 deney)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define MALZEME_SAYISI 8
#define DENEY_SAYISI   9
#define TAMPON_BOYUTU  128
#define C_SU           4186.0   /* Suyun özgül ısısı (J/kg.K) */

/* ------------------------------------------------------------------ */
/*  Yardımcı (giriş / çıkış) fonksiyonları                             */
/* ------------------------------------------------------------------ */

static void girisSonu(void)
{
    printf("\nGiriş sonlandı, program kapatılıyor.\n");
    exit(EXIT_SUCCESS);
}

/* Bir satır okur; fazla uzun satırın artığını atar, sondaki \n'i siler. */
static void satirOku(const char *mesaj, char *tampon, int boyut)
{
    int ch;
    printf("%s", mesaj);
    if (fgets(tampon, boyut, stdin) == NULL)
        girisSonu();
    if (strchr(tampon, '\n') == NULL)
    {
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
    }
    *(tampon + strcspn(tampon, "\r\n")) = '\0';
}

/* Boş olmayan bir metin ister (mühendis adı, sicil no). */
static void metinOku(const char *mesaj, char *tampon, int boyut)
{
    const char *p;
    for (;;)
    {
        satirOku(mesaj, tampon, boyut);
        p = tampon;
        while (*p == ' ' || *p == '\t')
            p++;
        if (*p != '\0')
            return;
        printf("  Uyarı: Bu alan boş bırakılamaz!\n");
    }
}

/* Geçerli bir gerçel sayı okuyana kadar tekrar sorar (virgül de kabul). */
static double okuReel(const char *mesaj)
{
    char tampon[TAMPON_BOYUTU];
    char *p;
    char *son;
    double deger;
    for (;;)
    {
        satirOku(mesaj, tampon, TAMPON_BOYUTU);
        for (p = tampon; *p != '\0'; p++)
            *p = (*p == ',') ? '.' : *p;
        deger = strtod(tampon, &son);
        if (son == tampon)
        {
            printf("  Uyarı: Geçersiz giriş! Lütfen bir sayı girin.\n");
            continue;
        }
        while (*son == ' ' || *son == '\t')
            son++;
        if (*son != '\0' || !isfinite(deger))
        {
            printf("  Uyarı: Geçersiz giriş! Lütfen bir sayı girin.\n");
            continue;
        }
        return deger + 0.0;   /* -0.0 değerini +0.0 yapar */
    }
}

/* Negatif olamayan büyüklükler: negatif girilirse ternary ile mutlak değer. */
static double okuNegatifsiz(const char *mesaj)
{
    double v = okuReel(mesaj);
    printf("%s", (v < 0) ? "  Uyarı: Negatif değer girildi, mutlak değeri alındı.\n" : "");
    v = (v < 0) ? -v : v;
    return v;
}

/* Negatifsiz ve sıfırdan farklı olmalı (sıfıra bölme koruması). */
static double okuSifirDisi(const char *mesaj, const char *uyari)
{
    double v;
    for (;;)
    {
        v = okuNegatifsiz(mesaj);
        if (v != 0.0)
            return v;
        printf("%s", uyari);
    }
}

/* Deney 8 için: ΔT negatif olamaz (ısıtıcı soğutamaz). */
static double okuIsitmaDeltaT(const char *mesaj)
{
    double v;
    for (;;)
    {
        v = okuReel(mesaj);
        if (v >= 0.0)
            return v;
        printf("  Uyarı: Isıtıcı soğutma yapamaz, ΔT negatif olamaz! Yeniden girin.\n");
    }
}

/* Menü seçimi: 0..9 arası tam sayı; aksi halde uyarı verip tekrar sorar. */
static int menuSecimiOku(void)
{
    char tampon[TAMPON_BOYUTU];
    char *son;
    long secim;
    for (;;)
    {
        satirOku("Seçiminiz (0-9) : ", tampon, TAMPON_BOYUTU);
        secim = strtol(tampon, &son, 10);
        if (son != tampon)
        {
            while (*son == ' ' || *son == '\t')
                son++;
            if (*son == '\0' && secim >= 0 && secim <= DENEY_SAYISI)
                return (int)secim;
        }
        printf("  Uyarı: Geçersiz seçim! Lütfen 0 ile %d arasında bir sayı girin.\n", DENEY_SAYISI);
    }
}

/* ------------------------------------------------------------------ */
/*  Çıktı biçimlendirme yardımcıları                                   */
/* ------------------------------------------------------------------ */

/* UTF-8 karakter sayısına göre hizalı yazdırır (ü, ş, İ vb. bozmaz). */
static void yazHizali(const char *s, int genislik)
{
    int uzunluk = 0;
    int i;
    const unsigned char *p;
    for (p = (const unsigned char *)s; *p != '\0'; p++)
        uzunluk += ((*p & 0xC0) != 0x80);
    fputs(s, stdout);
    for (i = uzunluk; i < genislik; i++)
        putchar(' ');
}

static void malzemeSatiri(const char *const *mal, int i)
{
    yazHizali(*(mal + i), 10);
    printf(" : ");
}

static void cizgi(void)
{
    printf("------------------------------------\n");
}

static void tutanakUst(const char *muhendis, const char *sicil)
{
    printf("\n========== DENEY TUTANAĞI ==========\n");
    printf("Mühendis : %s\n", muhendis);
    printf("Sicil No : %s\n", sicil);
}

static void bellekUyarisi(void)
{
    printf("UYARI: Sonuç dizisi için bellek ayrılamadı (malloc başarısız)! Deney iptal edildi.\n");
}

/* En yüksek ve en düşük sonucu veren malzemenin indisini bulur.
 * Eşitlikte indisi küçük olan korunur (kesin > ve < karşılaştırması). */
static void enBuyukEnKucuk(const double *sonuclar, int n, int *maxIndis, int *minIndis)
{
    int i;
    *maxIndis = 0;
    *minIndis = 0;
    for (i = 1; i < n; i++)
    {
        if (*(sonuclar + i) > *(sonuclar + *maxIndis))
            *maxIndis = i;
        if (*(sonuclar + i) < *(sonuclar + *minIndis))
            *minIndis = i;
    }
}

static void enYuksekEnDusukYazdir(const char *const *mal, const double *sonuclar,
                                  const char *birim, int basamak)
{
    int maxI;
    int minI;
    enBuyukEnKucuk(sonuclar, MALZEME_SAYISI, &maxI, &minI);
    cizgi();
    printf("En yüksek : %s (%.*f %s)\n", *(mal + maxI), basamak, *(sonuclar + maxI), birim);
    printf("En düşük  : %s (%.*f %s)\n", *(mal + minI), basamak, *(sonuclar + minI), birim);
}

/* t (s) değerini dakika ve saniyeye ayırır (saniye 60.00'a yuvarlanmaz). */
static void dakikaSaniyeAyir(double t, double *dk, double *sn)
{
    double yuvarlak = floor(t * 100.0 + 0.5) / 100.0;
    *dk = floor(yuvarlak / 60.0);
    *sn = floor((yuvarlak - (*dk) * 60.0) * 100.0 + 0.5) / 100.0;
    if (*sn >= 60.0)
    {
        *dk += 1.0;
        *sn -= 60.0;
    }
}

/* ------------------------------------------------------------------ */
/*  Deney fonksiyonları (her deney ayrı fonksiyon, pointer parametreli) */
/* ------------------------------------------------------------------ */

/* Deney 1: Q = m.c.ΔT */
static void deneyIsiMiktari(const char *const *mal, const double *c,
                            const double *m, const double *dT)
{
    double *sonuc = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    int i;
    if (sonuc == NULL)
    {
        bellekUyarisi();
        return;
    }
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuc + i) = (*m) * (*(c + i)) * (*dT);
    printf("Deney 1 : Isı Miktarı (m = %.2f kg, ΔT = %.2f °C)\n", *m, *dT);
    cizgi();
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        double q = *(sonuc + i);
        malzemeSatiri(mal, i);
        printf("Q = %.2f J  %s\n", q,
               (q < 0) ? "(cisim ısı verdi)"
                       : ((q > 0) ? "(cisim ısı aldı)" : "(ısı alışverişi yok)"));
    }
    enYuksekEnDusukYazdir(mal, sonuc, "J", 2);
    free(sonuc);
}

/* Deney 2: ΔT = Q / (m.c) */
static void deneySicaklikDegisimi(const char *const *mal, const double *c,
                                  const double *Q, const double *m)
{
    double *sonuc = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    int i;
    if (sonuc == NULL)
    {
        bellekUyarisi();
        return;
    }
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuc + i) = (*Q) / ((*m) * (*(c + i)));
    printf("Deney 2 : Sıcaklık Değişimi (Q = %.2f J, m = %.2f kg)\n", *Q, *m);
    cizgi();
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        double dt = *(sonuc + i);
        malzemeSatiri(mal, i);
        printf("ΔT = %.2f °C  %s\n", dt,
               (dt > 0) ? "(ısındı)" : ((dt < 0) ? "(soğudu)" : "(değişmedi)"));
    }
    enYuksekEnDusukYazdir(mal, sonuc, "°C", 2);
    free(sonuc);
}

/* Deney 3: m = ρ.V */
static void deneyKutleOlcum(const char *const *mal, const double *rho, const double *V)
{
    double *sonuc = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    int i;
    if (sonuc == NULL)
    {
        bellekUyarisi();
        return;
    }
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuc + i) = (*(rho + i)) * (*V);
    printf("Deney 3 : Kütle Ölçümü (V = %.6f m³)\n", *V);
    cizgi();
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        malzemeSatiri(mal, i);
        printf("m = %.2f kg\n", *(sonuc + i));
    }
    enYuksekEnDusukYazdir(mal, sonuc, "kg", 2);
    free(sonuc);
}

/* Deney 4: C = ρ.V.c (önce kütle bulunur) */
static void deneyIsiSigasi(const char *const *mal, const double *rho, const double *c,
                           const double *V)
{
    double *sonuc = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    int i;
    if (sonuc == NULL)
    {
        bellekUyarisi();
        return;
    }
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        double kutle = (*(rho + i)) * (*V);
        *(sonuc + i) = kutle * (*(c + i));
    }
    printf("Deney 4 : Isı Sığası (V = %.6f m³)\n", *V);
    cizgi();
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        malzemeSatiri(mal, i);
        printf("C = %.2f J/K\n", *(sonuc + i));
    }
    enYuksekEnDusukYazdir(mal, sonuc, "J/K", 2);
    free(sonuc);
}

/* Deney 5: ΔL = L0.α.ΔT (mm), L = L0 + ΔL (m) */
static void deneyBoycaUzama(const char *const *mal, const double *alfa,
                            const double *L0, const double *dT)
{
    double *sonuc = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    int i;
    if (sonuc == NULL)
    {
        bellekUyarisi();
        return;
    }
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuc + i) = (*L0) * (*(alfa + i)) * (*dT) * 1000.0;   /* mm */
    printf("Deney 5 : Boyca Uzama (L0 = %.2f m, ΔT = %.2f °C)\n", *L0, *dT);
    cizgi();
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        double dL_mm = *(sonuc + i);
        double L_son = (*L0) + dL_mm / 1000.0;   /* m */
        malzemeSatiri(mal, i);
        printf("ΔL = %.2f mm, L = %.6f m\n", dL_mm, L_son);
    }
    enYuksekEnDusukYazdir(mal, sonuc, "mm", 2);
    free(sonuc);
}

/* Deney 6: ΔV = V0.(3α).ΔT (cm³) */
static void deneyHacimceGenlesme(const char *const *mal, const double *alfa,
                                 const double *V0, const double *dT)
{
    double *sonuc = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    int i;
    if (sonuc == NULL)
    {
        bellekUyarisi();
        return;
    }
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuc + i) = (*V0) * (3.0 * (*(alfa + i))) * (*dT) * 1.0e6;   /* cm³ */
    printf("Deney 6 : Hacimce Genleşme (V0 = %.6f m³, ΔT = %.2f °C)\n", *V0, *dT);
    cizgi();
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        malzemeSatiri(mal, i);
        printf("ΔV = %.2f cm³\n", *(sonuc + i));
    }
    enYuksekEnDusukYazdir(mal, sonuc, "cm³", 2);
    free(sonuc);
}

/* Deney 7: P = k.A.(T1 - T2) / d */
static void deneyIsiIletimi(const char *const *mal, const double *k, const double *A,
                            const double *d, const double *T1, const double *T2)
{
    double *sonuc = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    int i;
    if (sonuc == NULL)
    {
        bellekUyarisi();
        return;
    }
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuc + i) = (*(k + i)) * (*A) * ((*T1) - (*T2)) / (*d);
    printf("Deney 7 : Isı İletimi (A = %.2f m², d = %.4f m, T1 = %.2f °C, T2 = %.2f °C)\n",
           *A, *d, *T1, *T2);
    cizgi();
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        malzemeSatiri(mal, i);
        printf("P = %.2f W\n", *(sonuc + i));
    }
    enYuksekEnDusukYazdir(mal, sonuc, "W", 2);
    printf("%s", (*T1 < *T2)
                 ? "Not : T1 < T2 girildi; ısı akışı soğuk taraftan sıcak tarafa görünür (P < 0).\n"
                 : "");
    free(sonuc);
}

/* Deney 8: t = m.c.ΔT / P */
static void deneyIsiticiSuresi(const char *const *mal, const double *c,
                               const double *m, const double *dT, const double *P)
{
    double *sonuc = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    int i;
    if (sonuc == NULL)
    {
        bellekUyarisi();
        return;
    }
    for (i = 0; i < MALZEME_SAYISI; i++)
        *(sonuc + i) = (*m) * (*(c + i)) * (*dT) / (*P);
    printf("Deney 8 : Isıtıcı Süresi (m = %.2f kg, ΔT = %.2f °C, P = %.2f W)\n", *m, *dT, *P);
    cizgi();
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        double dk;
        double sn;
        dakikaSaniyeAyir(*(sonuc + i), &dk, &sn);
        malzemeSatiri(mal, i);
        printf("t = %.2f s  (%.0f dk : %05.2f sn)\n", *(sonuc + i), dk, sn);
    }
    enYuksekEnDusukYazdir(mal, sonuc, "s", 2);
    free(sonuc);
}

/* Deney 9: T_son = (m1.c.T1 + m2.c_su.T2) / (m1.c + m2.c_su) */
static void deneyIsilDenge(const char *const *mal, const double *c,
                           const double *m1, const double *T1,
                           const double *m2, const double *T2)
{
    double *sonuc = (double *)malloc(MALZEME_SAYISI * sizeof(double));
    int i;
    if (sonuc == NULL)
    {
        bellekUyarisi();
        return;
    }
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        double pay = (*m1) * (*(c + i)) * (*T1) + (*m2) * C_SU * (*T2);
        double payda = (*m1) * (*(c + i)) + (*m2) * C_SU;
        *(sonuc + i) = pay / payda;
    }
    printf("Deney 9 : Isıl Denge (m1 = %.2f kg, T1 = %.2f °C, m2 = %.2f kg su, T2 = %.2f °C)\n",
           *m1, *T1, *m2, *T2);
    if (*T1 > *T2)
        printf("Yorum   : malzeme ısı verdi, su ısı aldı\n");
    else if (*T1 < *T2)
        printf("Yorum   : malzeme ısı aldı, su ısı verdi\n");
    else
        printf("Yorum   : ısı alışverişi olmadı\n");
    cizgi();
    for (i = 0; i < MALZEME_SAYISI; i++)
    {
        malzemeSatiri(mal, i);
        printf("T_son = %.2f °C\n", *(sonuc + i));
    }
    enYuksekEnDusukYazdir(mal, sonuc, "°C", 2);
    free(sonuc);
}

/* ------------------------------------------------------------------ */
/*  Menü, değer girişi ve yönlendirme                                  */
/* ------------------------------------------------------------------ */

static void menuYazdir(const char *const *deneyAdlari)
{
    int i;
    printf("\n========== DENEY MENÜSÜ ==========\n");
    for (i = 0; i < DENEY_SAYISI; i++)
        printf(" %d. %s Deneyi\n", i + 1, *(deneyAdlari + i));
    printf(" 0. Çıkış\n");
    printf("==================================\n");
}

/* Seçilen deney için değerleri alır ve ilgili deney fonksiyonunu çağırır. */
static void deneyCalistir(int secim, const char *muhendis, const char *sicil,
                          const char *const *mal, const double *c, const double *rho,
                          const double *alfa, const double *k)
{
    switch (secim)
    {
    case 1:
    {
        double m = okuNegatifsiz("Cismin kütlesi m (kg) : ");
        double dT = okuReel("Sıcaklık değişimi ΔT (°C) : ");
        tutanakUst(muhendis, sicil);
        deneyIsiMiktari(mal, c, &m, &dT);
        break;
    }
    case 2:
    {
        double Q = okuReel("Verilen ısı Q (J) : ");
        double m = okuSifirDisi("Cismin kütlesi m (kg) : ",
                                "  Uyarı: Kütle sıfır olamaz (sıfıra bölme)! Yeniden girin.\n");
        tutanakUst(muhendis, sicil);
        deneySicaklikDegisimi(mal, c, &Q, &m);
        break;
    }
    case 3:
    {
        double V = okuNegatifsiz("Numunenin hacmi V (m³) : ");
        tutanakUst(muhendis, sicil);
        deneyKutleOlcum(mal, rho, &V);
        break;
    }
    case 4:
    {
        double V = okuNegatifsiz("Numunenin hacmi V (m³) : ");
        tutanakUst(muhendis, sicil);
        deneyIsiSigasi(mal, rho, c, &V);
        break;
    }
    case 5:
    {
        double L0 = okuNegatifsiz("Çubuğun ilk boyu L0 (m) : ");
        double dT = okuReel("Sıcaklık değişimi ΔT (°C) : ");
        tutanakUst(muhendis, sicil);
        deneyBoycaUzama(mal, alfa, &L0, &dT);
        break;
    }
    case 6:
    {
        double V0 = okuNegatifsiz("Cismin ilk hacmi V0 (m³) : ");
        double dT = okuReel("Sıcaklık değişimi ΔT (°C) : ");
        tutanakUst(muhendis, sicil);
        deneyHacimceGenlesme(mal, alfa, &V0, &dT);
        break;
    }
    case 7:
    {
        double A = okuNegatifsiz("Levhanın alanı A (m²) : ");
        double d = okuSifirDisi("Levhanın kalınlığı d (m) : ",
                                "  Uyarı: Kalınlık sıfır olamaz (sıfıra bölme)! Yeniden girin.\n");
        double T1 = okuReel("Sıcak taraf sıcaklığı T1 (°C) : ");
        double T2 = okuReel("Soğuk taraf sıcaklığı T2 (°C) : ");
        tutanakUst(muhendis, sicil);
        deneyIsiIletimi(mal, k, &A, &d, &T1, &T2);
        break;
    }
    case 8:
    {
        double m = okuNegatifsiz("Cismin kütlesi m (kg) : ");
        double dT = okuIsitmaDeltaT("İstenen sıcaklık artışı ΔT (°C) : ");
        double P = okuSifirDisi("Isıtıcı gücü P (W) : ",
                                "  Uyarı: Güç sıfır olamaz (sıfıra bölme)! Yeniden girin.\n");
        tutanakUst(muhendis, sicil);
        deneyIsiticiSuresi(mal, c, &m, &dT, &P);
        break;
    }
    case 9:
    {
        double m1;
        double m2;
        double T1;
        double T2;
        for (;;)
        {
            m1 = okuNegatifsiz("Malzeme parçasının kütlesi m1 (kg) : ");
            m2 = okuNegatifsiz("Suyun kütlesi m2 (kg) : ");
            if (m1 != 0.0 || m2 != 0.0)
                break;
            printf("  Uyarı: m1 ve m2 birlikte sıfır olamaz (sıfıra bölme)! İki değeri yeniden girin.\n");
        }
        T1 = okuReel("Malzeme parçasının sıcaklığı T1 (°C) : ");
        T2 = okuReel("Suyun sıcaklığı T2 (°C) : ");
        tutanakUst(muhendis, sicil);
        deneyIsilDenge(mal, c, &m1, &T1, &m2, &T2);
        break;
    }
    default:
        break;
    }
}

static void oturumOzeti(const char *muhendis, const char *sicil,
                        const char *const *deneyAdlari, const int *sayaclar)
{
    int toplam = 0;
    int i;
    for (i = 0; i < DENEY_SAYISI; i++)
        toplam += *(sayaclar + i);
    printf("\n========== OTURUM ÖZETİ ==========\n");
    printf("Mühendis : %s\n", muhendis);
    printf("Sicil No : %s\n", sicil);
    printf("Toplam yapılan deney sayısı : %d\n", toplam);
    for (i = 0; i < DENEY_SAYISI; i++)
    {
        if (*(sayaclar + i) > 0)
            printf("  Deney %d (%s) : %d kez\n", i + 1, *(deneyAdlari + i), *(sayaclar + i));
    }
    printf("==================================\n");
    printf("Program sonlandırıldı. İyi çalışmalar!\n");
}

/* ------------------------------------------------------------------ */
/*  main                                                               */
/* ------------------------------------------------------------------ */

int main(void)
{
    /* Malzeme verileri: aynı indisli paralel diziler (0 = Alüminyum ... 7 = Cam) */
    const char *malzemeler[MALZEME_SAYISI] = {
        "Alüminyum", "Bakır", "Demir", "Gümüş", "Altın", "Kurşun", "Titanyum", "Cam"
    };
    const double ozgulIsi[MALZEME_SAYISI] = {900.0, 385.0, 450.0, 235.0, 129.0, 128.0, 523.0, 840.0};
    const double ozkutle[MALZEME_SAYISI] = {2700.0, 8960.0, 7870.0, 10490.0, 19300.0, 11340.0, 4510.0, 2500.0};
    const double uzamaKatsayisi[MALZEME_SAYISI] = {23e-6, 17e-6, 12e-6, 19e-6, 14e-6, 29e-6, 8.6e-6, 9e-6};
    const double isiIletkenligi[MALZEME_SAYISI] = {237.0, 401.0, 80.0, 429.0, 318.0, 35.0, 22.0, 1.0};
    const char *deneyAdlari[DENEY_SAYISI] = {
        "Isı Miktarı", "Sıcaklık Değişimi", "Kütle Ölçüm", "Isı Sığası", "Boyca Uzama",
        "Hacimce Genleşme", "Isı İletimi", "Isıtıcı Süresi", "Isıl Denge (Kalorimetre)"
    };
    int sayaclar[DENEY_SAYISI] = {0};
    char muhendis[TAMPON_BOYUTU];
    char sicil[TAMPON_BOYUTU];
    int secim;
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    printf("====================================================\n");
    printf("   ISIL DENEYLER SİMÜLASYONU - MALZEME LABORATUVARI\n");
    printf("====================================================\n");
    metinOku("Mühendis adı soyadı : ", muhendis, TAMPON_BOYUTU);
    metinOku("Laboratuvar sicil no : ", sicil, TAMPON_BOYUTU);
    for (;;)
    {
        menuYazdir(deneyAdlari);
        secim = menuSecimiOku();
        if (secim == 0)
            break;
        deneyCalistir(secim, muhendis, sicil, malzemeler, ozgulIsi, ozkutle,
                      uzamaKatsayisi, isiIletkenligi);
        (*(sayaclar + secim - 1))++;
    }
    oturumOzeti(muhendis, sicil, deneyAdlari, sayaclar);
    return 0;
}
