#include "Levels.h"
#include <avr/pgmspace.h>
#include <stdint.h>

#define CARACTER_PARED '#'

#define NIVEL1_FILAS 8
#define NIVEL1_COLUMNAS 32

#define NIVEL2_FILAS 9
#define NIVEL2_COLUMNAS 32

#define NIVEL3_FILAS 10
#define NIVEL3_COLUMNAS 40


static const char mapa_nivel1[NIVEL1_FILAS][NIVEL1_COLUMNAS + 1] PROGMEM =
{
	"################################",
	"#               #X#         # ##",
	"######### ##### # # ##### # # ##",
	"#   #   #     # #   #   # #   ##",
	"# ### # # # ### ##### # # ### ##",
	"#     #   #  K        #  D#R  ##",
	"################################",
	"################################"
};


static const char mapa_nivel2[NIVEL2_FILAS][NIVEL2_COLUMNAS + 1] PROGMEM =
{
	"################################",
	"# #     #   #           #R    ##",
	"# ### #K# # ### # ##### ### # ##",
	"#   # #   #     #   #   #   # ##",
	"### # ######### # # #D### ### ##",
	"#   #   #     # # # #     #   ##",
	"# ##### # ### # ### ####### # ##",
	"#       #   #       #X        ##",
	"################################"
};


static const char mapa_nivel3[NIVEL3_FILAS][NIVEL3_COLUMNAS + 1] PROGMEM =
{
	"########################################",
	"#   #           #           #   #   #X##",
	"### ####### ### ### ##### # # # # # # ##",
	"#   #       # #   # #   # #   # D # # ##",
	"# ### # ##### ### ### #   ######### # ##",
	"# #   #   #       #   #   #R#       # ##",
	"# ### # ### ####### ### # # # ####### ##",
	"#     #       K     #     #           ##",
	"########################################",
	"########################################"
};

char niveles_obtener_celda(uint8_t nivel, uint8_t fila, uint8_t columna)
{
	if (nivel == 0)
	{
		if (fila >= NIVEL1_FILAS || columna >= NIVEL1_COLUMNAS)
		{
			return CARACTER_PARED;
		}

		return (char)pgm_read_byte(&mapa_nivel1[fila][columna]);
	}
	else if (nivel == 1)
	{
		if (fila >= NIVEL2_FILAS || columna >= NIVEL2_COLUMNAS)
		{
			return CARACTER_PARED;
		}

		return (char)pgm_read_byte(&mapa_nivel2[fila][columna]);
	}
	else
	{
		if (fila >= NIVEL3_FILAS || columna >= NIVEL3_COLUMNAS)
		{
			return CARACTER_PARED;
		}

		return (char)pgm_read_byte(&mapa_nivel3[fila][columna]);
	}
}

uint8_t niveles_obtener_filas(uint8_t nivel)
{
	if (nivel == 0)
	{
		return NIVEL1_FILAS;
	}
	else if (nivel == 1)
	{
		return NIVEL2_FILAS;
	}
	else
	{
		return NIVEL3_FILAS;
	}
}

uint8_t niveles_obtener_columnas(uint8_t nivel)
{
	if (nivel == 0)
	{
		return NIVEL1_COLUMNAS;
	}
	else if (nivel == 1)
	{
		return NIVEL2_COLUMNAS;
	}
	else
	{
		return NIVEL3_COLUMNAS;
	}
}
