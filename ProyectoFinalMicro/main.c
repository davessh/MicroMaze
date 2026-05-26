#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include <stdint.h>

#include "LCD.h"
#include "EEPROM_driver.h"
#include "Buzzer_driver.h"
#include "Buttons_driver.h"
#include "GameTimer.h"
#include "Game.h"

#define CARACTER_CURSOR_MENU  ((char)6)


typedef enum
{
	ESTADO_MENU_PRINCIPAL = 0,
	ESTADO_SELECCION_MODO,
	ESTADO_REGLAS_MODO,
	ESTADO_JUEGO,
	ESTADO_PAUSA,
	ESTADO_NIVEL_COMPLETO,
	ESTADO_VICTORIA,
	ESTADO_DERROTA,
	ESTADO_RANKING,
	ESTADO_CONFIGURACION,
	ESTADO_CREDITOS,
	ESTADO_CONFIRMAR_BORRAR_RECORDS,
	ESTADO_CAPTURA_NOMBRE,
	ESTADO_DUELO_SIGUIENTE_JUGADOR,
	ESTADO_RESULTADO_DUELO
} EstadoPrograma;


typedef enum
{
	MODO_JUEGO_EXPLORACION = 0,
	MODO_JUEGO_DESAFIO,
	MODO_JUEGO_DUELO
} ModoJuego;


typedef enum
{
	PROPOSITO_NOMBRE_NINGUNO = 0,
	PROPOSITO_NOMBRE_RECORD,
	PROPOSITO_NOMBRE_DUELO_J1,
	PROPOSITO_NOMBRE_DUELO_J2
} PropositoNombre;

typedef enum
{
	MODO_NOMBRE_LETRAS = 0,
	MODO_NOMBRE_NUMEROS
} ModoCapturaNombre;

typedef enum
{
	MOTIVO_DERROTA_TIEMPO = 0,
	MOTIVO_DERROTA_PARED
} MotivoDerrota;


static EstadoPrograma estado_actual = ESTADO_MENU_PRINCIPAL;

static uint8_t opcion_menu = 0;
static uint8_t opcion_modo = 0;
static uint8_t opcion_configuracion = 0;
static uint8_t opcion_pausa = 0;
static uint8_t opcion_modo_ranking = EEPROM_RANKING_EXPLORACION;

static uint8_t buzzer_habilitado = 1;
static ModoJuego modo_juego_seleccionado = MODO_JUEGO_EXPLORACION;


static uint8_t nuevo_record = 0;

static ModoJuego modo_juego_actual = MODO_JUEGO_EXPLORACION;


static const uint16_t limites_segundos_desafio[3] =
{
	75,
	110,
	150
};

static uint16_t inicio_segundos_nivel_desafio = 0;
static uint16_t ultimo_aviso_desafio = 0xFFFF;
static uint16_t ultimo_valor_hud = 0xFFFF;

static MotivoDerrota motivo_derrota = MOTIVO_DERROTA_TIEMPO;

static const uint8_t segundos_objeto_azar = 10;
static uint8_t semilla_objeto_azar = 0xA7;


static uint16_t tiempo_record_pendiente = 0;
static uint8_t posicion_record_pendiente = 0;
static uint8_t ranking_record_pendiente = EEPROM_RANKING_EXPLORACION;

static PropositoNombre proposito_nombre = PROPOSITO_NOMBRE_NINGUNO;
static ModoCapturaNombre modo_captura_nombre = MODO_NOMBRE_LETRAS;

static char buffer_nombre[EEPROM_LONGITUD_NOMBRE + 1];
static uint8_t indice_nombre = 0;
static uint8_t letra_nombre = 0;
static uint8_t digito_nombre = 0;


static char nombre_jugador1_duelo[EEPROM_LONGITUD_NOMBRE + 1] = "J1---";
static char nombre_jugador2_duelo[EEPROM_LONGITUD_NOMBRE + 1] = "J2---";

static uint8_t jugador_actual_duelo = 1;
static uint16_t tiempo_jugador1_duelo = 0;
static uint16_t tiempo_jugador2_duelo = 0;
static uint8_t nivel_jugador1_duelo = 1;
static uint8_t nivel_jugador2_duelo = 1;
static uint8_t murio_jugador1_duelo = 0;
static uint8_t murio_jugador2_duelo = 0;


static void dibujar_menu_principal(void);
static void dibujar_seleccion_modo(void);
static void dibujar_reglas_modo(void);
static void dibujar_ranking(void);
static void dibujar_configuracion(void);
static void dibujar_creditos(void);
static void dibujar_confirmacion_borrar_records(void);
static void dibujar_pausa(void);
static void dibujar_nivel_completo(void);
static void dibujar_victoria(void);
static void dibujar_derrota(void);
static void dibujar_captura_nombre(void);
static void dibujar_siguiente_jugador_duelo(void);
static void dibujar_resultado_duelo(void);
static void mostrar_pantalla_inicial(void);

static void iniciar_juego_con_modo(ModoJuego modo);
static void iniciar_captura_nombres_duelo(void);
static void iniciar_jugador_duelo(uint8_t numero_jugador);

static void iniciar_captura_nombre(PropositoNombre proposito);
static void manejar_captura_nombre(EventoBoton evento);


static void pantalla_escribir_centrado(uint8_t fila, const char *texto)
{
	uint8_t longitud = 0;
	const char *puntero = texto;
	uint8_t columna = 0;

	while (*puntero != '\0')
	{
		longitud++;
		puntero++;
	}

	if (longitud < 20)
	{
		columna = (20 - longitud) / 2;
	}

	lcd_goto_xy(fila, columna);
	lcd_write_word(texto);
}

static void pantalla_escribir_uint16(uint16_t valor)
{
	char buffer[6];
	uint8_t i = 0;

	if (valor == 0)
	{
		lcd_write_character('0');
		return;
	}

	while (valor > 0 && i < 5)
	{
		buffer[i] = (valor % 10) + '0';
		valor /= 10;
		i++;
	}

	while (i > 0)
	{
		i--;
		lcd_write_character(buffer[i]);
	}
}

static void pantalla_escribir_dos_digitos(uint8_t valor)
{
	lcd_write_character((valor / 10) + '0');
	lcd_write_character((valor % 10) + '0');
}

static void pantalla_escribir_tiempo(uint16_t segundos_totales)
{
	uint8_t minutos = 0;
	uint8_t segundos = 0;

	minutos = segundos_totales / 60;
	segundos = segundos_totales % 60;

	if (minutos > 99)
	{
		minutos = 99;
		segundos = 59;
	}

	pantalla_escribir_dos_digitos(minutos);
	lcd_write_character(':');
	pantalla_escribir_dos_digitos(segundos);
}

