#include "Game.h"
#include "LCD.h"
#include "Levels.h"
#include "Buzzer_driver.h"
#include <stdint.h>

#define LCD_FILAS 4
#define LCD_COLUMNAS 20

#define CARACTER_PARED    '#'
#define CARACTER_META    'X'
#define CARACTER_JUGADOR  '@'
#define CARACTER_LLAVE     'K'
#define CARACTER_PUERTA    'D'
#define CARACTER_AZAR  'R'

#define DIBUJO_PARED    ((char)0)
#define DIBUJO_JUGADOR  ((char)1)
#define DIBUJO_META    ((char)2)
#define DIBUJO_LLAVE     ((char)3)
#define DIBUJO_PUERTA    ((char)4)
#define DIBUJO_AZAR  ((char)5)
#define DIBUJO_CURSOR_MENU  ((char)6)
#define DIBUJO_PUERTA_ABIERTA ((char)7)

#define DIRECCION_JUGADOR_ABAJO   0
#define DIRECCION_JUGADOR_ARRIBA     1
#define DIRECCION_JUGADOR_IZQUIERDA   2
#define DIRECCION_JUGADOR_DERECHA  3

static uint8_t nivel_actual = 0;

static uint8_t fila_jugador = 1;
static uint8_t columna_jugador = 1;

static uint8_t fila_camara = 0;
static uint8_t columna_camara = 0;

static uint16_t pasos = 0;

static uint8_t tiene_llave = 0;
static uint8_t llave_recogida = 0;
static uint8_t puerta_abierta = 0;
static uint8_t objeto_azar_recogido = 0;

static uint8_t objetos_azar_habilitados = 0;
static uint8_t paredes_mortales_habilitadas = 0;
static uint8_t direccion_jugador = DIRECCION_JUGADOR_ABAJO;
static uint8_t cuadro_animacion_meta = 0;
static uint8_t ticks_animacion_meta = 0;
static uint8_t cuadro_animacion_azar = 0;
static uint8_t ticks_animacion_azar = 0;

static const uint8_t lcd_caracter_pared[8] =
{
	0x1F,
	0x15,
	0x1F,
	0x0A,
	0x1F,
	0x15,
	0x1F,
	0x1F
};

static const uint8_t lcd_caracter_jugador[8] =
{
	0x04,
	0x0E,
	0x15,
	0x04,
	0x0E,
	0x04,
	0x0A,
	0x11
};

static const uint8_t lcd_caracter_jugador_arriba[8] =
{
	0x04,
	0x0E,
	0x15,
	0x04,
	0x0E,
	0x04,
	0x11,
	0x0A
};

static const uint8_t lcd_caracter_jugador_izquierda[8] =
{
	0x04,
	0x0E,
	0x15,
	0x05,
	0x0E,
	0x14,
	0x0A,
	0x11
};

static const uint8_t lcd_caracter_jugador_derecha[8] =
{
	0x04,
	0x0E,
	0x15,
	0x14,
	0x0E,
	0x05,
	0x0A,
	0x11
};

static const uint8_t lcd_caracter_jugador_llave[8] =
{
	0x04,
	0x0E,
	0x15,
	0x04,
	0x0F,
	0x05,
	0x0A,
	0x11
};

static const uint8_t lcd_caracter_jugador_llave_arriba[8] =
{
	0x04,
	0x0E,
	0x15,
	0x04,
	0x0F,
	0x05,
	0x11,
	0x0A
};

static const uint8_t lcd_caracter_jugador_llave_izquierda[8] =
{
	0x04,
	0x0E,
	0x15,
	0x05,
	0x0F,
	0x15,
	0x0A,
	0x11
};

static const uint8_t lcd_caracter_jugador_llave_derecha[8] =
{
	0x04,
	0x0E,
	0x15,
	0x14,
	0x1E,
	0x15,
	0x0A,
	0x11
};

static const uint8_t lcd_caracter_meta[8] =
{
	0x00,
	0x11,
	0x0A,
	0x04,
	0x0A,
	0x11,
	0x00,
	0x00
};

static const uint8_t lcd_caracter_meta_alt[8] =
{
	0x00,
	0x0A,
	0x11,
	0x0E,
	0x11,
	0x0A,
	0x00,
	0x00
};

static const uint8_t lcd_caracter_llave[8] =
{
	0x0E,
	0x11,
	0x11,
	0x0E,
	0x04,
	0x06,
	0x04,
	0x06
};

static const uint8_t lcd_caracter_puerta[8] =
{
	0x0E,
	0x11,
	0x11,
	0x11,
	0x15,
	0x11,
	0x11,
	0x1F
};

static const uint8_t lcd_caracter_puerta_abierta[8] =
{
	0x0E,
	0x11,
	0x10,
	0x10,
	0x10,
	0x10,
	0x11,
	0x1F
};

