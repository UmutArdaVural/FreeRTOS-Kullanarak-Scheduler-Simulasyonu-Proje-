#include "scheduler.h"

// Renkler
const char* RENK_KODLARI[] = { "\033[0;31m", "\033[0;32m", "\033[0;33m", "\033[0;34m", "\033[0;35m", "\033[0;36m" };
const char* R_RESET = "\033[0m";

void gorevCalis(void* parametreler);
void baslat_impl(Gorev this);
void askiyaAl_impl(Gorev this);
void devamEt_impl(Gorev this);
void sonlandir_impl(Gorev this);
void oncelikAzalt_impl(Gorev this);
char* bilgiYazdir_impl(Gorev this);
void sil_impl(Gorev this);

Gorev yeni_Gorev(int satirNo, int varis, int oncelik, int sure) {
    Gorev this = (Gorev)malloc(sizeof(struct GOREV));
    if (this == NULL) return NULL;

    this->isim[0] = '\0'; 
    this->gorevId = satirNo; 
    
    // Kronometre kapalı başlar (-1)
    this->ilkAskiyaZamani = -1;
    
    this->varisZamani = varis;
    this->oncelik = oncelik;
    this->patlamaZamani = sure;
    this->kalanSure = sure;
    this->handle = NULL;
    strcpy(this->renk, RENK_KODLARI[satirNo % 6]);

    this->baslat = &baslat_impl;
    this->askiyaAl = &askiyaAl_impl;
    this->devamEt = &devamEt_impl;
    this->sonlandir = &sonlandir_impl;
    this->oncelikAzalt = &oncelikAzalt_impl;
    this->bilgiYazdir = &bilgiYazdir_impl;
    this->sil = &sil_impl;
    return this;
}

// Zaman Değeri: Küsuratı atar, tam sayı gibi gösterir (örn: 1.0000)
#define ZAMAN_VAL (float)((int)(xTaskGetTickCount() / 1000))

void gorevCalis(void* parametreler) {
    Gorev this = (Gorev)parametreler;
    
    // Not: "başladı" mesajı artık devamEt fonksiyonunda basılıyor.

    while (this->kalanSure > 0) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        
        // 1 saniye geçtikten sonra hala işi varsa "yürütülüyor" yazar
        if (this->kalanSure < this->patlamaZamani) {
             // [DÜZELTİLDİ] printf içindeki makro kaldırıldı, format elle yazıldı.
             printf("%s%-10.4f sn   %-10s   %-15s   (id:%04d   öncelik:%d   kalan süre:%d sn)%s\n", 
                   this->renk, ZAMAN_VAL, this->isim, "yürütülüyor", this->gorevId, this->oncelik, this->kalanSure, R_RESET);
        }
    }
    
    this->handle = NULL;
    vTaskDelete(NULL);
}

void baslat_impl(Gorev this) {
    if (!this) return;
    xTaskCreate(gorevCalis, this->isim, 2048, (void*)this, tskIDLE_PRIORITY + 2, &this->handle);
    if(this->handle != NULL) vTaskSuspend(this->handle);
}

void askiyaAl_impl(Gorev this) { 
    if(this && this->handle) {
        vTaskSuspend(this->handle);
        
        // Bir sonraki önceliği göster
        int gosterilecekOncelik = this->oncelik;
        if (this->oncelik < 3) gosterilecekOncelik = this->oncelik + 1;

        // [DÜZELTİLDİ]
        printf("%s%-10.4f sn   %-10s   %-15s   (id:%04d   öncelik:%d   kalan süre:%d sn)%s\n", 
               this->renk, ZAMAN_VAL, this->isim, "askıda", this->gorevId, gosterilecekOncelik, this->kalanSure, R_RESET);
    }
}

void devamEt_impl(Gorev this) { 
    if(this && this->handle) {
        vTaskResume(this->handle);
        // [DÜZELTİLDİ]
        printf("%s%-10.4f sn   %-10s   %-15s   (id:%04d   öncelik:%d   kalan süre:%d sn)%s\n", 
           this->renk, ZAMAN_VAL, this->isim, "başladı", this->gorevId, this->oncelik, this->kalanSure, R_RESET);
    }
}

void sonlandir_impl(Gorev this) { 
    if(this && this->handle) {
        int suAnkiZaman = xTaskGetTickCount() / 1000;
        
        // Timeout kontrolü
        if (this->ilkAskiyaZamani != -1 && (suAnkiZaman - this->ilkAskiyaZamani) >= 20) {
             // [DÜZELTİLDİ]
             printf("%s%-10.4f sn   %-10s   %-15s   (id:%04d   öncelik:%d   kalan süre:%d sn)%s\n", 
                   this->renk, ZAMAN_VAL, this->isim, "zamanaşımı", this->gorevId, this->oncelik, this->kalanSure, R_RESET);
        } else {
             // [DÜZELTİLDİ]
             printf("%s%-10.4f sn   %-10s   %-15s   (id:%04d   öncelik:%d   kalan süre:0 sn)%s\n", 
                   this->renk, ZAMAN_VAL, this->isim, "sonlandı", this->gorevId, this->oncelik, R_RESET);
        }
        
        vTaskDelete(this->handle); 
    }
    this->handle = NULL; 
}
void oncelikAzalt_impl(Gorev this) {
    if (this->oncelik > 0 && this->oncelik < 3) this->oncelik++;
}
char* bilgiYazdir_impl(Gorev this) { return NULL; }
void sil_impl(Gorev this) { if(this) free(this); }