static void pantalla_escribir_selector(uint8_t seleccionado)
{
	if (seleccionado)
	{
		lcd_write_character(CARACTER_CURSOR_MENU);
		lcd_write_character(' ');
	}
	else
	{
		lcd_write_word("  ");
	}
}

static void copiar_nombre_fijo(char *destino, const char *origen)
{
	uint8_t i = 0;

	for (i = 0; i < EEPROM_LONGITUD_NOMBRE; i++)
	{
		destino[i] = origen[i];

		if (destino[i] == '\0')
		{
			destino[i] = '-';
		}
	}

	destino[EEPROM_LONGITUD_NOMBRE] = '\0';
}

static uint8_t captura_nombre_es_duelo(void)
{
	return (proposito_nombre == PROPOSITO_NOMBRE_DUELO_J1 ||
	        proposito_nombre == PROPOSITO_NOMBRE_DUELO_J2);
}

static void captura_nombre_rellenar_restante(void)
{
	uint8_t i = 0;

	for (i = indice_nombre; i < EEPROM_LONGITUD_NOMBRE; i++)
	{
		buffer_nombre[i] = '-';
	}

	buffer_nombre[EEPROM_LONGITUD_NOMBRE] = '\0';
}

static void pantalla_escribir_nombre_corto(const char *nombre)
{
	uint8_t i = 0;
	uint8_t escribio = 0;

	while (i < EEPROM_LONGITUD_NOMBRE && nombre[i] != '\0' && nombre[i] != '-')
	{
		lcd_write_character(nombre[i]);
		escribio = 1;
		i++;
	}

	if (!escribio)
	{
		lcd_write_character('-');
	}
}

static uint8_t modo_juego_a_ranking(ModoJuego modo)
{
	if (modo == MODO_JUEGO_DESAFIO)
	{
		return EEPROM_RANKING_DESAFIO;
	}

	return EEPROM_RANKING_EXPLORACION;
}


static uint16_t desafio_obtener_limite_nivel_actual(void)
{
	uint8_t nivel = juego_obtener_nivel_actual();

	if (nivel >= 3)
	{
		nivel = 2;
	}

	return limites_segundos_desafio[nivel];
}

static uint16_t desafio_obtener_segundos_restantes(void)
{
	uint16_t ahora = temporizador_juego_obtener_segundos();
	uint16_t transcurrido_nivel = 0;
	uint16_t limite = desafio_obtener_limite_nivel_actual();

	if (ahora >= inicio_segundos_nivel_desafio)
	{
		transcurrido_nivel = ahora - inicio_segundos_nivel_desafio;
	}
	else
	{
		transcurrido_nivel = 0;
	}

	if (transcurrido_nivel >= limite)
	{
		return 0;
	}

	return limite - transcurrido_nivel;
}

static void marcar_hud_sucio(void)
{
	ultimo_valor_hud = 0xFFFF;
}

static uint8_t objeto_azar_obtener_bonus(void)
{
	uint8_t bit_retroalimentacion = 0;

	semilla_objeto_azar ^= (uint8_t)temporizador_juego_obtener_segundos();
	semilla_objeto_azar ^= (uint8_t)(juego_obtener_pasos() << 1);
	semilla_objeto_azar ^= (uint8_t)((juego_obtener_nivel_actual() + 1) << 3);
	semilla_objeto_azar ^= (uint8_t)(jugador_actual_duelo << 5);

	bit_retroalimentacion = (uint8_t)((semilla_objeto_azar ^
	                          (semilla_objeto_azar >> 2) ^
	                          (semilla_objeto_azar >> 3) ^
	                          (semilla_objeto_azar >> 4)) & 0x01);

	semilla_objeto_azar = (uint8_t)((semilla_objeto_azar >> 1) | (bit_retroalimentacion << 7));

	return (uint8_t)(semilla_objeto_azar & 0x01);
}

static int8_t aplicar_efecto_objeto_azar(void)
{
	if (objeto_azar_obtener_bonus())
	{
		temporizador_juego_restar_segundos(segundos_objeto_azar);
		buzzer_sonar_llave();
		marcar_hud_sucio();
		return 1;
	}
	else
	{
		temporizador_juego_sumar_segundos(segundos_objeto_azar);
		buzzer_sonar_error();
		marcar_hud_sucio();
		return -1;
	}
}

static uint8_t duelo_obtener_progreso_actual(uint8_t juego_completo)
{
	if (juego_completo)
	{
		return juego_obtener_total_niveles() + 1;
	}

	return juego_obtener_nivel_actual() + 1;
}

static void duelo_guardar_resultado_jugador_actual(uint8_t juego_completo, uint8_t murio)
{
	if (jugador_actual_duelo == 1)
	{
		tiempo_jugador1_duelo = temporizador_juego_obtener_segundos();
		nivel_jugador1_duelo = duelo_obtener_progreso_actual(juego_completo);
		murio_jugador1_duelo = murio ? 1 : 0;
	}
	else
	{
		tiempo_jugador2_duelo = temporizador_juego_obtener_segundos();
		nivel_jugador2_duelo = duelo_obtener_progreso_actual(juego_completo);
		murio_jugador2_duelo = murio ? 1 : 0;
	}
}

static int8_t duelo_obtener_ganador(void)
{
	if (nivel_jugador1_duelo > nivel_jugador2_duelo)
	{
		return 1;
	}

	if (nivel_jugador2_duelo > nivel_jugador1_duelo)
	{
		return 2;
	}

	if (murio_jugador1_duelo && murio_jugador2_duelo)
	{
		return 0;
	}

	if (tiempo_jugador1_duelo < tiempo_jugador2_duelo)
	{
		return 1;
	}

	if (tiempo_jugador2_duelo < tiempo_jugador1_duelo)
	{
		return 2;
	}

	return 0;
}

static uint8_t duelo_obtener_nivel_visible(uint8_t progreso)
{
	if (progreso > juego_obtener_total_niveles())
	{
		return juego_obtener_total_niveles();
	}

	return progreso;
}

static void dibujar_hud_tiempo_juego(uint8_t forzar)
{
	uint16_t valor = 0;

	if (estado_actual != ESTADO_JUEGO)
	{
		return;
	}

	if (modo_juego_actual == MODO_JUEGO_DESAFIO)
	{
		valor = desafio_obtener_segundos_restantes();
	}
	else
	{
		valor = temporizador_juego_obtener_segundos();
	}

	if (!forzar && valor == ultimo_valor_hud)
	{
		return;
	}


	lcd_goto_xy(0, 15);
	pantalla_escribir_tiempo(valor);

	ultimo_valor_hud = valor;
}

