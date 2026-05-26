#ifndef BOTONES_DRIVER_H_
#define BOTONES_DRIVER_H_

#include <stdint.h>

typedef enum
{
	BOTON_SIN_EVENTO = 0,
	BOTON_ARRIBA_EVENTO,
	BOTON_ABAJO_EVENTO,
	BOTON_ENTER_EVENTO,
	BOTON_IZQUIERDA_EVENTO,
	BOTON_DERECHA_EVENTO
} EventoBoton;

void botones_inicializar(void);
EventoBoton botones_obtener_evento(void);

#endif
