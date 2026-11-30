#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <time.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

// Limite maximo do tabuleiro (6x6) e codigos das 4 direcoes
#define MAX 6
#define CIMA 0
#define BAIXO 1
#define ESQUERDA 2
#define DIREITA 3

// Deslocamento de linha (DR) e coluna (DC) para cada direcao
const int DR[4] = {-1, 1, 0, 0};
const int DC[4] = {0, 0, -1, 1};

// Direcao oposta e nome legivel de cada movimento
const int OPOSTA[4] = {BAIXO, CIMA, DIREITA, ESQUERDA};
const char *NOME_DIR[4] = {"Cima", "Baixo", "Esquerda", "Direita"};

// Guarda o estado logico do jogo: tamanho N, posicao do vazio (0) e matriz de IDs
typedef struct {
    int n, lv, cv;
    int pecas[MAX][MAX];
} Tabuleiro;

// Guarda os pixels da imagem original e o tamanho de cada recorte
typedef struct {
    unsigned char *dados;
    int larg_orig, alt_orig, larg_bloco, alt_bloco;
} Imagem;

// Le e valida o tamanho N do tabuleiro (entre 2 e 6)
int ler_n() {
    int n;
    while (1) {
        printf("Qual o tamanho do tabuleiro (2 a 6)? ");
        if (scanf("%d", &n) == 1 && n >= 2 && n <= 6) return n;
        printf("Entrada invalida! Digite um numero entre 2 e 6.\n");
        while (getchar() != '\n');
    }
}

// Monta o tabuleiro ordenado de 1 a N²-1 e coloca o 0 no canto final
void iniciar_tabuleiro(Tabuleiro *t, int n) {
    t->n = n;
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            t->pecas[i][j] = (i == n - 1 && j == n - 1) ? 0 : (i * n + j + 1);
    t->lv = t->cv = n - 1;
}

// Verifica se todas as pecas ja voltaram para a ordem original
bool esta_resolvido(Tabuleiro *t) {
    for (int i = 0; i < t->n; i++)
        for (int j = 0; j < t->n; j++) {
            int esperado = (i == t->n - 1 && j == t->n - 1) ? 0 : (i * t->n + j + 1);
            if (t->pecas[i][j] != esperado) return false;
        }
    return true;
}

// Desliza o espaco vazio (0) uma casa na direcao pedida, se valido
bool mover(Tabuleiro *t, int dir) {
    int nl = t->lv + DR[dir], nc = t->cv + DC[dir];
    if (nl < 0 || nl >= t->n || nc < 0 || nc >= t->n) return false;

    t->pecas[t->lv][t->cv] = t->pecas[nl][nc];
    t->pecas[nl][nc] = 0;
    t->lv = nl;
    t->cv = nc;
    return true;
}

// Embaralha o tabuleiro fazendo 'qtd' jogadas validas sem ir e voltar
void embaralhar(Tabuleiro *t, int qtd) {
    int ultima = -1, feitos = 0;
    while (feitos < qtd) {
        int dir = rand() % 4;
        if (ultima != -1 && dir == OPOSTA[ultima]) continue;
        if (mover(t, dir)) { ultima = dir; feitos++; }
    }
    if (esta_resolvido(t)) mover(t, CIMA);
}

// Exibe a matriz numerica atual do tabuleiro no terminal
void imprimir(Tabuleiro *t) {
    printf("\n");
    for (int i = 0; i < t->n; i++) {
        for (int j = 0; j < t->n; j++) printf("%3d ", t->pecas[i][j]);
        printf("\n");
    }
}

// Carrega a foto em RGB e calcula o tamanho de cada bloco por divisao inteira
bool carregar_imagem(Imagem *img, const char *caminho, int n) {
    int canais;
    img->dados = stbi_load(caminho, &img->larg_orig, &img->alt_orig, &canais, 3);
    if (!img->dados) return false;
    img->larg_bloco = img->larg_orig / n;
    img->alt_bloco  = img->alt_orig / n;
    if (img->larg_bloco <= 0 || img->alt_bloco <= 0) {
        stbi_image_free(img->dados);
        return false;
    }
    return true;
}

// Monta a imagem do estado atual do tabuleiro e salva como passo_XXX.png
void salvar_passo(Tabuleiro *t, Imagem *img, int passo) {
    int n = t->n, larg = img->larg_bloco * n, alt = img->alt_bloco * n;
    unsigned char *saida = (unsigned char *) malloc(larg * alt * 3);
    if (!saida) return;
    memset(saida, 255, larg * alt * 3);

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            int id = t->pecas[i][j];
            if (id == 0) continue;
            int oi = (id - 1) / n, oj = (id - 1) % n;
            for (int y = 0; y < img->alt_bloco; y++) {
                int orig = ((oi * img->alt_bloco + y) * img->larg_orig + oj * img->larg_bloco) * 3;
                int dest = ((i  * img->alt_bloco + y) * larg           + j  * img->larg_bloco) * 3;
                memcpy(&saida[dest], &img->dados[orig], img->larg_bloco * 3);
            }
        }
    }
    char nome[64];
    sprintf(nome, "passo_%03d.png", passo);
    stbi_write_png(nome, larg, alt, 3, saida, larg * 3);
    free(saida);
}