static uint8_t desafio_revisar_tiempo_agotado(void)
{
	uint16_t restante = 0;

	if (estado_actual != ESTADO_JUEGO)
	{
		return 0;
	}

	if (modo_juego_actual != MODO_JUEGO_DESAFIO)
	{
		return 0;
	}

	restante = desafio_obtener_segundos_restantes();

	if (restante == 0)
	{
		temporizador_juego_detener();
		buzzer_sonar_error();

		motivo_derrota = MOTIVO_DERROTA_TIEMPO;
		estado_actual = ESTADO_DERROTA;
		return 1;
	}

	if (restante <= 10 && restante != ultimo_aviso_desafio)
	{
		ultimo_aviso_desafio = restante;
		buzzer_sonar_error();
	}

	return 0;
}

static void esperar_con_buzzer(uint8_t cuentas_10ms)
{
	while (cuentas_10ms > 0)
	{
		buzzer_actualizar_10ms();
		_delay_ms(10);
		cuentas_10ms--;
	}
}

static void mostrar_pantalla_inicial(void)
{
	lcd_clear();

	pantalla_escribir_centrado(0, "MICROMAZE");
	pantalla_escribir_centrado(1, "PROYECTO FINAL");
	pantalla_escribir_centrado(2, "David y Jose");
	pantalla_escribir_centrado(3, "Iniciando...");

	esperar_con_buzzer(120);
}

static void restaurar_pantalla_juego(void)
{
	juego_dibujar_ventana();
	marcar_hud_sucio();
	dibujar_hud_tiempo_juego(1);
}

static void mostrar_intro_nivel(void)
{
	lcd_clear();
	pantalla_escribir_centrado(0, "NUEVO NIVEL");

	lcd_goto_xy(1, 0);
	lcd_write_word("Nivel ");
	pantalla_escribir_uint16(juego_obtener_nivel_actual() + 1);
	lcd_write_word("/");
	pantalla_escribir_uint16(juego_obtener_total_niveles());

	lcd_goto_xy(2, 0);
	if (modo_juego_actual == MODO_JUEGO_EXPLORACION)
	{
		lcd_write_word("Explora con calma");
	}
	else
	{
		lcd_write_word("No toques paredes");
	}

	esperar_con_buzzer(50);
	restaurar_pantalla_juego();
}


static void dibujar_menu_principal(void)
{
	lcd_clear();

	pantalla_escribir_centrado(0, "MICROMAZE");

	lcd_goto_xy(1, 0);
	pantalla_escribir_selector(opcion_menu == 0);
	lcd_write_word("Jugar");

	lcd_goto_xy(2, 0);
	pantalla_escribir_selector(opcion_menu == 1);
	lcd_write_word("Ranking");

	lcd_goto_xy(3, 0);
	pantalla_escribir_selector(opcion_menu == 2);
	lcd_write_word("Configuracion");
}

static void dibujar_seleccion_modo(void)
{
	lcd_clear();

	pantalla_escribir_centrado(0, "SELECCIONA MODO");

	lcd_goto_xy(1, 0);
	pantalla_escribir_selector(opcion_modo == 0);
	lcd_write_word("Exploracion");

	lcd_goto_xy(2, 0);
	pantalla_escribir_selector(opcion_modo == 1);
	lcd_write_word("Desafio");

	lcd_goto_xy(3, 0);
	pantalla_escribir_selector(opcion_modo == 2);
	lcd_write_word("Duelo");
}

static void dibujar_reglas_modo(void)
{
	lcd_clear();

	if (modo_juego_seleccionado == MODO_JUEGO_EXPLORACION)
	{
		pantalla_escribir_centrado(0, "EXPLORACION");
		lcd_goto_xy(1, 0);
		lcd_write_word("Busca K y abre D");
		lcd_goto_xy(2, 0);
		lcd_write_word("Pared solo bloquea");
	}
	else if (modo_juego_seleccionado == MODO_JUEGO_DESAFIO)
	{
		pantalla_escribir_centrado(0, "DESAFIO");
		lcd_goto_xy(1, 0);
		lcd_write_word("Pared = muerte");
		lcd_goto_xy(2, 0);
		lcd_write_word("R azar +/- 10s");
	}
	else
	{
		pantalla_escribir_centrado(0, "DUELO");
		lcd_goto_xy(1, 0);
		lcd_write_word("2 turnos pared M");
		lcd_goto_xy(2, 0);
		lcd_write_word("Gana nivel mayor");
	}

	lcd_goto_xy(3, 0);
	lcd_write_word("ENT inicia IZQ atras");
}

static void dibujar_ranking(void)
{
	uint8_t i = 0;
	uint16_t tiempo = 0;
	char nombre[EEPROM_LONGITUD_NOMBRE + 1];

	lcd_clear();

	if (opcion_modo_ranking == EEPROM_RANKING_DESAFIO)
	{
		pantalla_escribir_centrado(0, "RANK DES L/R");
	}
	else
	{
		pantalla_escribir_centrado(0, "RANK EXP L/R");
	}

	if (!eeprom_hay_algun_record_por_modo(opcion_modo_ranking))
	{
		lcd_goto_xy(1, 0);
		lcd_write_word("Sin datos aun");

		lcd_goto_xy(2, 0);
		lcd_write_word("IZQ/DER cambia");

		lcd_goto_xy(3, 0);
		lcd_write_word("ENT volver");
		return;
	}

	for (i = 0; i < EEPROM_TAMANO_RANKING; i++)
	{
		lcd_goto_xy(i + 1, 0);

		pantalla_escribir_uint16(i + 1);
		lcd_write_character(' ');

		if (eeprom_hay_record_en_posicion_por_modo(opcion_modo_ranking, i))
		{
			eeprom_obtener_nombre_por_modo(opcion_modo_ranking, i, nombre);
			tiempo = eeprom_obtener_tiempo_por_modo(opcion_modo_ranking, i);

			lcd_write_word(nombre);
			lcd_write_character(' ');
			pantalla_escribir_tiempo(tiempo);
		}
		else
		{
			lcd_write_word("----- --:--");
		}
	}
}

