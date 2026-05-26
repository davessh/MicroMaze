#include "EEPROM_driver.h"
#include <avr/eeprom.h>
#include <stdint.h>

#define EEPROM_VALOR_MAGICO 0xC8

static uint8_t  EEMEM ee_marca;
static uint16_t EEMEM ee_tiempos[EEPROM_CANTIDAD_RANKINGS][EEPROM_TAMANO_RANKING];
static char     EEMEM ee_nombres[EEPROM_CANTIDAD_RANKINGS][EEPROM_TAMANO_RANKING][EEPROM_LONGITUD_NOMBRE];

static uint8_t eeprom_normalizar_ranking(uint8_t ranking)
{
	if (ranking >= EEPROM_CANTIDAD_RANKINGS)
	{
		return EEPROM_RANKING_EXPLORACION;
	}

	return ranking;
}

static uint16_t eeprom_leer_tiempo(uint8_t ranking, uint8_t indice)
{
	if (indice >= EEPROM_TAMANO_RANKING)
	{
		return EEPROM_SIN_RECORD;
	}

	ranking = eeprom_normalizar_ranking(ranking);

	return eeprom_read_word(&ee_tiempos[ranking][indice]);
}

static void eeprom_guardar_tiempo(uint8_t ranking, uint8_t indice, uint16_t valor)
{
	if (indice < EEPROM_TAMANO_RANKING)
	{
		ranking = eeprom_normalizar_ranking(ranking);
		eeprom_update_word(&ee_tiempos[ranking][indice], valor);
	}
}

static void eeprom_guardar_nombre(uint8_t ranking, uint8_t indice, const char *nombre)
{
	uint8_t i = 0;
	char caracter = '-';

	if (indice >= EEPROM_TAMANO_RANKING)
	{
		return;
	}

	ranking = eeprom_normalizar_ranking(ranking);

	for (i = 0; i < EEPROM_LONGITUD_NOMBRE; i++)
	{
		caracter = nombre[i];

		if (caracter == '\0')
		{
			caracter = '-';
		}

		eeprom_update_byte((uint8_t *)&ee_nombres[ranking][indice][i], (uint8_t)caracter);
	}
}

void eeprom_obtener_nombre_por_modo(uint8_t ranking, uint8_t indice, char *buffer_nombre)
{
	uint8_t i = 0;
	char caracter = '-';

	if (indice >= EEPROM_TAMANO_RANKING)
	{
		for (i = 0; i < EEPROM_LONGITUD_NOMBRE; i++)
		{
			buffer_nombre[i] = '-';
		}

		buffer_nombre[EEPROM_LONGITUD_NOMBRE] = '\0';
		return;
	}

	ranking = eeprom_normalizar_ranking(ranking);

	for (i = 0; i < EEPROM_LONGITUD_NOMBRE; i++)
	{
		caracter = (char)eeprom_read_byte((uint8_t *)&ee_nombres[ranking][indice][i]);

		if (caracter < 32 || caracter > 126)
		{
			caracter = '-';
		}

		buffer_nombre[i] = caracter;
	}

	buffer_nombre[EEPROM_LONGITUD_NOMBRE] = '\0';
}

void eeprom_inicializar(void)
{
	uint8_t marca = eeprom_read_byte(&ee_marca);

	if (marca != EEPROM_VALOR_MAGICO)
	{
		eeprom_borrar_records();
		eeprom_update_byte(&ee_marca, EEPROM_VALOR_MAGICO);
	}
}

uint8_t eeprom_hay_algun_record_por_modo(uint8_t ranking)
{
	uint8_t i = 0;

	for (i = 0; i < EEPROM_TAMANO_RANKING; i++)
	{
		if (eeprom_leer_tiempo(ranking, i) != EEPROM_SIN_RECORD)
		{
			return 1;
		}
	}

	return 0;
}

uint8_t eeprom_hay_record_en_posicion_por_modo(uint8_t ranking, uint8_t indice)
{
	if (indice >= EEPROM_TAMANO_RANKING)
	{
		return 0;
	}

	if (eeprom_leer_tiempo(ranking, indice) == EEPROM_SIN_RECORD)
	{
		return 0;
	}

	return 1;
}

uint16_t eeprom_obtener_tiempo_por_modo(uint8_t ranking, uint8_t indice)
{
	return eeprom_leer_tiempo(ranking, indice);
}


uint8_t eeprom_obtener_posicion_insercion_por_modo(uint8_t ranking, uint16_t segundos_tiempo_nuevo)
{
	uint8_t i = 0;
	uint16_t tiempo_guardado = 0;

	if (segundos_tiempo_nuevo == EEPROM_SIN_RECORD)
	{
		return 0;
	}

	for (i = 0; i < EEPROM_TAMANO_RANKING; i++)
	{
		tiempo_guardado = eeprom_leer_tiempo(ranking, i);

		if (tiempo_guardado == EEPROM_SIN_RECORD || segundos_tiempo_nuevo < tiempo_guardado)
		{
			return i + 1;
		}
	}

	return 0;
}


