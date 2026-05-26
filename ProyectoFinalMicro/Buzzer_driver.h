#ifndef BUZZER_DRIVER_H_
#define BUZZER_DRIVER_H_

#include <stdint.h>

void buzzer_inicializar(void);
void buzzer_configurar_habilitado(uint8_t habilitado);
uint8_t buzzer_esta_habilitado(void);

void buzzer_iniciar_musica_menu(void);
void buzzer_iniciar_musica_modos(void);
void buzzer_iniciar_musica_victoria(void);
void buzzer_detener_musica_menu(void);

void buzzer_actualizar_10ms(void);

void buzzer_sonar_cursor(void);
void buzzer_sonar_seleccion(void);
void buzzer_sonar_movimiento(void);
void buzzer_sonar_llave(void);
void buzzer_sonar_puerta(void);
void buzzer_sonar_error(void);
void buzzer_sonar_alarma(void);
void buzzer_sonar_victoria(void);

#endif
