#include "scheduler.h"

Kuyruk* kuyruklar[4];
Gorev* girisListesi = NULL; 
int toplamGorevSayisi = 0;
Gorev aktifGorev = NULL; 
int globalTaskIsimSayaci = 1; 

// --- KUYRUK FONKSİYONLARI ---
Kuyruk* yeni_Kuyruk(int baslangicKapasitesi) {
    Kuyruk* k = (Kuyruk*)malloc(sizeof(Kuyruk));
    k->gorevler = (Gorev*)malloc(sizeof(Gorev) * baslangicKapasitesi);
    k->kapasite = baslangicKapasitesi;
    k->sayac = 0;
    for(int i=0; i<baslangicKapasitesi; i++) k->gorevler[i] = NULL;
    return k;
}

void kuyruga_Ekle(Kuyruk* k, Gorev g) {
    if (k->sayac >= k->kapasite) {
        int yeniKapasite = k->kapasite * 2;
        if (yeniKapasite == 0) yeniKapasite = 5;
        Gorev* yeniAlan = (Gorev*)realloc(k->gorevler, sizeof(Gorev) * yeniKapasite);
        if (yeniAlan == NULL) return;
        k->gorevler = yeniAlan;
        k->kapasite = yeniKapasite;
    }
    k->gorevler[k->sayac++] = g;
}

void kuyruktan_Cikar(Kuyruk* k, Gorev g) {
    int bulundu = -1;
    for(int i=0; i<k->sayac; i++) {
        if(k->gorevler[i] == g) {
            bulundu = i;
            break;
        }
    }
    if(bulundu != -1) {
        for(int i=bulundu; i < k->sayac - 1; i++) {
            k->gorevler[i] = k->gorevler[i+1];
        }
        k->sayac--;
        k->gorevler[k->sayac] = NULL;
    }
}

// SEÇİCİ
Gorev siradakiGoreviSec() {
    if (kuyruklar[0]->sayac > 0) return kuyruklar[0]->gorevler[0];
    if (kuyruklar[1]->sayac > 0) return kuyruklar[1]->gorevler[0];
    if (kuyruklar[2]->sayac > 0) return kuyruklar[2]->gorevler[0];
    if (kuyruklar[3]->sayac > 0) return kuyruklar[3]->gorevler[0];
    return NULL;
}

// BAŞLATICI (PARSER)
int baslatici(const char* dosyaAdi) {
    for(int i=0; i<4; i++) kuyruklar[i] = yeni_Kuyruk(5);
    FILE* dosya = fopen(dosyaAdi, "r");
    if(!dosya) return -1;
    
    int satirSayisi = 0;
    char tampon[100];
    while(fgets(tampon, sizeof(tampon), dosya)) if(strlen(tampon) > 2) satirSayisi++;
    
    girisListesi = (Gorev*)malloc(sizeof(Gorev) * satirSayisi);
    if(girisListesi == NULL) return -1;
    
    rewind(dosya);
    toplamGorevSayisi = 0;
    int dosyaSatirNo = 0; 
    while(fgets(tampon, sizeof(tampon), dosya)) {
        int v, o, s;
        if(sscanf(tampon, "%d, %d, %d", &v, &o, &s) == 3) {
            girisListesi[toplamGorevSayisi] = yeni_Gorev(dosyaSatirNo, v, o, s);
            toplamGorevSayisi++;
            dosyaSatirNo++;
        }
    }
    fclose(dosya);
    return 0;
}