uint8_t eeprom_agregar_tiempo_con_nombre_por_modo(uint8_t ranking, uint16_t segundos_tiempo_nuevo, const char *nombre_jugador)
{
	uint16_t tiempos[EEPROM_TAMANO_RANKING];
	char nombres[EEPROM_TAMANO_RANKING][EEPROM_LONGITUD_NOMBRE + 1];

	uint8_t i = 0;
	uint8_t j = 0;
	uint8_t posicion_insercion = 0;

	posicion_insercion = eeprom_obtener_posicion_insercion_por_modo(ranking, segundos_tiempo_nuevo);

	if (posicion_insercion == 0)
	{
		return 0;
	}

	posicion_insercion--;

	for (i = 0; i < EEPROM_TAMANO_RANKING; i++)
	{
		tiempos[i] = eeprom_leer_tiempo(ranking, i);
		eeprom_obtener_nombre_por_modo(ranking, i, nombres[i]);
	}

	for (i = EEPROM_TAMANO_RANKING - 1; i > posicion_insercion; i--)
	{
		tiempos[i] = tiempos[i - 1];

		for (j = 0; j < EEPROM_LONGITUD_NOMBRE; j++)
		{
			nombres[i][j] = nombres[i - 1][j];
		}

		nombres[i][EEPROM_LONGITUD_NOMBRE] = '\0';
	}

	tiempos[posicion_insercion] = segundos_tiempo_nuevo;

	for (j = 0; j < EEPROM_LONGITUD_NOMBRE; j++)
	{
		nombres[posicion_insercion][j] = nombre_jugador[j];

		if (nombres[posicion_insercion][j] == '\0')
		{
			nombres[posicion_insercion][j] = '-';
		}
	}

	nombres[posicion_insercion][EEPROM_LONGITUD_NOMBRE] = '\0';

	for (i = 0; i < EEPROM_TAMANO_RANKING; i++)
	{
		eeprom_guardar_tiempo(ranking, i, tiempos[i]);
		eeprom_guardar_nombre(ranking, i, nombres[i]);
	}

	return posicion_insercion + 1;
}

void eeprom_borrar_records(void)
{
	uint8_t i = 0;
	uint8_t ranking = 0;

	for (ranking = 0; ranking < EEPROM_CANTIDAD_RANKINGS; ranking++)
	{
		for (i = 0; i < EEPROM_TAMANO_RANKING; i++)
		{
			eeprom_guardar_tiempo(ranking, i, EEPROM_SIN_RECORD);
			eeprom_guardar_nombre(ranking, i, "-----");
		}
	}
}


uint8_t eeprom_hay_algun_record(void)
{
	return eeprom_hay_algun_record_por_modo(EEPROM_RANKING_EXPLORACION);
}

uint8_t eeprom_hay_record_en_posicion(uint8_t indice)
{
	return eeprom_hay_record_en_posicion_por_modo(EEPROM_RANKING_EXPLORACION, indice);
}

uint16_t eeprom_obtener_tiempo(uint8_t indice)
{
	return eeprom_obtener_tiempo_por_modo(EEPROM_RANKING_EXPLORACION, indice);
}

void eeprom_obtener_nombre(uint8_t indice, char *buffer_nombre)
{
	eeprom_obtener_nombre_por_modo(EEPROM_RANKING_EXPLORACION, indice, buffer_nombre);
}

uint8_t eeprom_obtener_posicion_insercion(uint16_t segundos_tiempo_nuevo)
{
	return eeprom_obtener_posicion_insercion_por_modo(EEPROM_RANKING_EXPLORACION, segundos_tiempo_nuevo);
}

uint8_t eeprom_agregar_tiempo_con_nombre(uint16_t segundos_tiempo_nuevo, const char *nombre_jugador)
{
	return eeprom_agregar_tiempo_con_nombre_por_modo(EEPROM_RANKING_EXPLORACION, segundos_tiempo_nuevo, nombre_jugador);
}

uint8_t eeprom_hay_record(void)
{
	return eeprom_hay_algun_record();
}

uint16_t eeprom_obtener_mejor_tiempo(void)
{
	return eeprom_obtener_tiempo(0);
}

uint8_t eeprom_actualizar_mejor_tiempo(uint16_t segundos_tiempo_nuevo)
{
	return eeprom_agregar_tiempo_con_nombre_por_modo(EEPROM_RANKING_EXPLORACION, segundos_tiempo_nuevo, "ANON-");
}

void eeprom_borrar_record(void)
{
	eeprom_borrar_records();
}
