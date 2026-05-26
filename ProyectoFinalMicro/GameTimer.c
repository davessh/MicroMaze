#include "GameTimer.h"
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/atomic.h>
#include <stdint.h>

static volatile uint16_t segundos_juego = 0;
static volatile uint16_t contador_ms_juego = 0;
static volatile uint8_t temporizador_juego_corriendo = 0;

void temporizador_juego_inicializar(void)
{
	TCCR0A = 0;
	TCCR0B = 0;
	TCNT0 = 0;

	TCCR0A |= (1 << WGM01);
	OCR0A = 249;

	TIMSK0 |= (1 << OCIE0A);

	TCCR0B |= (1 << CS01) | (1 << CS00);
}

ISR(TIMER0_COMPA_vect)
{
	if (temporizador_juego_corriendo)
	{
		contador_ms_juego++;

		if (contador_ms_juego >= 1000)
		{
			contador_ms_juego = 0;

			if (segundos_juego < 65535)
			{
				segundos_juego++;
			}
		}
	}
}

void temporizador_juego_reiniciar(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		segundos_juego = 0;
		contador_ms_juego = 0;
	}
}

void temporizador_juego_iniciar(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		temporizador_juego_corriendo = 1;
	}
}

void temporizador_juego_detener(void)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		temporizador_juego_corriendo = 0;
	}
}

uint16_t temporizador_juego_obtener_segundos(void)
{
	uint16_t copia_segundos = 0;

	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		copia_segundos = segundos_juego;
	}

	return copia_segundos;
}

void temporizador_juego_sumar_segundos(uint16_t segundos)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		if ((uint16_t)(65535 - segundos_juego) < segundos)
		{
			segundos_juego = 65535;
		}
		else
		{
			segundos_juego += segundos;
		}
	}
}

void temporizador_juego_restar_segundos(uint16_t segundos)
{
	ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
	{
		if (segundos_juego < segundos)
		{
			segundos_juego = 0;
			contador_ms_juego = 0;
		}
		else
		{
			segundos_juego -= segundos;
		}
	}
}