static void dibujar_opcion_configuracion(uint8_t fila_lcd, uint8_t opcion)
{
	lcd_goto_xy(fila_lcd, 0);

	if (opcion_configuracion == opcion)
	{
		pantalla_escribir_selector(1);
	}
	else
	{
		pantalla_escribir_selector(0);
	}

	if (opcion == 0)
	{
		lcd_write_word("Buzzer: ");

		if (buzzer_habilitado)
		{
			lcd_write_word("ON");
		}
		else
		{
			lcd_write_word("OFF");
		}
	}
	else if (opcion == 1)
	{
		lcd_write_word("Borrar records");
	}
	else if (opcion == 2)
	{
		lcd_write_word("Creditos");
	}
	else if (opcion == 3)
	{
		lcd_write_word("Volver");
	}
}

static void dibujar_configuracion(void)
{
	uint8_t opcion_inicio = 0;

	lcd_clear();

	pantalla_escribir_centrado(0, "CONFIGURACION");

	if (opcion_configuracion >= 3)
	{
		opcion_inicio = 1;
	}
	else
	{
		opcion_inicio = 0;
	}

	dibujar_opcion_configuracion(1, opcion_inicio);
	dibujar_opcion_configuracion(2, opcion_inicio + 1);
	dibujar_opcion_configuracion(3, opcion_inicio + 2);
}

static void dibujar_creditos(void)
{
	lcd_clear();

	pantalla_escribir_centrado(0, "CREDITOS");

	lcd_goto_xy(1, 0);
	lcd_write_word("David Escarcega");

	lcd_goto_xy(2, 0);
	lcd_write_word("Jose Rogelio");

	lcd_goto_xy(3, 0);
	lcd_write_word("ENT volver");
}

static void dibujar_confirmacion_borrar_records(void)
{
	lcd_clear();

	pantalla_escribir_centrado(0, "BORRAR RECORDS");

	lcd_goto_xy(1, 0);
	lcd_write_word("ENT confirma");

	lcd_goto_xy(2, 0);
	lcd_write_word("IZQ cancela");

	lcd_goto_xy(3, 0);
	lcd_write_word("No se puede desh.");
}

static void dibujar_pausa(void)
{
	uint16_t tiempo_actual = temporizador_juego_obtener_segundos();
	uint16_t restante = 0;

	lcd_clear();

	pantalla_escribir_centrado(0, "PAUSA");

	lcd_goto_xy(1, 0);
	pantalla_escribir_selector(opcion_pausa == 0);
	lcd_write_word("Continuar");

	lcd_goto_xy(2, 0);
	pantalla_escribir_selector(opcion_pausa == 1);
	lcd_write_word("Menu principal");

	lcd_goto_xy(3, 0);

	if (modo_juego_actual == MODO_JUEGO_DUELO && jugador_actual_duelo == 2)
	{
		lcd_write_word("J1:");
		pantalla_escribir_tiempo(tiempo_jugador1_duelo);
		lcd_write_word(" T:");
		pantalla_escribir_tiempo(tiempo_actual);
	}
	else
	{
		lcd_write_word("L:");
		pantalla_escribir_uint16(juego_obtener_nivel_actual() + 1);

		if (modo_juego_actual == MODO_JUEGO_DESAFIO)
		{
			restante = desafio_obtener_segundos_restantes();
			lcd_write_word(" R:");
			pantalla_escribir_tiempo(restante);
		}
		else
		{
			lcd_write_word(" T:");
			pantalla_escribir_tiempo(tiempo_actual);
		}

		lcd_write_word(" K:");
		if (juego_tiene_llave())
		{
			lcd_write_word("SI");
		}
		else
		{
			lcd_write_word("NO");
		}
	}
}

static void dibujar_nivel_completo(void)
{
	uint16_t tiempo_actual = temporizador_juego_obtener_segundos();

	lcd_clear();

	pantalla_escribir_centrado(0, "NIVEL COMPLETO");

	lcd_goto_xy(1, 0);
	lcd_write_word("Nivel: ");
	pantalla_escribir_uint16(juego_obtener_nivel_actual() + 1);
	lcd_write_word("/");
	pantalla_escribir_uint16(juego_obtener_total_niveles());

	lcd_goto_xy(2, 0);
	lcd_write_word("Tiempo: ");
	pantalla_escribir_tiempo(tiempo_actual);

	lcd_goto_xy(3, 0);
	lcd_write_word("ENT sig DER reinic");
}

static void dibujar_victoria(void)
{
	uint16_t tiempo_final = temporizador_juego_obtener_segundos();

	lcd_clear();

	if (modo_juego_actual == MODO_JUEGO_DESAFIO)
	{
		pantalla_escribir_centrado(0, "DESAFIO COMPLETO");
	}
	else
	{
		pantalla_escribir_centrado(0, "JUEGO COMPLETADO");
	}

	lcd_goto_xy(1, 0);
	lcd_write_word("Tiempo ");
	pantalla_escribir_tiempo(tiempo_final);

	lcd_goto_xy(2, 0);
	lcd_write_word("P:");
	pantalla_escribir_uint16(juego_obtener_pasos());
	lcd_write_word(" L:");
	pantalla_escribir_uint16(juego_obtener_total_niveles());
	lcd_write_word("/");
	pantalla_escribir_uint16(juego_obtener_total_niveles());

	lcd_goto_xy(3, 0);

	if (nuevo_record)
	{
		lcd_write_word("REC #");
		pantalla_escribir_uint16(nuevo_record);
		lcd_write_word(" ENT/DER");
	}
	else
	{
		lcd_write_word("ENT menu DER reinic");
	}
}

static void dibujar_derrota(void)
{
	lcd_clear();

	pantalla_escribir_centrado(0, "HAS PERDIDO!");

	lcd_goto_xy(1, 0);
	if (motivo_derrota == MOTIVO_DERROTA_PARED)
	{
		lcd_write_word("Tocaste una pared");
	}
	else
	{
		lcd_write_word("Se acabo tiempo");
	}

	lcd_goto_xy(2, 0);
	lcd_write_word("T:");
	pantalla_escribir_tiempo(temporizador_juego_obtener_segundos());
	lcd_write_word(" P:");
	pantalla_escribir_uint16(juego_obtener_pasos());

	lcd_goto_xy(3, 0);
	lcd_write_word("L:");
	pantalla_escribir_uint16(juego_obtener_nivel_actual() + 1);
	lcd_write_word("/");
	pantalla_escribir_uint16(juego_obtener_total_niveles());
	lcd_write_word(" ENT menu");
}

