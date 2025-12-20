#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "FreeRTOS.h"
#include "task.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { YANLIS = 0, DOGRU = 1 } boolean;

struct GOREV {
    char isim[16];
    int satirNo;        
    int varisZamani;
    
    // Kronometrenin başladığı an (Kuyruğa giriş anı)
    // -1 ise çalışıyor demektir (süre işlemez).
    int ilkAskiyaZamani; 
    
    int oncelik;        
    int patlamaZamani;  
    int kalanSure;      
    int gorevId;        
    char renk[10];

    TaskHandle_t handle; 

    // Metotlar
    void (*baslat)(struct GOREV*);             
    void (*askiyaAl)(struct GOREV*);           
    void (*devamEt)(struct GOREV*);            
    void (*sonlandir)(struct GOREV*);          
    void (*oncelikAzalt)(struct GOREV*);       
    char* (*bilgiYazdir)(struct GOREV*);       
    void (*sil)(struct GOREV*);                
};

typedef struct GOREV* Gorev;

typedef struct {
    Gorev* gorevler;
    int kapasite;
    int sayac;
} Kuyruk;

Kuyruk* yeni_Kuyruk(int baslangicKapasitesi);
void kuyruga_Ekle(Kuyruk* k, Gorev g); 
void kuyruktan_Cikar(Kuyruk* k, Gorev g);
Gorev yeni_Gorev(int satirNo, int varis, int oncelik, int sure);
int baslatici(const char* dosyaAdi);
void simulasyonuBaslat();

#endif