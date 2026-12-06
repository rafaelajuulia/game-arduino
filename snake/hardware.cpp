// ============================================================
//  hardware.cpp  -  LED por registradores e temperatura via ADC
// ============================================================
#include "hardware.h"

// ============================================================
//  PARTE 1: LED DE STATUS POR REGISTRADORES
//
//  No ATmega328P os pinos digitais 8 a 13 pertencem à "porta B".
//  Três registradores controlam essa porta:
//    DDRB  = direção:  bit 1 -> saída, bit 0 -> entrada
//    PORTB = saída:    bit 1 -> nível alto (5V), bit 0 -> baixo (0V)
//    PINB  = entrada:  lê o nível atual dos pinos
//
//  O pino 13 do Arduino é o bit 5 da porta B (PB5).
//  Usamos operações de bit em vez de pinMode/digitalWrite:
//    |=  (OU)       liga um bit sem mexer nos outros
//    &= ~ (E + NÃO) desliga um bit sem mexer nos outros
//    (1 << 5)       cria um número com só o bit 5 ligado (00100000)
// ============================================================

void ledStatusIniciar() {
  DDRB |= (1 << DDB5);       // PB5 como SAÍDA   (equivale a pinMode(13, OUTPUT))
  PORTB &= ~(1 << PORTB5);   // começa apagado
}

void ledStatusLigar() {
  PORTB |= (1 << PORTB5);    // nível alto   (equivale a digitalWrite(13, HIGH))
}

void ledStatusDesligar() {
  PORTB &= ~(1 << PORTB5);   // nível baixo  (equivale a digitalWrite(13, LOW))
}


// ============================================================
//  PARTE 2: TEMPERATURA INTERNA VIA ADC (10 bits) + MÉDIA MÓVEL
//
//  O ATmega328P tem um sensor de temperatura dentro do próprio chip,
//  ligado ao canal 8 do conversor A/D. O ADC converte a tensão
//  do sensor em um número de 0 a 1023 (10 bits).
//
//  ATENÇÃO: o sensor NÃO é calibrado de fábrica. Cada chip tem um
//  deslocamento (offset) diferente, então o valor em °C pode sair
//  muito errado. Serve para demonstrar a leitura analógica e o filtro,
//  não para medir temperatura com precisão.
//
//  COMO CALIBRAR (opcional, 1 ponto):
//    1) deixe o Arduino ligado alguns minutos e anote o "adc=" da telemetria
//    2) meça a temperatura ambiente real (termômetro ou previsão do tempo)
//    3) OFFSET_ADC = adc_anotado - ADC_POR_GRAU * temperatura_real
// ============================================================

// Constantes da conversão ADC -> °C. Esta fórmula é a mais usada em
// exemplos da comunidade Arduino (não é um valor garantido pelo fabricante).
static const float OFFSET_ADC   = 324.31;  // leitura do ADC que corresponde a 0 °C
static const float ADC_POR_GRAU = 1.22;    // quanto o ADC varia por 1 °C

#define N_AMOSTRAS 8              // tamanho da janela da média móvel

static int amostras[N_AMOSTRAS];  // últimas leituras (buffer circular)
static int proxima = 0;           // posição que será sobrescrita agora
static long soma = 0;             // soma das amostras do buffer
static bool filtroPronto = false; // false até a 1ª leitura confiável entrar

// Faz UMA leitura do ADC no canal 8 (sensor de temperatura).
static int lerAdcTemperatura() {
  // ADMUX escolhe a referência e o canal do ADC:
  //   REFS1|REFS0 = referência interna de 1,1 V (exigida por esse sensor)
  //   MUX3        = canal 8 (sensor de temperatura interno)
  ADMUX = (1 << REFS1) | (1 << REFS0) | (1 << MUX3);

  // Escrever 1 em ADSC inicia a conversão; o hardware zera o bit ao terminar.
  // A 1ª conversão após trocar a referência pode sair imprecisa, então
  // fazemos duas e usamos só a segunda. Cada uma leva ~100 microssegundos.
  for (int i = 0; i < 2; i++) {
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) { }   // espera terminar
  }
  return ADC;                          // registrador com o resultado (0 a 1023)
}

void tempIniciar() {
  // A referência interna de 1,1 V precisa de um tempo para estabilizar
  // depois de ligada. Por isso a 1ª leitura NÃO é confiável: fazemos uma
  // leitura só para ligar a referência e a jogamos fora. O buffer é
  // preenchido na 1ª chamada de tempAtualizar(), ~200 ms depois.
  lerAdcTemperatura();
  filtroPronto = false;
}

void tempAtualizar() {
  int nova = lerAdcTemperatura();

  if (!filtroPronto) {
    // 1ª leitura confiável: enche o buffer inteiro com ela, para a média
    // já começar correta em vez de partir de zero.
    for (int i = 0; i < N_AMOSTRAS; i++) {
      amostras[i] = nova;
    }
    soma = (long)nova * N_AMOSTRAS;
    proxima = 0;
    filtroPronto = true;
    return;
  }

  // Média móvel: tira a amostra mais antiga da soma, põe a nova no lugar.
  soma -= amostras[proxima];
  amostras[proxima] = nova;
  soma += nova;
  proxima = (proxima + 1) % N_AMOSTRAS;   // volta ao início ao chegar no fim
}

float tempMediaBruta() {
  return (float)soma / N_AMOSTRAS;        // média em "contagens" do ADC (0 a 1023)
}

float tempMediaCelsius() {
  return (tempMediaBruta() - OFFSET_ADC) / ADC_POR_GRAU;
}