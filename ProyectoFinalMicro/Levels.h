#ifndef NIVELES_H_
#define NIVELES_H_

#include <stdint.h>

#define TOTAL_NIVELES 3

char niveles_obtener_celda(uint8_t nivel, uint8_t fila, uint8_t columna);
uint8_t niveles_obtener_filas(uint8_t nivel);
uint8_t niveles_obtener_columnas(uint8_t nivel);

#endif
