// ============================================================
//  JOGO DA COBRINHA - Arduino Uno + matriz de LED 8x8 (MAX7219)
//  Projeto de Sistemas Embarcados
//
//  Arquivos do projeto (todos na mesma pasta "snake"):
//    snake.ino     -> este arquivo: setup, loop e MÁQUINA DE ESTADOS (FSM)
//    jogo.h/.cpp   -> lógica do jogo e desenho na matriz de LED
//    hardware.h/.cpp -> LED por registradores e temperatura via ADC
//
//  COMO O CÓDIGO FUNCIONA (resumo para estudo):
//   - O loop() NUNCA trava. Não existe delay(): tudo é medido com millis().
//   - O jogo é uma FSM com 3 estados: JOGANDO, PAUSADO e GAME_OVER.
//   - O computador manda teclas pela serial (teclado.py): W A S D e P.
//   - Um botão em hardware (pino 2) gera uma INTERRUPÇÃO de pausa.
//   - A cada 1 s o Arduino envia uma linha de TELEMETRIA pela serial.
// ============================================================

#include "jogo.h"
#include "hardware.h"

// ---------------- Estados da FSM ----------------
// Um enum dá nomes legíveis aos estados (na prática são 0, 1 e 2).
enum Estado {
  JOGANDO,    // a cobra anda e responde às teclas
  PAUSADO,    // tudo congelado (LED de status aceso)
  GAME_OVER   // bateu: tela congelada por 1 s e depois reinicia
};

Estado estado = JOGANDO;   // estado atual (o jogo começa jogando)

// ---------------- Constantes de tempo (em milissegundos) ----------------
const unsigned long INTERVALO_PASSO_MS    = 333;   // 1 passo a cada 1/3 s (~3 casas/s)
const unsigned long TEMPO_GAME_OVER_MS    = 1000;  // duração do estado GAME_OVER
const unsigned long INTERVALO_AMOSTRA_MS  = 200;   // leitura do ADC (temperatura)
const unsigned long INTERVALO_TELEMETRIA_MS = 1000; // envio de telemetria na UART
const unsigned long DEBOUNCE_MS           = 250;   // tempo mínimo entre dois apertos do botão

// "Cronômetros": guardam o instante (millis) da última vez que algo aconteceu.
unsigned long ultimoPasso       = 0;
unsigned long entradaNoEstado   = 0;   // quando o estado atual começou
unsigned long ultimaAmostra     = 0;
unsigned long ultimaTelemetria  = 0;
unsigned long ultimoBotao       = 0;

// ---------------- Botão de pausa por INTERRUPÇÃO ----------------
// Ligação (opcional): um jumper do pino 2 ao GND funciona como botão.
// Encostar o jumper no GND leva o pino de HIGH para LOW (borda de descida).
const int PINO_BOTAO = 2;   // pino 2 = interrupção externa INT0 do Uno

// "volatile" avisa o compilador que esta variável pode mudar a qualquer
// momento fora do fluxo normal (dentro da ISR). Sem isso, o compilador
// poderia guardar o valor em um registrador e nunca perceber a mudança.
volatile bool botaoApertado = false;

// ISR (Interrupt Service Routine): roda NA HORA em que o pino cai para LOW,
// interrompendo o loop(). Deve ser curtíssima: só levanta uma bandeira.
// O trabalho de verdade é feito no loop().
void aoApertarBotao() {
  botaoApertado = true;
}


// ============================================================
//  Funções da FSM
// ============================================================

// Troca de estado e executa as AÇÕES DE ENTRADA do novo estado.
void mudarEstado(Estado novo) {
  estado = novo;
  entradaNoEstado = millis();       // reinicia o cronômetro do estado

  if (novo == JOGANDO) {
    ledStatusDesligar();            // jogando: LED apagado
    ultimoPasso = millis();         // evita um passo "atrasado" ao sair da pausa
  } else {
    ledStatusLigar();               // pausado ou game over: LED aceso
  }
}

// P e o botão fazem a mesma coisa: alternar entre JOGANDO e PAUSADO.
// Em GAME_OVER o pedido é ignorado.
void alternarPausa() {
  if (estado == JOGANDO) {
    mudarEstado(PAUSADO);
  } else if (estado == PAUSADO) {
    mudarEstado(JOGANDO);
  }
}

// Nome do estado em texto, usado na telemetria.
const char* nomeDoEstado() {
  switch (estado) {
    case JOGANDO:   return "JOGANDO";
    case PAUSADO:   return "PAUSADO";
    case GAME_OVER: return "GAME_OVER";
  }
  return "?";
}