static const uint8_t lcd_caracter_azar[8] =
{
	0x0E,
	0x11,
	0x01,
	0x02,
	0x04,
	0x00,
	0x04,
	0x00
};

static const uint8_t lcd_caracter_azar_alt[8] =
{
	0x04,
	0x04,
	0x04,
	0x04,
	0x04,
	0x00,
	0x04,
	0x00
};

static const uint8_t lcd_caracter_cursor_menu[8] =
{
	0x00,
	0x08,
	0x0C,
	0x0E,
	0x0C,
	0x08,
	0x00,
	0x00
};

static char juego_obtener_celda_mapa(uint8_t fila, uint8_t columna)
{
	return niveles_obtener_celda(nivel_actual, fila, columna);
}

static void juego_cargar_sprite_jugador(uint8_t direccion)
{
	direccion_jugador = direccion;

	if (tiene_llave)
	{
		if (direccion == DIRECCION_JUGADOR_ARRIBA)
		{
			lcd_create_character(1, lcd_caracter_jugador_llave_arriba);
		}
		else if (direccion == DIRECCION_JUGADOR_IZQUIERDA)
		{
			lcd_create_character(1, lcd_caracter_jugador_llave_izquierda);
		}
		else if (direccion == DIRECCION_JUGADOR_DERECHA)
		{
			lcd_create_character(1, lcd_caracter_jugador_llave_derecha);
		}
		else
		{
			lcd_create_character(1, lcd_caracter_jugador_llave);
		}
	}
	else
	{
		if (direccion == DIRECCION_JUGADOR_ARRIBA)
		{
			lcd_create_character(1, lcd_caracter_jugador_arriba);
		}
		else if (direccion == DIRECCION_JUGADOR_IZQUIERDA)
		{
			lcd_create_character(1, lcd_caracter_jugador_izquierda);
		}
		else if (direccion == DIRECCION_JUGADOR_DERECHA)
		{
			lcd_create_character(1, lcd_caracter_jugador_derecha);
		}
		else
		{
			lcd_create_character(1, lcd_caracter_jugador);
		}
	}
}

static void juego_actualizar_direccion_jugador(int8_t cambio_fila, int8_t cambio_columna)
{
	uint8_t nueva_direccion = DIRECCION_JUGADOR_ABAJO;

	if (cambio_fila < 0)
	{
		nueva_direccion = DIRECCION_JUGADOR_ARRIBA;
	}
	else if (cambio_columna < 0)
	{
		nueva_direccion = DIRECCION_JUGADOR_IZQUIERDA;
	}
	else if (cambio_columna > 0)
	{
		nueva_direccion = DIRECCION_JUGADOR_DERECHA;
	}

	if (nueva_direccion != direccion_jugador)
	{
		juego_cargar_sprite_jugador(nueva_direccion);
	}
}

static char juego_obtener_celda_visible(uint8_t fila, uint8_t columna)
{
	char celda = juego_obtener_celda_mapa(fila, columna);

	if (celda == CARACTER_PARED)
	{
		return DIBUJO_PARED;
	}

	if (celda == CARACTER_META)
	{
		return DIBUJO_META;
	}

	if (celda == CARACTER_LLAVE && llave_recogida)
	{
		return ' ';
	}

	if (celda == CARACTER_LLAVE)
	{
		return DIBUJO_LLAVE;
	}

	if (celda == CARACTER_PUERTA && puerta_abierta)
	{
		return DIBUJO_PUERTA_ABIERTA;
	}

	if (celda == CARACTER_PUERTA)
	{
		return DIBUJO_PUERTA;
	}

	if (celda == CARACTER_AZAR && (!objetos_azar_habilitados || objeto_azar_recogido))
	{
		return ' ';
	}

	if (celda == CARACTER_AZAR)
	{
		return DIBUJO_AZAR;
	}

	return celda;
}

static uint8_t juego_es_ultimo_nivel(void)
{
	if (nivel_actual >= (TOTAL_NIVELES - 1))
	{
		return 1;
	}

	return 0;
}