static void dibujar_siguiente_jugador_duelo(void)
{
	lcd_clear();

	pantalla_escribir_centrado(0, "TURNO JUGADOR 2");

	lcd_goto_xy(1, 0);
	pantalla_escribir_nombre_corto(nombre_jugador1_duelo);
	lcd_write_word(": ");
	pantalla_escribir_tiempo(tiempo_jugador1_duelo);
	lcd_write_word(" L");
	pantalla_escribir_uint16(duelo_obtener_nivel_visible(nivel_jugador1_duelo));
	if (murio_jugador1_duelo)
	{
		lcd_write_word(" M");
	}

	lcd_goto_xy(2, 0);
	pantalla_escribir_nombre_corto(nombre_jugador2_duelo);
	lcd_write_word(" continua");

	lcd_goto_xy(3, 0);
	lcd_write_word("ENT iniciar");
}

static void dibujar_resumen_jugador_duelo(uint8_t fila,
                                     const char *nombre,
                                     uint16_t tiempo,
                                     uint8_t nivel,
                                     uint8_t muerto)
{
	lcd_goto_xy(fila, 0);
	pantalla_escribir_nombre_corto(nombre);
	lcd_write_character(' ');
	pantalla_escribir_tiempo(tiempo);
	lcd_write_word(" L");
	pantalla_escribir_uint16(duelo_obtener_nivel_visible(nivel));

	if (muerto)
	{
		lcd_write_character('M');
	}
}

static void dibujar_resultado_duelo(void)
{
	int8_t ganador = 0;

	lcd_clear();

	ganador = duelo_obtener_ganador();

	if (ganador == 1)
	{
		pantalla_escribir_centrado(0, "GANA JUGADOR 1");
		lcd_goto_xy(3, 0);
		pantalla_escribir_nombre_corto(nombre_jugador1_duelo);
		lcd_write_word(" ENT");
	}
	else if (ganador == 2)
	{
		pantalla_escribir_centrado(0, "GANA JUGADOR 2");
		lcd_goto_xy(3, 0);
		pantalla_escribir_nombre_corto(nombre_jugador2_duelo);
		lcd_write_word(" ENT");
	}
	else if (murio_jugador1_duelo && murio_jugador2_duelo)
	{
		pantalla_escribir_centrado(0, "EMPATE NIVEL");
		lcd_goto_xy(3, 0);
		lcd_write_word("ENT volver");
	}
	else
	{
		pantalla_escribir_centrado(0, "EMPATE");
		lcd_goto_xy(3, 0);
		lcd_write_word("ENT volver");
	}

	dibujar_resumen_jugador_duelo(1, nombre_jugador1_duelo, tiempo_jugador1_duelo, nivel_jugador1_duelo, murio_jugador1_duelo);
	dibujar_resumen_jugador_duelo(2, nombre_jugador2_duelo, tiempo_jugador2_duelo, nivel_jugador2_duelo, murio_jugador2_duelo);
}


static char captura_nombre_obtener_caracter_actual(void)
{
	if (modo_captura_nombre == MODO_NOMBRE_LETRAS)
	{
		return (char)('A' + letra_nombre);
	}

	return (char)('0' + digito_nombre);
}

static void dibujar_captura_nombre(void)
{
	uint8_t i = 0;
	char vista_previa[EEPROM_LONGITUD_NOMBRE + 1];

	lcd_clear();

	if (proposito_nombre == PROPOSITO_NOMBRE_RECORD)
	{
		pantalla_escribir_centrado(0, "NOMBRE RECORD");
	}
	else if (proposito_nombre == PROPOSITO_NOMBRE_DUELO_J1)
	{
		pantalla_escribir_centrado(0, "NOMBRE JUGADOR 1");
	}
	else if (proposito_nombre == PROPOSITO_NOMBRE_DUELO_J2)
	{
		pantalla_escribir_centrado(0, "NOMBRE JUGADOR 2");
	}
	else
	{
		pantalla_escribir_centrado(0, "NOMBRE");
	}

	for (i = 0; i < EEPROM_LONGITUD_NOMBRE; i++)
	{
		vista_previa[i] = buffer_nombre[i];
	}

	if (indice_nombre < EEPROM_LONGITUD_NOMBRE)
	{
		vista_previa[indice_nombre] = captura_nombre_obtener_caracter_actual();
	}

	vista_previa[EEPROM_LONGITUD_NOMBRE] = '\0';

	lcd_goto_xy(1, 0);
	lcd_write_word("Nombre: ");
	lcd_write_word(vista_previa);

	lcd_goto_xy(2, 8 + indice_nombre);
	lcd_write_character('^');

	lcd_goto_xy(3, 0);
	if (captura_nombre_es_duelo() && indice_nombre > 0)
	{
		lcd_write_word("ENT sig DER terminar");
	}
	else if (modo_captura_nombre == MODO_NOMBRE_LETRAS)
	{
		lcd_write_word("AR/AB letra IZQ num");
	}
	else
	{
		lcd_write_word("AR/AB num IZQ let");
	}
}

static void iniciar_captura_nombre(PropositoNombre proposito)
{
	uint8_t i = 0;

	proposito_nombre = proposito;
	modo_captura_nombre = MODO_NOMBRE_LETRAS;
	indice_nombre = 0;
	letra_nombre = 0;
	digito_nombre = 0;

	for (i = 0; i < EEPROM_LONGITUD_NOMBRE; i++)
	{
		buffer_nombre[i] = '-';
	}

	buffer_nombre[EEPROM_LONGITUD_NOMBRE] = '\0';

	estado_actual = ESTADO_CAPTURA_NOMBRE;
	dibujar_captura_nombre();
}

static void terminar_captura_nombre(void)
{
	if (proposito_nombre == PROPOSITO_NOMBRE_RECORD)
	{
		nuevo_record = eeprom_agregar_tiempo_con_nombre_por_modo(ranking_record_pendiente,
		                                                       tiempo_record_pendiente,
		                                                       buffer_nombre);

		estado_actual = ESTADO_VICTORIA;
		buzzer_iniciar_musica_victoria();
		dibujar_victoria();
	}
	else if (proposito_nombre == PROPOSITO_NOMBRE_DUELO_J1)
	{
		copiar_nombre_fijo(nombre_jugador1_duelo, buffer_nombre);
		iniciar_captura_nombre(PROPOSITO_NOMBRE_DUELO_J2);
	}
	else if (proposito_nombre == PROPOSITO_NOMBRE_DUELO_J2)
	{
		copiar_nombre_fijo(nombre_jugador2_duelo, buffer_nombre);
		iniciar_jugador_duelo(1);
	}
	else
	{
		estado_actual = ESTADO_MENU_PRINCIPAL;
		dibujar_menu_principal();
		buzzer_iniciar_musica_menu();
	}
}

