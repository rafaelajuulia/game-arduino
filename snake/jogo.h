// ============================================================
//  jogo.h  -  Interface do módulo "jogo da cobrinha"
//
//  Este módulo cuida de DUAS coisas:
//    1) a LÓGICA do jogo (cobra, maçã, colisão, bordas)
//    2) a TELA (matriz de LED 8x8 com MAX7219)
//
//  Ele NÃO sabe nada sobre estados (jogando/pausado), serial ou
//  botões. Isso fica no snake.ino. Separar assim deixa cada
//  arquivo com uma responsabilidade só (boa prática de modularização).
// ============================================================
#ifndef JOGO_H
#define JOGO_H

#include <Arduino.h>

// Resultado de um passo da cobra. É isso que o snake.ino usa
// para decidir se muda de estado (ex.: BATEU -> GAME_OVER).
enum Resultado {
  MOVEU,   // andou normalmente
  COMEU,   // andou e comeu a maçã (cresceu)
  BATEU    // bateu no próprio corpo
};

void jogoIniciarTela();               // liga e configura a matriz de LED
void jogoIniciar();                   // zera a cobra e sorteia a maçã
void jogoMudarDirecao(char tecla);    // recebe 'W', 'A', 'S' ou 'D'
Resultado jogoAvancar();              // anda UMA casa
void jogoDesenhar();                  // desenha cobra + maçã na matriz
int jogoTamanho();                    // tamanho atual (para a telemetria)

#endif