static void juego_actualizar_camara(void)
{
	uint8_t filas_mapa = niveles_obtener_filas(nivel_actual);
	uint8_t columnas_mapa = niveles_obtener_columnas(nivel_actual);

	int16_t nueva_fila_camara = 0;
	int16_t nueva_columna_camara = 0;

	int16_t fila_camara_maxima = 0;
	int16_t columna_camara_maxima = 0;

	if (filas_mapa > LCD_FILAS)
	{
		fila_camara_maxima = filas_mapa - LCD_FILAS;
	}

	if (columnas_mapa > LCD_COLUMNAS)
	{
		columna_camara_maxima = columnas_mapa - LCD_COLUMNAS;
	}

	nueva_fila_camara = (int16_t)fila_jugador - (LCD_FILAS / 2);
	nueva_columna_camara = (int16_t)columna_jugador - (LCD_COLUMNAS / 2);

	if (nueva_fila_camara < 0)
	{
		nueva_fila_camara = 0;
	}

	if (nueva_columna_camara < 0)
	{
		nueva_columna_camara = 0;
	}

	if (nueva_fila_camara > fila_camara_maxima)
	{
		nueva_fila_camara = fila_camara_maxima;
	}

	if (nueva_columna_camara > columna_camara_maxima)
	{
		nueva_columna_camara = columna_camara_maxima;
	}

	fila_camara = (uint8_t)nueva_fila_camara;
	columna_camara = (uint8_t)nueva_columna_camara;
}

void juego_dibujar_ventana(void)
{
	uint8_t fila_lcd = 0;
	uint8_t columna_lcd = 0;
	uint8_t fila_mapa = 0;
	uint8_t columna_mapa = 0;
	char celda = ' ';

	for (fila_lcd = 0; fila_lcd < LCD_FILAS; fila_lcd++)
	{
		lcd_goto_xy(fila_lcd, 0);

		for (columna_lcd = 0; columna_lcd < LCD_COLUMNAS; columna_lcd++)
		{
			fila_mapa = fila_camara + fila_lcd;
			columna_mapa = columna_camara + columna_lcd;

			if (fila_mapa == fila_jugador && columna_mapa == columna_jugador)
			{
				lcd_write_character(DIBUJO_JUGADOR);
			}
			else
			{
				celda = juego_obtener_celda_visible(fila_mapa, columna_mapa);
				lcd_write_character(celda);
			}
		}
	}
}

static void juego_reiniciar_estado_nivel(void)
{
	fila_jugador = 1;
	columna_jugador = 1;

	fila_camara = 0;
	columna_camara = 0;

	tiene_llave = 0;
	llave_recogida = 0;
	puerta_abierta = 0;
	objeto_azar_recogido = 0;
	juego_cargar_sprite_jugador(DIRECCION_JUGADOR_ABAJO);
	lcd_create_character(5, lcd_caracter_azar);
	cuadro_animacion_azar = 0;
	ticks_animacion_azar = 0;

	juego_actualizar_camara();
	juego_dibujar_ventana();
}

void juego_configurar_reglas_especiales(uint8_t habilitar_objetos_azar, uint8_t habilitar_paredes_mortales)
{
	objetos_azar_habilitados = habilitar_objetos_azar ? 1 : 0;
	paredes_mortales_habilitadas = habilitar_paredes_mortales ? 1 : 0;
}

void juego_cargar_caracteres_personalizados(void)
{
	lcd_create_character(0, lcd_caracter_pared);
	juego_cargar_sprite_jugador(DIRECCION_JUGADOR_ABAJO);
	lcd_create_character(2, lcd_caracter_meta);
	lcd_create_character(3, lcd_caracter_llave);
	lcd_create_character(4, lcd_caracter_puerta);
	lcd_create_character(5, lcd_caracter_azar);
	lcd_create_character(6, lcd_caracter_cursor_menu);
	lcd_create_character(7, lcd_caracter_puerta_abierta);
	cuadro_animacion_meta = 0;
	ticks_animacion_meta = 0;
	cuadro_animacion_azar = 0;
	ticks_animacion_azar = 0;
}

void juego_actualizar_animacion_meta_10ms(void)
{
	ticks_animacion_meta++;

	if (ticks_animacion_meta >= 45)
	{
		ticks_animacion_meta = 0;

		if (cuadro_animacion_meta)
		{
			cuadro_animacion_meta = 0;
			lcd_create_character(2, lcd_caracter_meta);
		}
		else
		{
			cuadro_animacion_meta = 1;
			lcd_create_character(2, lcd_caracter_meta_alt);
		}
	}

	ticks_animacion_azar++;

	if (ticks_animacion_azar < 60)
	{
		return;
	}

	ticks_animacion_azar = 0;

	if (cuadro_animacion_azar)
	{
		cuadro_animacion_azar = 0;
		lcd_create_character(5, lcd_caracter_azar);
	}
	else
	{
		cuadro_animacion_azar = 1;
		lcd_create_character(5, lcd_caracter_azar_alt);
	}
}

void juego_iniciar_nuevo(void)
{
	nivel_actual = 0;
	pasos = 0;

	juego_reiniciar_estado_nivel();
}

void juego_iniciar_siguiente_nivel(void)
{
	if (nivel_actual < (TOTAL_NIVELES - 1))
	{
		nivel_actual++;
	}

	juego_reiniciar_estado_nivel();
}

