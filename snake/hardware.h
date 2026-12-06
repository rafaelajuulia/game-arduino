// ============================================================
//  hardware.h  -  Acesso direto ao hardware do ATmega328P
//
//  Este módulo reúne duas coisas que usam REGISTRADORES:
//    1) o LED da placa (pino 13), controlado por DDRB/PORTB
//    2) o sensor de temperatura INTERNO do chip, lido pelo
//       conversor A/D (ADC) com filtro de média móvel
//
//  Vale para Arduino Uno/Nano (ATmega328P).
// ============================================================
#ifndef HARDWARE_H
#define HARDWARE_H

#include <Arduino.h>

// ----- LED de status (LED "L" da placa, pino 13 = bit 5 da PORTB) -----
void ledStatusIniciar();
void ledStatusLigar();
void ledStatusDesligar();

// ----- Temperatura interna (ADC + média móvel) -----
void tempIniciar();            // liga a referência do ADC (filtro enche na 1ª atualização)
void tempAtualizar();          // lê o ADC e atualiza a média (chamar a cada ~200 ms)
float tempMediaBruta();        // média filtrada, em contagens do ADC (0 a 1023)
float tempMediaCelsius();      // média filtrada, em °C (aproximada, sem calibração)

#endif