static void manejar_captura_nombre(EventoBoton evento)
{
	if (evento == BOTON_ARRIBA_EVENTO)
	{
		if (modo_captura_nombre == MODO_NOMBRE_LETRAS)
		{
			letra_nombre++;

			if (letra_nombre > 25)
			{
				letra_nombre = 0;
			}
		}
		else
		{
			digito_nombre++;

			if (digito_nombre > 9)
			{
				digito_nombre = 0;
			}
		}

		buzzer_sonar_cursor();
		dibujar_captura_nombre();
	}
	else if (evento == BOTON_ABAJO_EVENTO)
	{
		if (modo_captura_nombre == MODO_NOMBRE_LETRAS)
		{
			if (letra_nombre == 0)
			{
				letra_nombre = 25;
			}
			else
			{
				letra_nombre--;
			}
		}
		else
		{
			if (digito_nombre == 0)
			{
				digito_nombre = 9;
			}
			else
			{
				digito_nombre--;
			}
		}

		buzzer_sonar_cursor();
		dibujar_captura_nombre();
	}
	else if (evento == BOTON_DERECHA_EVENTO && captura_nombre_es_duelo() && indice_nombre > 0)
	{
		captura_nombre_rellenar_restante();
		buzzer_sonar_seleccion();
		terminar_captura_nombre();
	}
	else if (evento == BOTON_IZQUIERDA_EVENTO || evento == BOTON_DERECHA_EVENTO)
	{
		if (modo_captura_nombre == MODO_NOMBRE_LETRAS)
		{
			modo_captura_nombre = MODO_NOMBRE_NUMEROS;
		}
		else
		{
			modo_captura_nombre = MODO_NOMBRE_LETRAS;
		}

		buzzer_sonar_cursor();
		dibujar_captura_nombre();
	}
	else if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		buffer_nombre[indice_nombre] = captura_nombre_obtener_caracter_actual();

		if (indice_nombre < (EEPROM_LONGITUD_NOMBRE - 1))
		{
			indice_nombre++;

			letra_nombre = 0;
			digito_nombre = 0;
			modo_captura_nombre = MODO_NOMBRE_LETRAS;

			dibujar_captura_nombre();
		}
		else
		{
			buffer_nombre[EEPROM_LONGITUD_NOMBRE] = '\0';
			terminar_captura_nombre();
		}
	}
}


static void iniciar_juego_con_modo(ModoJuego modo)
{
	modo_juego_actual = modo;

	nuevo_record = 0;
	tiempo_record_pendiente = 0;
	posicion_record_pendiente = 0;
	ranking_record_pendiente = modo_juego_a_ranking(modo);

	ultimo_valor_hud = 0xFFFF;
	ultimo_aviso_desafio = 0xFFFF;
	motivo_derrota = MOTIVO_DERROTA_TIEMPO;

	juego_configurar_reglas_especiales(modo != MODO_JUEGO_EXPLORACION, modo != MODO_JUEGO_EXPLORACION);

	buzzer_detener_musica_menu();

	temporizador_juego_reiniciar();

	estado_actual = ESTADO_JUEGO;
	juego_iniciar_nuevo();
	inicio_segundos_nivel_desafio = temporizador_juego_obtener_segundos();

	mostrar_intro_nivel();

	temporizador_juego_reiniciar();
	temporizador_juego_iniciar();
	inicio_segundos_nivel_desafio = temporizador_juego_obtener_segundos();

	marcar_hud_sucio();
	dibujar_hud_tiempo_juego(1);
}

static void iniciar_captura_nombres_duelo(void)
{
	modo_juego_actual = MODO_JUEGO_DUELO;

	nuevo_record = 0;
	jugador_actual_duelo = 1;
	tiempo_jugador1_duelo = 0;
	tiempo_jugador2_duelo = 0;
	nivel_jugador1_duelo = 1;
	nivel_jugador2_duelo = 1;
	murio_jugador1_duelo = 0;
	murio_jugador2_duelo = 0;

	buzzer_detener_musica_menu();

	iniciar_captura_nombre(PROPOSITO_NOMBRE_DUELO_J1);
}

static void iniciar_jugador_duelo(uint8_t numero_jugador)
{
	modo_juego_actual = MODO_JUEGO_DUELO;
	jugador_actual_duelo = numero_jugador;

	nuevo_record = 0;
	ultimo_valor_hud = 0xFFFF;
	motivo_derrota = MOTIVO_DERROTA_TIEMPO;

	juego_configurar_reglas_especiales(1, 1);

	temporizador_juego_reiniciar();

	estado_actual = ESTADO_JUEGO;
	juego_iniciar_nuevo();

	mostrar_intro_nivel();

	temporizador_juego_reiniciar();
	temporizador_juego_iniciar();

	marcar_hud_sucio();
	dibujar_hud_tiempo_juego(1);
}

static void procesar_record_global_o_victoria(void)
{
	tiempo_record_pendiente = temporizador_juego_obtener_segundos();
	ranking_record_pendiente = modo_juego_a_ranking(modo_juego_actual);
	posicion_record_pendiente = eeprom_obtener_posicion_insercion_por_modo(ranking_record_pendiente,
	                                                                     tiempo_record_pendiente);

	buzzer_iniciar_musica_victoria();

	if (posicion_record_pendiente > 0)
	{
		iniciar_captura_nombre(PROPOSITO_NOMBRE_RECORD);
	}
	else
	{
		nuevo_record = 0;
		estado_actual = ESTADO_VICTORIA;
		dibujar_victoria();
	}
}


static void manejar_menu_principal(EventoBoton evento)
{
	if (evento == BOTON_ARRIBA_EVENTO)
	{
		if (opcion_menu == 0) opcion_menu = 2;
		else opcion_menu--;

		dibujar_menu_principal();
		buzzer_sonar_cursor();
	}
	else if (evento == BOTON_ABAJO_EVENTO)
	{
		opcion_menu++;

		if (opcion_menu > 2) opcion_menu = 0;

		dibujar_menu_principal();
		buzzer_sonar_cursor();
	}
	else if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		if (opcion_menu == 0)
		{
			estado_actual = ESTADO_SELECCION_MODO;
			opcion_modo = 0;
			buzzer_iniciar_musica_modos();
			dibujar_seleccion_modo();
		}
		else if (opcion_menu == 1)
		{
			estado_actual = ESTADO_RANKING;
			opcion_modo_ranking = EEPROM_RANKING_EXPLORACION;
			dibujar_ranking();
		}
		else if (opcion_menu == 2)
		{
			estado_actual = ESTADO_CONFIGURACION;
			opcion_configuracion = 0;
			dibujar_configuracion();
		}
	}
}

