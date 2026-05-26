#ifndef JUEGO_H_
#define JUEGO_H_

#include <stdint.h>
#include "Buttons_driver.h"

typedef enum
{
	RESULTADO_JUEGO_NADA = 0,
	RESULTADO_JUEGO_MOVIO,
	RESULTADO_JUEGO_LLAVE,
	RESULTADO_JUEGO_PUERTA,
	RESULTADO_JUEGO_OBJETO_AZAR,
	RESULTADO_JUEGO_MUERTE,
	RESULTADO_JUEGO_NIVEL_COMPLETO,
	RESULTADO_JUEGO_COMPLETO
} ResultadoJuego;

void juego_configurar_reglas_especiales(uint8_t objetos_azar_habilitados, uint8_t paredes_mortales_habilitadas);
void juego_cargar_caracteres_personalizados(void);
void juego_actualizar_animacion_meta_10ms(void);

void juego_iniciar_nuevo(void);
void juego_iniciar_siguiente_nivel(void);
void juego_dibujar_ventana(void);

ResultadoJuego juego_manejar_boton(EventoBoton evento);

uint8_t juego_obtener_nivel_actual(void);
uint8_t juego_obtener_total_niveles(void);
uint16_t juego_obtener_pasos(void);
uint8_t juego_tiene_llave(void);

#endif
