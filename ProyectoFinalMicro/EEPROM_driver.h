#ifndef MEMORIA_EEPROM_H_
#define MEMORIA_EEPROM_H_

#include <stdint.h>

#define EEPROM_SIN_RECORD     0xFFFF
#define EEPROM_TAMANO_RANKING  3
#define EEPROM_LONGITUD_NOMBRE   5
#define EEPROM_RANKING_EXPLORACION  0
#define EEPROM_RANKING_DESAFIO      1
#define EEPROM_CANTIDAD_RANKINGS        2

void eeprom_inicializar(void);

uint8_t eeprom_hay_algun_record(void);
uint8_t eeprom_hay_record_en_posicion(uint8_t indice);

uint16_t eeprom_obtener_tiempo(uint8_t indice);
void eeprom_obtener_nombre(uint8_t indice, char *buffer_nombre);

uint8_t eeprom_obtener_posicion_insercion(uint16_t segundos_tiempo_nuevo);
uint8_t eeprom_agregar_tiempo_con_nombre(uint16_t segundos_tiempo_nuevo, const char *nombre_jugador);

uint8_t eeprom_hay_algun_record_por_modo(uint8_t ranking);
uint8_t eeprom_hay_record_en_posicion_por_modo(uint8_t ranking, uint8_t indice);
uint16_t eeprom_obtener_tiempo_por_modo(uint8_t ranking, uint8_t indice);
void eeprom_obtener_nombre_por_modo(uint8_t ranking, uint8_t indice, char *buffer_nombre);
uint8_t eeprom_obtener_posicion_insercion_por_modo(uint8_t ranking, uint16_t segundos_tiempo_nuevo);
uint8_t eeprom_agregar_tiempo_con_nombre_por_modo(uint8_t ranking, uint16_t segundos_tiempo_nuevo, const char *nombre_jugador);

void eeprom_borrar_records(void);


uint8_t eeprom_hay_record(void);
uint16_t eeprom_obtener_mejor_tiempo(void);
uint8_t eeprom_actualizar_mejor_tiempo(uint16_t segundos_tiempo_nuevo);
void eeprom_borrar_record(void);

#endif
