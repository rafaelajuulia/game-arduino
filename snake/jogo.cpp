// ============================================================
//  jogo.cpp  -  Lógica do jogo e desenho na matriz de LED
// ============================================================
#include "jogo.h"
#include <LedControl.h>   // biblioteca do MAX7219

// ---------- Ligações da matriz de LED (iguais às do README) ----------
static const int PINO_DIN = 12;
static const int PINO_CS  = 11;
static const int PINO_CLK = 10;

// Objeto que conversa com o MAX7219. O último número (1) é a
// quantidade de módulos de matriz ligados em cadeia.
static LedControl lc = LedControl(PINO_DIN, PINO_CLK, PINO_CS, 1);

// ---------- Dados do jogo ----------
#define TAM_MAX 40   // limite do vetor "corpo" (evita estourar a memória)

// Cada segmento da cobra é um par {linha, coluna}, de 0 a 7.
// corpo[0] é o RABO e corpo[tamanho - 1] é a CABEÇA.
static int corpo[TAM_MAX][2];
static int tamanho;

// Direção atual como "passo": {+1,0} = desce, {-1,0} = sobe,
// {0,+1} = direita, {0,-1} = esquerda.
static int dirLinha, dirColuna;

// Direção usada no ÚLTIMO passo realmente executado. Serve para
// impedir que a cobra dê meia-volta (180°) dentro do mesmo passo,
// mesmo que o jogador aperte duas teclas rápido.
static int ultimaDirLinha, ultimaDirColuna;

// Posição da maçã
static int macaLinha, macaColuna;


// ------------------------------------------------------------
//  Funções internas (static = só existem dentro deste arquivo)
// ------------------------------------------------------------

// Sorteia uma posição para a maçã que NÃO esteja em cima da cobra.
static void sortearMaca() {
  bool livre;
  do {
    macaLinha  = random(0, 8);   // random(0, 8) devolve de 0 a 7
    macaColuna = random(0, 8);

    livre = true;
    for (int i = 0; i < tamanho; i++) {
      if (corpo[i][0] == macaLinha && corpo[i][1] == macaColuna) {
        livre = false;           // caiu na cobra: sorteia de novo
      }
    }
  } while (!livre);
}

// Empurra todos os segmentos uma posição para trás, descartando
// o rabo. Depois o segmento da frente é preenchido com a nova cabeça.
static void deslocarCorpo() {
  for (int i = 1; i < tamanho; i++) {
    corpo[i - 1][0] = corpo[i][0];
    corpo[i - 1][1] = corpo[i][1];
  }
}


// ------------------------------------------------------------
//  Funções públicas (declaradas em jogo.h)
// ------------------------------------------------------------

void jogoIniciarTela() {
  lc.shutdown(0, false);    // acorda o MAX7219 (ele liga em modo economia)
  lc.setIntensity(0, 8);    // brilho de 0 a 15
  lc.clearDisplay(0);       // apaga todos os LEDs
}

void jogoIniciar() {
  // Cobra inicial: 2 segmentos, cabeça em {1,5}, descendo.
  tamanho = 2;
  corpo[0][0] = 0;  corpo[0][1] = 5;   // rabo
  corpo[1][0] = 1;  corpo[1][1] = 5;   // cabeça

  dirLinha = 1;          dirColuna = 0;
  ultimaDirLinha = 1;    ultimaDirColuna = 0;

  sortearMaca();
}

void jogoMudarDirecao(char tecla) {
  // Só aceita a virada se NÃO for o sentido oposto ao último passo.
  if (tecla == 'W' && ultimaDirLinha != 1)   { dirLinha = -1; dirColuna = 0; }  // cima
  if (tecla == 'S' && ultimaDirLinha != -1)  { dirLinha = 1;  dirColuna = 0; }  // baixo
  if (tecla == 'A' && ultimaDirColuna != 1)  { dirLinha = 0;  dirColuna = -1; } // esquerda
  if (tecla == 'D' && ultimaDirColuna != -1) { dirLinha = 0;  dirColuna = 1; }  // direita
}

Resultado jogoAvancar() {
  // Guarda a direção que será usada neste passo (ver comentário acima).
  ultimaDirLinha  = dirLinha;
  ultimaDirColuna = dirColuna;

  // 1) Calcula onde a cabeça vai parar.
  int cabeca = tamanho - 1;
  int novaLinha  = corpo[cabeca][0] + dirLinha;
  int novaColuna = corpo[cabeca][1] + dirColuna;

  // 2) Bordas: sair por um lado e entrar pelo oposto.
  //    Somar 8 antes do % evita resultado negativo (-1 vira 7).
  novaLinha  = (novaLinha  + 8) % 8;
  novaColuna = (novaColuna + 8) % 8;

  // 3) Colisão: a nova cabeça caiu em cima de algum segmento?
  for (int i = 0; i < tamanho; i++) {
    if (corpo[i][0] == novaLinha && corpo[i][1] == novaColuna) {
      return BATEU;   // não altera nada; o snake.ino decide o que fazer
    }
  }

  // 4) Comeu a maçã?
  bool comeu = (novaLinha == macaLinha && novaColuna == macaColuna);

  // 5) Cresce (se comeu e ainda cabe no vetor) ou desloca o corpo.
  if (comeu && tamanho < TAM_MAX) {
    tamanho++;            // ganha um slot novo na frente
  } else {
    deslocarCorpo();      // mantém o tamanho: o rabo sai
  }

  // 6) Grava a nova cabeça na última posição do corpo.
  corpo[tamanho - 1][0] = novaLinha;
  corpo[tamanho - 1][1] = novaColuna;

  // 7) Se comeu, sorteia outra maçã (só agora, com o corpo já atualizado).
  if (comeu) {
    sortearMaca();
    return COMEU;
  }
  return MOVEU;
}

void jogoDesenhar() {
  // A matriz tem 8 linhas e cada linha é UM BYTE: cada bit é um LED.
  // Bit mais à esquerda (128) = coluna 0; (128 >> coluna) acende a coluna certa.
  byte quadro[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };

  for (int i = 0; i < tamanho; i++) {
    quadro[corpo[i][0]] |= (128 >> corpo[i][1]);
  }
  quadro[macaLinha] |= (128 >> macaColuna);

  for (int linha = 0; linha < 8; linha++) {
    lc.setRow(0, linha, quadro[linha]);
  }
}

int jogoTamanho() {
  return tamanho;
}