// --- YÖNETİCİ ---
void YoneticiGorevi(void* param) {
    int zaman = 0;

    // 0. Saniyedekileri Al ve Kuyruğa Ekle
    for(int i=0; i<toplamGorevSayisi; i++) {
        Gorev g = girisListesi[i];
        if(g != NULL && g->varisZamani == 0) {
            g->baslat(g); 
            // [KRİTİK] Kuyruğa girdiği an bekleme sayacı başlar!
            g->ilkAskiyaZamani = 0; 
            kuyruga_Ekle(kuyruklar[g->oncelik], g);
        }
    }
    
    // İlk Seçim
    Gorev secilen = siradakiGoreviSec();
    if(secilen != NULL) {
        if (secilen->isim[0] == '\0') snprintf(secilen->isim, 16, "task%d", globalTaskIsimSayaci++);
        
        // [KRİTİK] Seçildiği an sayacı DURDUR (-1 yap).
        // Çünkü artık beklemiyor, çalışıyor.
        secilen->ilkAskiyaZamani = -1; 
        
        aktifGorev = secilen;
        aktifGorev->devamEt(aktifGorev);
    }

    while(1) {
        // 1. ZAMANI İLERLET
        vTaskDelay(pdMS_TO_TICKS(1000));
        zaman++;

        // 2. BEKLEME SÜRESİ (TIMEOUT) TARAMASI
        // Sadece kuyrukta bekleyenleri (ilkAskiyaZamani != -1 olanları) kontrol et.
        for(int i=0; i<toplamGorevSayisi; i++) {
            Gorev g = girisListesi[i];
            
            // Görev yaşıyor VE kuyrukta bekliyorsa (sayacı aktifse)
            if(g != NULL && g->handle != NULL && eTaskGetState(g->handle) != eDeleted && g->ilkAskiyaZamani != -1) {
                
                // [GÜNCELLEME] Önceliği 0 (ACİL) olanlar kuyrukta beklese bile ölmez!
                // Diğerleri 20 saniye beklerse ölür.
                if (g->oncelik != 0 && (zaman - g->ilkAskiyaZamani) >= 20) {
                    
                    // İsimsiz ölmesin diye kontrol
                    if (g->isim[0] == '\0') snprintf(g->isim, 16, "task%d", globalTaskIsimSayaci++);

                    g->sonlandir(g); // "zamanaşımı" mesajı basar ve siler
                    kuyruktan_Cikar(kuyruklar[g->oncelik], g);
                    
                    if(g == aktifGorev) aktifGorev = NULL;
                }
            }
        }

        // 3. AKTİF GÖREVİ DEĞERLENDİR
        if (aktifGorev != NULL) {
            aktifGorev->kalanSure--;

            // A) Bitti
            if (aktifGorev->kalanSure <= 0) {
                 aktifGorev->sonlandir(aktifGorev); 
                 kuyruktan_Cikar(kuyruklar[aktifGorev->oncelik], aktifGorev);
                 aktifGorev = NULL; 
            }
            // B) Acil (Prio 0)
            else if (aktifGorev->oncelik == 0) {
                 // Dokunma (Çalışmaya devam eder)
            }
            // C) Kullanıcı -> Ceza (Süre doldu, askıya al)
            else {
                // [KRİTİK] Kuyruğa geri dönüyor, SAYACI TEKRAR BAŞLAT (Şimdiki zaman)
                aktifGorev->ilkAskiyaZamani = zaman;

                aktifGorev->askiyaAl(aktifGorev);
                kuyruktan_Cikar(kuyruklar[aktifGorev->oncelik], aktifGorev);
                aktifGorev->oncelikAzalt(aktifGorev);
                kuyruga_Ekle(kuyruklar[aktifGorev->oncelik], aktifGorev);
                aktifGorev = NULL; 
            }
        }

        // 4. YENİ GELENLERİ AL
        for(int i=0; i<toplamGorevSayisi; i++) {
            Gorev g = girisListesi[i];
            if(g != NULL && g->varisZamani == zaman) {
                g->baslat(g); 
                // [KRİTİK] Kuyruğa giriyor, bekleme sayacını BAŞLAT!
                g->ilkAskiyaZamani = zaman;
                kuyruga_Ekle(kuyruklar[g->oncelik], g);
            }
        }

        // 5. SEÇİM YAP (Scheduling)
        secilen = siradakiGoreviSec();

        if (secilen != NULL) {
            // Eğer şu an çalışan varsa ve değişecekse
            if (aktifGorev != NULL && aktifGorev != secilen) {
                
                // Çalışan görev Prio 0 değilse (yani normal görevse) askıya alınıyor demektir.
                if(aktifGorev->oncelik > 0) {
                     // Askıya alındığı için bekleme sayacını BAŞLAT
                     aktifGorev->ilkAskiyaZamani = zaman;
                     aktifGorev->askiyaAl(aktifGorev);
                }
            }

            // Yeni görevi çalıştır
            if (aktifGorev != secilen) {
                if (secilen->isim[0] == '\0') snprintf(secilen->isim, 16, "task%d", globalTaskIsimSayaci++);
                
                // [KRİTİK] Seçilen görevin sayacını DURDUR (-1 yap).
                // Çünkü artık beklemiyor, CPU'da çalışıyor.
                secilen->ilkAskiyaZamani = -1;

                aktifGorev = secilen;
                aktifGorev->devamEt(aktifGorev);
            }
        }

        // Çıkış Kontrolü (Herkes bitti mi?)
        int aktifSayi = 0;
        for(int i=0; i<toplamGorevSayisi; i++) 
             if(girisListesi[i]->handle != NULL && eTaskGetState(girisListesi[i]->handle) != eDeleted) aktifSayi++;
             else if(girisListesi[i]->varisZamani > zaman) aktifSayi++;

        if(aktifSayi == 0 && zaman > 2) {
            free(girisListesi);
            for(int i=0; i<4; i++) { free(kuyruklar[i]->gorevler); free(kuyruklar[i]); }
            vTaskEndScheduler();
            exit(0);
        }
    }
}

void simulasyonuBaslat() {
    xTaskCreate(YoneticiGorevi, "Yonetici", 2048, NULL, tskIDLE_PRIORITY + 10, NULL);
    vTaskStartScheduler();
}