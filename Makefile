# Derleyici
CC = gcc

# Derleme Bayrakları (Flags)
# -Isrc: Kendi header dosyaların (scheduler.h, FreeRTOSConfig.h) burada
# -IFreeRTOS/include: FreeRTOS ana headerları burada
# -pthread: Linux'ta thread kullanımı için şart
CFLAGS = -Wall -g -pthread -I. -Isrc -IFreeRTOS/include -IFreeRTOS/portable/ThirdParty/GCC/Posix

# 1. Senin Yazdığın Kaynak Dosyalar (src içindekiler)
SOURCES = src/main.c \
          src/scheduler.c \
          src/tasks.c

# 2. FreeRTOS Çekirdek Dosyaları (GitHub yapısı)
SOURCES += FreeRTOS/croutine.c \
           FreeRTOS/event_groups.c \
           FreeRTOS/list.c \
           FreeRTOS/queue.c \
           FreeRTOS/stream_buffer.c \
           FreeRTOS/tasks.c \
           FreeRTOS/timers.c

# 3. FreeRTOS Linux Port Dosyaları (PC'de çalışması için gerekli)
SOURCES += FreeRTOS/portable/ThirdParty/GCC/Posix/port.c \
           FreeRTOS/portable/ThirdParty/GCC/Posix/utils/wait_for_event.c \
           FreeRTOS/portable/MemMang/heap_3.c

# Çıktı Dosyasının Adı (Hocanın istediği isim)
TARGET = freertos_sim

# Varsayılan Kural (make yazınca çalışır)
all:
	@echo "Derleme basliyor..."
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET)
	@echo "Derleme basariyla tamamlandi! Calistirmak icin: ./$(TARGET) giris.txt"

# Temizlik Kuralı (make clean yazınca çalışır)
# Hem yeni dosyayı hem de varsa eski 'odev_programi' dosyasını siler
clean:
	rm -f $(TARGET) odev_programi
	@echo "Temizlik yapildi."