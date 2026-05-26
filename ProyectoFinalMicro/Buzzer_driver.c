#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include "Buzzer_driver.h"
#include <avr/io.h>
#include <avr/pgmspace.h>
#include <stdint.h>

#define BUZZER_DDR   DDRB
#define BUZZER_PUERTO  PORTB
#define BUZZER_PIN   PB1

typedef struct
{
	uint16_t frecuencia;
	uint8_t ticks_duracion;
} NotaBuzzer;


static const NotaBuzzer musica_menu_principal[] PROGMEM =
{

	{220, 70}, {0, 12},
	{165, 60}, {0, 10},
	{262, 80}, {0, 14},
	{247, 70}, {0, 12},

	{196, 80}, {0, 14},
	{175, 70}, {0, 10},
	{165, 90}, {0, 18},
	{147, 100}, {0, 24},

	{0, 0}
};

static const NotaBuzzer musica_menu_modos[] PROGMEM =
{

	{330, 18}, {392, 18}, {494, 22}, {0, 6},
	{440, 18}, {494, 18}, {587, 24}, {0, 8},
	{392, 18}, {494, 18}, {659, 26}, {0, 12},
	{523, 18}, {494, 18}, {440, 24}, {0, 16},

	{0, 0}
};

static const NotaBuzzer musica_victoria_final[] PROGMEM =
{

	{523, 16}, {659, 16}, {784, 16}, {1047, 28},
	{0, 8},
	{988, 16}, {784, 16}, {880, 16}, {1047, 36},
	{0, 18},

	{0, 0}
};


static const NotaBuzzer sonido_cursor[] PROGMEM =
{
	{784, 3},
	{0, 0}
};

static const NotaBuzzer sonido_seleccion[] PROGMEM =
{
	{880, 5},
	{1175, 6},
	{0, 0}
};

static const NotaBuzzer sonido_movimiento[] PROGMEM =
{
	{988, 3},
	{0, 0}
};

static const NotaBuzzer sonido_llave[] PROGMEM =
{
	{1047, 6},
	{1319, 6},
	{1568, 8},
	{0, 0}
};

static const NotaBuzzer sonido_puerta[] PROGMEM =
{
	{523, 5},
	{784, 6},
	{1047, 8},
	{0, 0}
};

static const NotaBuzzer sonido_error[] PROGMEM =
{
	{196, 10},
	{0, 4},
	{196, 10},
	{0, 0}
};

static const NotaBuzzer sonido_alarma[] PROGMEM =
{
	{988, 4},
	{0, 2},
	{196, 8},
	{0, 2},
	{988, 4},
	{0, 2},
	{196, 12},
	{0, 0}
};

static const NotaBuzzer sonido_victoria[] PROGMEM =
{
	{784, 8},
	{988, 8},
	{1175, 8},
	{1568, 16},
	{0, 0}
};


static uint8_t buzzer_habilitado = 1;

static uint8_t musica_activa = 0;
static uint8_t indice_musica = 0;
static uint8_t ticks_musica_restantes = 0;
static const NotaBuzzer *musica_actual = musica_menu_principal;

static const NotaBuzzer *secuencia_sonido = 0;
static uint8_t indice_sonido = 0;
static uint8_t ticks_sonido_restantes = 0;


static void buzzer_silenciar(void)
{
	TCCR1A = 0;
	TCCR1B = 0;
	TCNT1 = 0;
	BUZZER_PUERTO &= ~(1 << BUZZER_PIN);
}

static void buzzer_generar_tono(uint16_t frecuencia)
{
	uint32_t valor_ocr = 0;

	if (!buzzer_habilitado || frecuencia == 0)
	{
		buzzer_silenciar();
		return;
	}


	valor_ocr = (F_CPU / (2UL * 8UL * frecuencia)) - 1UL;

	if (valor_ocr > 65535UL)
	{
		buzzer_silenciar();
		return;
	}

	BUZZER_DDR |= (1 << BUZZER_PIN);

	TCCR1A = 0;
	TCCR1B = 0;
	TCNT1 = 0;

	OCR1A = (uint16_t)valor_ocr;

	TCCR1A |= (1 << COM1A0);
	TCCR1B |= (1 << WGM12);
	TCCR1B |= (1 << CS11);
}

static uint16_t buzzer_leer_frecuencia(const NotaBuzzer *secuencia, uint8_t indice)
{
	return pgm_read_word(&(secuencia[indice].frecuencia));
}

static uint8_t buzzer_leer_duracion(const NotaBuzzer *secuencia, uint8_t indice)
{
	return pgm_read_byte(&(secuencia[indice].ticks_duracion));
}