// ==================== RESOLVEDOR CAMADA POR CAMADA ====================

// Executa um movimento na resolucao, imprime no terminal e salva a imagem
void passo_mover(Tabuleiro *t, Imagem *img, int dir, int *passo) {
    if (mover(t, dir)) {
        (*passo)++;
        printf("Passo %03d: Vazio -> %s (passo_%03d.png)\n", *passo, NOME_DIR[dir], *passo);
        salvar_passo(t, img, *passo);
    }
}

// Executa uma sequencia fixa de movimentos (C, B, E, D) para manobras de canto
void executar_seq(Tabuleiro *t, Imagem *img, const char *seq, int *passo) {
    for (int i = 0; seq[i]; i++) {
        int dir = (seq[i] == 'C') ? CIMA : (seq[i] == 'B') ? BAIXO : (seq[i] == 'E') ? ESQUERDA : DIREITA;
        passo_mover(t, img, dir, passo);
    }
}

// Usa Busca em Largura (BFS) para achar o menor caminho desviando das pecas fixas
int buscar_caminho(int n, int sr, int sc, int dr, int dc, bool fixo[MAX][MAX], int dirs[]) {
    if (sr == dr && sc == dc) return 0;
    bool vis[MAX][MAX] = {false};
    int pr[MAX][MAX], pc[MAX][MAX], pd[MAX][MAX];
    int fr[MAX * MAX], fc[MAX * MAX], ini = 0, fim = 0;

    fr[fim] = sr; fc[fim++] = sc;
    vis[sr][sc] = true;

    while (ini < fim) {
        int r = fr[ini], c = fc[ini++];
        if (r == dr && c == dc) break;
        for (int d = 0; d < 4; d++) {
            int nr = r + DR[d], nc = c + DC[d];
            if (nr >= 0 && nr < n && nc >= 0 && nc < n && !vis[nr][nc] && !fixo[nr][nc]) {
                vis[nr][nc] = true;
                pr[nr][nc] = r; pc[nr][nc] = c; pd[nr][nc] = d;
                fr[fim] = nr; fc[fim++] = nc;
            }
        }
    }

    int temp[MAX * MAX], tam = 0, r = dr, c = dc;
    while (r != sr || c != sc) {
        temp[tam++] = pd[r][c];
        int tr = pr[r][c], tc = pc[r][c];
        r = tr; c = tc;
    }
    for (int i = 0; i < tam; i++) dirs[i] = temp[tam - 1 - i];
    return tam;
}

// Guia o espaco vazio (0) ate a casa (dr, dc) sem mexer nas pecas travadas
void mover_vazio(Tabuleiro *t, Imagem *img, int dr, int dc, bool fixo[MAX][MAX], int *passo) {
    int dirs[MAX * MAX];
    int tam = buscar_caminho(t->n, t->lv, t->cv, dr, dc, fixo, dirs);
    for (int i = 0; i < tam; i++) passo_mover(t, img, dirs[i], passo);
}

// Leva a peca 'id' ate o destino (dr, dc) posicionando o vazio a frente dela
void mover_peca(Tabuleiro *t, Imagem *img, int id, int dr, int dc, bool fixo[MAX][MAX], int *passo) {
    int pr = 0, pc = 0;
    for (int i = 0; i < t->n; i++)
        for (int j = 0; j < t->n; j++)
            if (t->pecas[i][j] == id) { pr = i; pc = j; }

    int dirs[MAX * MAX];
    int tam = buscar_caminho(t->n, pr, pc, dr, dc, fixo, dirs);
    for (int i = 0; i < tam; i++) {
        int nr = pr + DR[dirs[i]], nc = pc + DC[dirs[i]];
        fixo[pr][pc] = true;
        mover_vazio(t, img, nr, nc, fixo, passo);
        fixo[pr][pc] = false;
        passo_mover(t, img, OPOSTA[dirs[i]], passo);
        pr = nr; pc = nc;
    }
}