static void manejar_seleccion_modo(EventoBoton evento)
{
	if (evento == BOTON_ARRIBA_EVENTO)
	{
		if (opcion_modo == 0) opcion_modo = 2;
		else opcion_modo--;

		dibujar_seleccion_modo();
		buzzer_sonar_cursor();
	}
	else if (evento == BOTON_ABAJO_EVENTO)
	{
		opcion_modo++;

		if (opcion_modo > 2) opcion_modo = 0;

		dibujar_seleccion_modo();
		buzzer_sonar_cursor();
	}
	else if (evento == BOTON_IZQUIERDA_EVENTO)
	{
		buzzer_sonar_cursor();

		estado_actual = ESTADO_MENU_PRINCIPAL;
		buzzer_iniciar_musica_menu();
		dibujar_menu_principal();
	}
	else if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		if (opcion_modo == 0)
		{
			modo_juego_seleccionado = MODO_JUEGO_EXPLORACION;
		}
		else if (opcion_modo == 1)
		{
			modo_juego_seleccionado = MODO_JUEGO_DESAFIO;
		}
		else
		{
			modo_juego_seleccionado = MODO_JUEGO_DUELO;
		}

		estado_actual = ESTADO_REGLAS_MODO;
		dibujar_reglas_modo();
	}
}

static void manejar_reglas_modo(EventoBoton evento)
{
	if (evento == BOTON_IZQUIERDA_EVENTO)
	{
		buzzer_sonar_cursor();

		estado_actual = ESTADO_SELECCION_MODO;
		dibujar_seleccion_modo();
	}
	else if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		if (modo_juego_seleccionado == MODO_JUEGO_DUELO)
		{
			iniciar_captura_nombres_duelo();
		}
		else
		{
			iniciar_juego_con_modo(modo_juego_seleccionado);
		}
	}
}

static void manejar_juego(EventoBoton evento)
{
	ResultadoJuego resultado = RESULTADO_JUEGO_NADA;

	if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		temporizador_juego_detener();
		estado_actual = ESTADO_PAUSA;
		opcion_pausa = 0;
		dibujar_pausa();

		return;
	}

	resultado = juego_manejar_boton(evento);

	if (resultado == RESULTADO_JUEGO_MUERTE)
	{
		temporizador_juego_detener();
		motivo_derrota = MOTIVO_DERROTA_PARED;

		if (modo_juego_actual == MODO_JUEGO_DUELO)
		{
			duelo_guardar_resultado_jugador_actual(0, 1);

			if (jugador_actual_duelo == 1)
			{
				estado_actual = ESTADO_DUELO_SIGUIENTE_JUGADOR;
				dibujar_siguiente_jugador_duelo();
			}
			else
			{
				estado_actual = ESTADO_RESULTADO_DUELO;
				dibujar_resultado_duelo();
			}
		}
		else
		{
			estado_actual = ESTADO_DERROTA;
			dibujar_derrota();
		}
	}
	else if (resultado == RESULTADO_JUEGO_LLAVE)
	{
		dibujar_hud_tiempo_juego(1);
	}
	else if (resultado == RESULTADO_JUEGO_PUERTA)
	{
		dibujar_hud_tiempo_juego(1);
	}
	else if (resultado == RESULTADO_JUEGO_OBJETO_AZAR)
	{
		aplicar_efecto_objeto_azar();

		if (desafio_revisar_tiempo_agotado())
		{
			dibujar_derrota();
		}
		else
		{
			dibujar_hud_tiempo_juego(1);
		}
	}
	else if (resultado == RESULTADO_JUEGO_NIVEL_COMPLETO)
	{
		temporizador_juego_detener();
		estado_actual = ESTADO_NIVEL_COMPLETO;
		dibujar_nivel_completo();
	}
	else if (resultado == RESULTADO_JUEGO_COMPLETO)
	{
		temporizador_juego_detener();

		if (modo_juego_actual == MODO_JUEGO_DUELO)
		{
			duelo_guardar_resultado_jugador_actual(1, 0);

			if (jugador_actual_duelo == 1)
			{
				estado_actual = ESTADO_DUELO_SIGUIENTE_JUGADOR;
				dibujar_siguiente_jugador_duelo();
			}
			else
			{
				estado_actual = ESTADO_RESULTADO_DUELO;
				dibujar_resultado_duelo();
			}
		}
		else
		{


			procesar_record_global_o_victoria();
		}
	}
	else
	{
		dibujar_hud_tiempo_juego(1);
	}
}

static void manejar_pausa(EventoBoton evento)
{
	if (evento == BOTON_ARRIBA_EVENTO || evento == BOTON_ABAJO_EVENTO)
	{
		if (opcion_pausa == 0) opcion_pausa = 1;
		else opcion_pausa = 0;

		dibujar_pausa();
		buzzer_sonar_cursor();
	}
	else if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		if (opcion_pausa == 0)
		{
			estado_actual = ESTADO_JUEGO;
			temporizador_juego_iniciar();
			juego_dibujar_ventana();
			marcar_hud_sucio();
			dibujar_hud_tiempo_juego(1);
		}
		else
		{
			temporizador_juego_detener();

			estado_actual = ESTADO_MENU_PRINCIPAL;
			dibujar_menu_principal();
			buzzer_iniciar_musica_menu();
		}
	}
}

static void manejar_nivel_completo(EventoBoton evento)
{
	if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		estado_actual = ESTADO_JUEGO;
		juego_iniciar_siguiente_nivel();

		if (modo_juego_actual == MODO_JUEGO_DESAFIO)
		{
			inicio_segundos_nivel_desafio = temporizador_juego_obtener_segundos();
			ultimo_aviso_desafio = 0xFFFF;
		}

		mostrar_intro_nivel();

		temporizador_juego_iniciar();

		marcar_hud_sucio();
		dibujar_hud_tiempo_juego(1);
	}
	else if (evento == BOTON_DERECHA_EVENTO)
	{
		buzzer_sonar_seleccion();

		if (modo_juego_actual == MODO_JUEGO_DUELO)
		{
			iniciar_jugador_duelo(jugador_actual_duelo);
		}
		else
		{
			iniciar_juego_con_modo(modo_juego_actual);
		}
	}
}

static void manejar_victoria(EventoBoton evento)
{
	if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		estado_actual = ESTADO_MENU_PRINCIPAL;
		dibujar_menu_principal();
		buzzer_iniciar_musica_menu();
	}
	else if (evento == BOTON_DERECHA_EVENTO)
	{
		buzzer_sonar_seleccion();

		iniciar_juego_con_modo(modo_juego_actual);
	}
}

static void manejar_derrota(EventoBoton evento)
{
	if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		estado_actual = ESTADO_MENU_PRINCIPAL;
		dibujar_menu_principal();
		buzzer_iniciar_musica_menu();
	}
}