static void buzzer_cargar_nota_musica(void)
{
	uint16_t frecuencia = 0;
	uint8_t duracion = 0;

	if (!buzzer_habilitado || !musica_activa)
	{
		buzzer_silenciar();
		return;
	}

	frecuencia = buzzer_leer_frecuencia(musica_actual, indice_musica);
	duracion = buzzer_leer_duracion(musica_actual, indice_musica);

	if (duracion == 0)
	{
		indice_musica = 0;
		frecuencia = buzzer_leer_frecuencia(musica_actual, indice_musica);
		duracion = buzzer_leer_duracion(musica_actual, indice_musica);
	}

	ticks_musica_restantes = duracion;
	indice_musica++;

	if (frecuencia == 0)
	{
		buzzer_silenciar();
	}
	else
	{
		buzzer_generar_tono(frecuencia);
	}
}

static void buzzer_cargar_nota_sonido(void)
{
	uint16_t frecuencia = 0;
	uint8_t duracion = 0;

	if (!buzzer_habilitado || secuencia_sonido == 0)
	{
		secuencia_sonido = 0;
		buzzer_silenciar();
		return;
	}

	frecuencia = buzzer_leer_frecuencia(secuencia_sonido, indice_sonido);
	duracion = buzzer_leer_duracion(secuencia_sonido, indice_sonido);

	if (duracion == 0)
	{
		secuencia_sonido = 0;
		ticks_sonido_restantes = 0;

		if (musica_activa)
		{
			buzzer_cargar_nota_musica();
		}
		else
		{
			buzzer_silenciar();
		}

		return;
	}

	ticks_sonido_restantes = duracion;
	indice_sonido++;

	if (frecuencia == 0)
	{
		buzzer_silenciar();
	}
	else
	{
		buzzer_generar_tono(frecuencia);
	}
}

static void buzzer_reproducir_sonido(const NotaBuzzer *secuencia)
{
	if (!buzzer_habilitado)
	{
		return;
	}

	secuencia_sonido = secuencia;
	indice_sonido = 0;
	ticks_sonido_restantes = 0;

	buzzer_cargar_nota_sonido();
}

static void buzzer_iniciar_musica(const NotaBuzzer *musica)
{
	musica_actual = musica;
	musica_activa = 1;
	indice_musica = 0;
	ticks_musica_restantes = 0;

	if (buzzer_habilitado && secuencia_sonido == 0)
	{
		buzzer_cargar_nota_musica();
	}
}


void buzzer_inicializar(void)
{
	BUZZER_DDR |= (1 << BUZZER_PIN);
	BUZZER_PUERTO &= ~(1 << BUZZER_PIN);

	buzzer_silenciar();
}

void buzzer_configurar_habilitado(uint8_t habilitado)
{
	buzzer_habilitado = habilitado ? 1 : 0;

	if (!buzzer_habilitado)
	{
		secuencia_sonido = 0;
		ticks_sonido_restantes = 0;
		buzzer_silenciar();
	}
	else
	{
		if (musica_activa)
		{
			indice_musica = 0;
			ticks_musica_restantes = 0;
			buzzer_cargar_nota_musica();
		}
	}
}

uint8_t buzzer_esta_habilitado(void)
{
	return buzzer_habilitado;
}

void buzzer_iniciar_musica_menu(void)
{
	buzzer_iniciar_musica(musica_menu_principal);
}

void buzzer_iniciar_musica_modos(void)
{
	buzzer_iniciar_musica(musica_menu_modos);
}

void buzzer_iniciar_musica_victoria(void)
{
	buzzer_iniciar_musica(musica_victoria_final);
}

void buzzer_detener_musica_menu(void)
{
	musica_activa = 0;
	indice_musica = 0;
	ticks_musica_restantes = 0;

	if (secuencia_sonido == 0)
	{
		buzzer_silenciar();
	}
}

void buzzer_actualizar_10ms(void)
{
	if (!buzzer_habilitado)
	{
		return;
	}

	if (secuencia_sonido != 0)
	{
		if (ticks_sonido_restantes > 0)
		{
			ticks_sonido_restantes--;
		}

		if (ticks_sonido_restantes == 0)
		{
			buzzer_cargar_nota_sonido();
		}

		return;
	}

	if (musica_activa)
	{
		if (ticks_musica_restantes > 0)
		{
			ticks_musica_restantes--;
		}

		if (ticks_musica_restantes == 0)
		{
			buzzer_cargar_nota_musica();
		}
	}
}

void buzzer_sonar_cursor(void)
{
	buzzer_reproducir_sonido(sonido_cursor);
}

void buzzer_sonar_seleccion(void)
{
	buzzer_reproducir_sonido(sonido_seleccion);
}

void buzzer_sonar_movimiento(void)
{
	buzzer_reproducir_sonido(sonido_movimiento);
}

void buzzer_sonar_llave(void)
{
	buzzer_reproducir_sonido(sonido_llave);
}

void buzzer_sonar_puerta(void)
{
	buzzer_reproducir_sonido(sonido_puerta);
}

void buzzer_sonar_error(void)
{
	buzzer_reproducir_sonido(sonido_error);
}

void buzzer_sonar_alarma(void)
{
	buzzer_reproducir_sonido(sonido_alarma);
}

void buzzer_sonar_victoria(void)
{
	buzzer_reproducir_sonido(sonido_victoria);
}
