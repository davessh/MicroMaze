#ifndef TEMPORIZADOR_JUEGO_H_
#define TEMPORIZADOR_JUEGO_H_

#include <stdint.h>

void temporizador_juego_inicializar(void);
void temporizador_juego_reiniciar(void);
void temporizador_juego_iniciar(void);
void temporizador_juego_detener(void);
uint16_t temporizador_juego_obtener_segundos(void);
void temporizador_juego_sumar_segundos(uint16_t segundos);
void temporizador_juego_restar_segundos(uint16_t segundos);

#endif
