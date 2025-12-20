#include <stdio.h>
#include <unistd.h> 
#include "scheduler.h"
#include "task.h"

int main(int argc, char* argv[]) {
    char* dosyaAdi = "giris.txt";
    if (argc > 1) {
        dosyaAdi = argv[1];
    }

    printf("--- FreeRTOS Scheduler Projesi ---\n");
    printf("Okunan Dosya: %s\n", dosyaAdi);

    if (baslatici(dosyaAdi) != 0) {
        return -1;
    }
    
    printf("--- FreeRTOS Scheduler Projesi baslatiliyor... ---\n");

    simulasyonuBaslat();

    return 0;
}

void vApplicationIdleHook(void) {
    usleep(1000); 
}

void vApplicationTickHook(void) {
}