static ResultadoJuego juego_intentar_mover(int8_t cambio_fila, int8_t cambio_columna)
{
	int16_t nueva_fila = 0;
	int16_t nueva_columna = 0;

	uint8_t filas_mapa = niveles_obtener_filas(nivel_actual);
	uint8_t columnas_mapa = niveles_obtener_columnas(nivel_actual);

	char objetivo = ' ';
	uint8_t sonido_especial = 0;
	uint8_t llave_tomada = 0;
	uint8_t puerta_abierta_ahora = 0;
	uint8_t objeto_azar_tomado = 0;

	nueva_fila = (int16_t)fila_jugador + cambio_fila;
	nueva_columna = (int16_t)columna_jugador + cambio_columna;

	if (nueva_fila < 0 || nueva_fila >= filas_mapa)
	{
		if (paredes_mortales_habilitadas)
		{
			buzzer_sonar_alarma();
			return RESULTADO_JUEGO_MUERTE;
		}

		buzzer_sonar_error();
		return RESULTADO_JUEGO_NADA;
	}

	if (nueva_columna < 0 || nueva_columna >= columnas_mapa)
	{
		if (paredes_mortales_habilitadas)
		{
			buzzer_sonar_alarma();
			return RESULTADO_JUEGO_MUERTE;
		}

		buzzer_sonar_error();
		return RESULTADO_JUEGO_NADA;
	}

	objetivo = juego_obtener_celda_mapa((uint8_t)nueva_fila, (uint8_t)nueva_columna);

	if (objetivo == CARACTER_PARED)
	{
		if (paredes_mortales_habilitadas)
		{
			buzzer_sonar_alarma();
			return RESULTADO_JUEGO_MUERTE;
		}

		buzzer_sonar_error();
		return RESULTADO_JUEGO_NADA;
	}

	if (objetivo == CARACTER_PUERTA && !tiene_llave && !puerta_abierta)
	{
		buzzer_sonar_error();
		return RESULTADO_JUEGO_NADA;
	}

	if (objetivo == CARACTER_LLAVE && !llave_recogida)
	{
		tiene_llave = 1;
		llave_recogida = 1;
		llave_tomada = 1;
		buzzer_sonar_llave();
		sonido_especial = 1;
	}

	if (objetivo == CARACTER_PUERTA && tiene_llave && !puerta_abierta)
	{
		puerta_abierta = 1;
		puerta_abierta_ahora = 1;
		buzzer_sonar_puerta();
		sonido_especial = 1;
	}

	if (objetivo == CARACTER_AZAR && objetos_azar_habilitados && !objeto_azar_recogido)
	{
		objeto_azar_recogido = 1;
		objeto_azar_tomado = 1;
		sonido_especial = 1;
	}

	juego_actualizar_direccion_jugador(cambio_fila, cambio_columna);

	if (llave_tomada)
	{
		juego_cargar_sprite_jugador(direccion_jugador);
	}

	fila_jugador = (uint8_t)nueva_fila;
	columna_jugador = (uint8_t)nueva_columna;
	pasos++;

	if (objetivo == CARACTER_META)
	{
		buzzer_sonar_victoria();

		if (juego_es_ultimo_nivel())
		{
			return RESULTADO_JUEGO_COMPLETO;
		}
		else
		{
			return RESULTADO_JUEGO_NIVEL_COMPLETO;
		}
	}

	if (!sonido_especial)
	{
		buzzer_sonar_movimiento();
	}

	juego_actualizar_camara();
	juego_dibujar_ventana();

	if (objeto_azar_tomado)
	{
		return RESULTADO_JUEGO_OBJETO_AZAR;
	}

	if (puerta_abierta_ahora)
	{
		return RESULTADO_JUEGO_PUERTA;
	}

	if (llave_tomada)
	{
		return RESULTADO_JUEGO_LLAVE;
	}

	return RESULTADO_JUEGO_MOVIO;
}

ResultadoJuego juego_manejar_boton(EventoBoton evento)
{
	if (evento == BOTON_ARRIBA_EVENTO)
	{
		return juego_intentar_mover(-1, 0);
	}
	else if (evento == BOTON_ABAJO_EVENTO)
	{
		return juego_intentar_mover(1, 0);
	}
	else if (evento == BOTON_IZQUIERDA_EVENTO)
	{
		return juego_intentar_mover(0, -1);
	}
	else if (evento == BOTON_DERECHA_EVENTO)
	{
		return juego_intentar_mover(0, 1);
	}

	return RESULTADO_JUEGO_NADA;
}

uint8_t juego_obtener_nivel_actual(void)
{
	return nivel_actual;
}

uint8_t juego_obtener_total_niveles(void)
{
	return TOTAL_NIVELES;
}

uint16_t juego_obtener_pasos(void)
{
	return pasos;
}

uint8_t juego_tiene_llave(void)
{
	return tiene_llave;
}