// ============================================================
//  Entradas
// ============================================================

// Lê todos os bytes que chegaram do computador pela serial (UART).
// Retorna rápido se não houver nada (não bloqueia).
void lerSerial() {
  while (Serial.available() > 0) {
    char c = toupper(Serial.read());   // aceita maiúscula ou minúscula

    if (c == 'P') {
      alternarPausa();
    } else if (estado == JOGANDO) {
      jogoMudarDirecao(c);             // W, A, S, D (outras letras são ignoradas)
    }
  }
}

// Verifica se a ISR levantou a bandeira do botão e aplica o DEBOUNCE.
// Debounce: ao apertar um botão mecânico, o contato "quica" e gera vários
// pulsos em poucos ms. Ignoramos apertos que venham logo após o anterior.
void tratarBotao(unsigned long agora) {
  if (botaoApertado) {
    botaoApertado = false;                       // baixa a bandeira
    if (agora - ultimoBotao >= DEBOUNCE_MS) {    // passou tempo suficiente?
      ultimoBotao = agora;
      alternarPausa();
    }
  }
}


// ============================================================
//  Saída: telemetria pela UART
//  Exemplo de linha enviada:  t=12s estado=JOGANDO tamanho=5 adc=331.9 temp=6.3C
// ============================================================
void enviarTelemetria(unsigned long agora) {
  Serial.print(F("t="));       Serial.print(agora / 1000);
  Serial.print(F("s estado=")); Serial.print(nomeDoEstado());
  Serial.print(F(" tamanho=")); Serial.print(jogoTamanho());
  Serial.print(F(" adc="));     Serial.print(tempMediaBruta(), 1);     // leitura bruta (0-1023)
  Serial.print(F(" temp="));    Serial.print(tempMediaCelsius(), 1);  // 1 casa decimal
  Serial.println(F("C"));
}


// ============================================================
//  setup(): roda UMA vez quando o Arduino liga
// ============================================================
void setup() {
  Serial.begin(9600);

  // Semente do sorteio: ruído do pino A0 (desconectado) varia a cada boot.
  // Precisa vir ANTES de tempIniciar(), que mexe nos registradores do ADC.
  randomSeed(analogRead(A0));

  jogoIniciarTela();
  jogoIniciar();
  jogoDesenhar();

  ledStatusIniciar();    // LED por registrador
  tempIniciar();         // prepara o filtro de média móvel

  // INPUT_PULLUP: resistor interno mantém o pino em HIGH até o botão ligar ao GND.
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PINO_BOTAO), aoApertarBotao, FALLING);

  mudarEstado(JOGANDO);
}


// ============================================================
//  loop(): roda para sempre, o mais rápido possível
//  Estrutura: (1) lê entradas  (2) executa o estado atual
//             (3) tarefas periódicas que valem em qualquer estado
// ============================================================
void loop() {
  unsigned long agora = millis();   // "foto" do relógio neste ciclo

  // (1) Entradas
  lerSerial();
  tratarBotao(agora);

  // (2) FSM: o que fazer depende do estado atual
  switch (estado) {

    case JOGANDO: {
      if (agora - ultimoPasso >= INTERVALO_PASSO_MS) {   // já é hora de andar?
        ultimoPasso = agora;
        Resultado r = jogoAvancar();
        if (r == BATEU) {
          mudarEstado(GAME_OVER);   // transição JOGANDO -> GAME_OVER
        } else {
          jogoDesenhar();           // MOVEU ou COMEU: atualiza a tela
        }
      }
      break;
    }

    case PAUSADO:
      // Nada a fazer: o jogo fica congelado até alternarPausa() ser chamada.
      break;

    case GAME_OVER:
      // Espera 1 s SEM travar (no lugar do antigo delay(1000)).
      if (agora - entradaNoEstado >= TEMPO_GAME_OVER_MS) {
        jogoIniciar();              // novo jogo
        jogoDesenhar();
        mudarEstado(JOGANDO);       // transição GAME_OVER -> JOGANDO
      }
      break;
  }

  // (3) Tarefas periódicas (independem do estado)
  if (agora - ultimaAmostra >= INTERVALO_AMOSTRA_MS) {
    ultimaAmostra = agora;
    tempAtualizar();                // entra uma amostra na média móvel
  }

  if (agora - ultimaTelemetria >= INTERVALO_TELEMETRIA_MS) {
    ultimaTelemetria = agora;
    enviarTelemetria(agora);
  }
}