// Resolve o tabuleiro inteiro linha por linha e coluna por coluna ate fechar o 2x2 final
int resolver(Tabuleiro *t, Imagem *img) {
    int n = t->n, passo = 0;
    bool fixo[MAX][MAX] = {false};

    for (int k = 0; k < n - 2; k++) {
        // 1. Resolve a linha k e encaixa as duas ultimas pecas da borda direita
        for (int j = k; j < n - 2; j++) {
            mover_peca(t, img, k * n + j + 1, k, j, fixo, &passo);
            fixo[k][j] = true;
        }
        int idA = k * n + n - 1, idB = k * n + n;
        if (t->pecas[k][n - 2] != idA || t->pecas[k][n - 1] != idB) {
            mover_peca(t, img, idA, k, n - 1, fixo, &passo);
            if (t->lv == k && t->cv == n - 2) passo_mover(t, img, BAIXO, &passo);
            if (t->pecas[k][n - 2] == idB) {
                fixo[k][n - 2] = fixo[k][n - 1] = true;
                mover_vazio(t, img, k + 1, n - 2, fixo, &passo);
                fixo[k][n - 2] = fixo[k][n - 1] = false;
                executar_seq(t, img, "CDBBEC", &passo);
                fixo[k][n - 2] = true;
                mover_vazio(t, img, k, n - 1, fixo, &passo);
                fixo[k][n - 2] = false;
                executar_seq(t, img, "EB", &passo);
            }
            fixo[k][n - 1] = fixo[k][n - 2] = true;
            mover_peca(t, img, idB, k + 1, n - 1, fixo, &passo);
            fixo[k][n - 2] = false; fixo[k + 1][n - 1] = true;
            mover_vazio(t, img, k, n - 2, fixo, &passo);
            fixo[k][n - 1] = fixo[k + 1][n - 1] = false;
            executar_seq(t, img, "DB", &passo);
        }
        fixo[k][n - 2] = fixo[k][n - 1] = true;

        // 2. Resolve a coluna k e encaixa as duas ultimas pecas da borda inferior
        for (int i = k + 1; i < n - 2; i++) {
            mover_peca(t, img, i * n + k + 1, i, k, fixo, &passo);
            fixo[i][k] = true;
        }
        int idC = (n - 2) * n + k + 1, idD = (n - 1) * n + k + 1;
        if (t->pecas[n - 2][k] != idC || t->pecas[n - 1][k] != idD) {
            mover_peca(t, img, idC, n - 1, k, fixo, &passo);
            if (t->lv == n - 2 && t->cv == k) passo_mover(t, img, DIREITA, &passo);
            if (t->pecas[n - 2][k] == idD) {
                fixo[n - 2][k] = fixo[n - 1][k] = true;
                mover_vazio(t, img, n - 2, k + 1, fixo, &passo);
                fixo[n - 2][k] = fixo[n - 1][k] = false;
                executar_seq(t, img, "EBDDCE", &passo);
                fixo[n - 2][k] = true;
                mover_vazio(t, img, n - 1, k, fixo, &passo);
                fixo[n - 2][k] = false;
                executar_seq(t, img, "CD", &passo);
            }
            fixo[n - 1][k] = fixo[n - 2][k] = true;
            mover_peca(t, img, idD, n - 1, k + 1, fixo, &passo);
            fixo[n - 2][k] = false; fixo[n - 1][k + 1] = true;
            mover_vazio(t, img, n - 2, k, fixo, &passo);
            fixo[n - 1][k] = fixo[n - 1][k + 1] = false;
            executar_seq(t, img, "BD", &passo);
        }
        fixo[n - 2][k] = fixo[n - 1][k] = true;
    }

    // 3. Finaliza o quadrado 2x2 restante girando o vazio no sentido horario
    for (int lim = 0; !esta_resolvido(t) && lim < 15; lim++) {
        int dir = (t->lv == n - 2 && t->cv == n - 2) ? DIREITA :
                  (t->lv == n - 2 && t->cv == n - 1) ? BAIXO :
                  (t->lv == n - 1 && t->cv == n - 1) ? ESQUERDA : CIMA;
        passo_mover(t, img, dir, &passo);
    }
    return passo;
}

// Coordena a leitura dos dados, embaralhamento, resolucao e liberacao de memoria
int main() {
    srand(time(NULL));
    Tabuleiro tab;
    Imagem img;
    char caminho[256];

    int n = ler_n();
    printf("Digite o caminho da imagem (ex: foto.png): ");
    scanf("%255s", caminho);

    if (!carregar_imagem(&img, caminho, n)) {
        printf("Erro: Nao foi possivel carregar a imagem '%s' ou dimensoes muito pequenas.\n", caminho);
        return 1;
    }

    iniciar_tabuleiro(&tab, n);
    embaralhar(&tab, n * n * 10);
    printf("\n--- Tabuleiro Embaralhado ---");
    imprimir(&tab);
    salvar_passo(&tab, &img, 0);

    int total = resolver(&tab, &img);
    printf("\n--- Estado Final ---");
    imprimir(&tab);
    printf(esta_resolvido(&tab) ? "\nSUCESSO! Reconstruida em %d movimentos.\n" : "\nERRO!\n", total);

    stbi_image_free(img.dados);
    return 0;
}