static void manejar_siguiente_jugador_duelo(EventoBoton evento)
{
	if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();
		iniciar_jugador_duelo(2);
	}
}

static void manejar_resultado_duelo(EventoBoton evento)
{
	if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		estado_actual = ESTADO_MENU_PRINCIPAL;
		dibujar_menu_principal();
		buzzer_iniciar_musica_menu();
	}
}

static void manejar_ranking(EventoBoton evento)
{
	if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		estado_actual = ESTADO_MENU_PRINCIPAL;
		dibujar_menu_principal();
		buzzer_iniciar_musica_menu();
	}
	else if (evento == BOTON_IZQUIERDA_EVENTO || evento == BOTON_DERECHA_EVENTO ||
	         evento == BOTON_ARRIBA_EVENTO || evento == BOTON_ABAJO_EVENTO)
	{
		if (opcion_modo_ranking == EEPROM_RANKING_EXPLORACION)
		{
			opcion_modo_ranking = EEPROM_RANKING_DESAFIO;
		}
		else
		{
			opcion_modo_ranking = EEPROM_RANKING_EXPLORACION;
		}

		buzzer_sonar_cursor();
		dibujar_ranking();
	}
}

static void manejar_configuracion(EventoBoton evento)
{
	if (evento == BOTON_ARRIBA_EVENTO)
	{
		if (opcion_configuracion == 0) opcion_configuracion = 3;
		else opcion_configuracion--;

		dibujar_configuracion();
		buzzer_sonar_cursor();
	}
	else if (evento == BOTON_ABAJO_EVENTO)
	{
		opcion_configuracion++;

		if (opcion_configuracion > 3) opcion_configuracion = 0;

		dibujar_configuracion();
		buzzer_sonar_cursor();
	}
	else if (evento == BOTON_ENTER_EVENTO)
	{
		if (opcion_configuracion == 0)
		{
			if (buzzer_habilitado) buzzer_habilitado = 0;
			else buzzer_habilitado = 1;

			buzzer_configurar_habilitado(buzzer_habilitado);

			if (buzzer_habilitado)
			{
				buzzer_iniciar_musica_menu();
				buzzer_sonar_seleccion();
			}

			dibujar_configuracion();
		}
		else if (opcion_configuracion == 1)
		{
			buzzer_sonar_seleccion();

			estado_actual = ESTADO_CONFIRMAR_BORRAR_RECORDS;
			dibujar_confirmacion_borrar_records();
		}
		else if (opcion_configuracion == 2)
		{
			buzzer_sonar_seleccion();

			estado_actual = ESTADO_CREDITOS;
			dibujar_creditos();
		}
		else if (opcion_configuracion == 3)
		{
			buzzer_sonar_seleccion();

			estado_actual = ESTADO_MENU_PRINCIPAL;
			dibujar_menu_principal();
			buzzer_iniciar_musica_menu();
		}
	}
}

static void manejar_creditos(EventoBoton evento)
{
	if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		estado_actual = ESTADO_CONFIGURACION;
		dibujar_configuracion();
	}
}

static void manejar_confirmacion_borrar_records(EventoBoton evento)
{
	if (evento == BOTON_ENTER_EVENTO)
	{
		buzzer_sonar_seleccion();

		eeprom_borrar_records();

		lcd_clear();
		pantalla_escribir_centrado(0, "BORRADOS");
		lcd_goto_xy(1, 0);
		lcd_write_word("Ranking limpio");
		lcd_goto_xy(3, 0);
		lcd_write_word("Volviendo...");

		_delay_ms(900);

		estado_actual = ESTADO_CONFIGURACION;
		dibujar_configuracion();
	}
	else if (evento == BOTON_IZQUIERDA_EVENTO)
	{
		buzzer_sonar_cursor();

		estado_actual = ESTADO_CONFIGURACION;
		dibujar_configuracion();
	}
}


int main(void)
{
	EventoBoton evento = BOTON_SIN_EVENTO;

	_delay_ms(500);

	lcd_init();
	juego_cargar_caracteres_personalizados();
	botones_inicializar();
	temporizador_juego_inicializar();
	eeprom_inicializar();
	buzzer_inicializar();

	buzzer_configurar_habilitado(buzzer_habilitado);

	mostrar_pantalla_inicial();

	sei();

	dibujar_menu_principal();
	buzzer_iniciar_musica_menu();

	while (1)
	{
		buzzer_actualizar_10ms();

		if (estado_actual == ESTADO_JUEGO)
		{
			juego_actualizar_animacion_meta_10ms();

			if (desafio_revisar_tiempo_agotado())
			{
				dibujar_derrota();
			}
			else
			{
				dibujar_hud_tiempo_juego(0);
			}
		}

		evento = botones_obtener_evento();

		if (evento != BOTON_SIN_EVENTO)
		{
			switch (estado_actual)
			{
				case ESTADO_MENU_PRINCIPAL:
					manejar_menu_principal(evento);
					break;

				case ESTADO_SELECCION_MODO:
					manejar_seleccion_modo(evento);
					break;

				case ESTADO_REGLAS_MODO:
					manejar_reglas_modo(evento);
					break;

				case ESTADO_JUEGO:
					manejar_juego(evento);
					break;

				case ESTADO_PAUSA:
					manejar_pausa(evento);
					break;

				case ESTADO_NIVEL_COMPLETO:
					manejar_nivel_completo(evento);
					break;

				case ESTADO_VICTORIA:
					manejar_victoria(evento);
					break;

				case ESTADO_DERROTA:
					manejar_derrota(evento);
					break;

				case ESTADO_RANKING:
					manejar_ranking(evento);
					break;

				case ESTADO_CONFIGURACION:
					manejar_configuracion(evento);
					break;

				case ESTADO_CREDITOS:
					manejar_creditos(evento);
					break;

				case ESTADO_CONFIRMAR_BORRAR_RECORDS:
					manejar_confirmacion_borrar_records(evento);
					break;

				case ESTADO_CAPTURA_NOMBRE:
					manejar_captura_nombre(evento);
					break;

				case ESTADO_DUELO_SIGUIENTE_JUGADOR:
					manejar_siguiente_jugador_duelo(evento);
					break;

				case ESTADO_RESULTADO_DUELO:
					manejar_resultado_duelo(evento);
					break;

				default:
					estado_actual = ESTADO_MENU_PRINCIPAL;
					dibujar_menu_principal();
					buzzer_iniciar_musica_menu();
					break;
			}
		}

		_delay_ms(10);
	}
}
