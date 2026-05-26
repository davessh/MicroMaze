#include "Buttons_driver.h"
#include <avr/io.h>
#include <stdint.h>

#define BOTON_ARRIBA      PD2
#define BOTON_ABAJO    PD3
#define BOTON_ENTER   PD4
#define BOTON_IZQUIERDA    PD5
#define BOTON_DERECHA   PD6

#define MASCARA_BOTONES    ((1 << BOTON_ARRIBA) | \
(1 << BOTON_ABAJO) | \
(1 << BOTON_ENTER) | \
(1 << BOTON_IZQUIERDA) | \
(1 << BOTON_DERECHA))

#define TICKS_ANTIRREBOTE 3

void botones_inicializar(void)
{
	DDRD &= ~MASCARA_BOTONES;
	PORTD |= MASCARA_BOTONES;
}

static EventoBoton botones_leer_directo(void)
{
	if (!(PIND & (1 << BOTON_ARRIBA)))
	{
		return BOTON_ARRIBA_EVENTO;
	}
	else if (!(PIND & (1 << BOTON_ABAJO)))
	{
		return BOTON_ABAJO_EVENTO;
	}
	else if (!(PIND & (1 << BOTON_ENTER)))
	{
		return BOTON_ENTER_EVENTO;
	}
	else if (!(PIND & (1 << BOTON_IZQUIERDA)))
	{
		return BOTON_IZQUIERDA_EVENTO;
	}
	else if (!(PIND & (1 << BOTON_DERECHA)))
	{
		return BOTON_DERECHA_EVENTO;
	}

	return BOTON_SIN_EVENTO;
}

EventoBoton botones_obtener_evento(void)
{
	static EventoBoton ultimo_estado_directo = BOTON_SIN_EVENTO;
	static EventoBoton estado_estable = BOTON_SIN_EVENTO;
	static uint8_t contador_antirrebote = 0;

	EventoBoton estado_directo = botones_leer_directo();

	if (estado_directo != ultimo_estado_directo)
	{
		ultimo_estado_directo = estado_directo;
		contador_antirrebote = 0;
	}
	else
	{
		if (contador_antirrebote < TICKS_ANTIRREBOTE)
		{
			contador_antirrebote++;
		}
		else
		{
			if (estado_estable != estado_directo)
			{
				estado_estable = estado_directo;

				if (estado_estable != BOTON_SIN_EVENTO)
				{
					return estado_estable;
				}
			}
		}
	}

	return BOTON_SIN_EVENTO;
}
