#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

#define MAX 6
#define CIMA 0
#define BAIXO 1
#define ESQUERDA 2
#define DIREITA 3

// Deslocamentos para cada direcao (CIMA, BAIXO, ESQUERDA, DIREITA)
const int DR[4] = {-1, 1, 0, 0};
const int DC[4] = {0, 0, -1, 1};
const char *NOME_DIR[4] = {"Cima", "Baixo", "Esquerda", "Direita"};

typedef struct {
    int n;
    int pecas[MAX][MAX];
    int lv; // linha vazia
    int cv; // coluna vazia
} Tabuleiro;

typedef struct {
    unsigned char *dados; // Pixels da imagem original
    int larg_orig;        // Largura original lida do arquivo
    int alt_orig;         // Altura original lida do arquivo
    int canais;           // Canais de cor (forçado para 3 = RGB)
    int larg_bloco;       // Largura de cada recorte (larg_orig / n)
    int alt_bloco;        // Altura de cada recorte (alt_orig / n)
} Imagem;

int ler_n() {
    int n;
    while (1) {
        printf("Qual o tamanho do tabuleiro (2 a 6)? ");
        if (scanf("%d", &n) == 1 && n >= 2 && n <= 6) {
            return n;
        }
        printf("Entrada invalida! Digite um numero entre 2 e 6.\n");
        while (getchar() != '\n');
    }
}

void iniciar_tabuleiro(Tabuleiro *tab, int n) {
    tab->n = n;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            tab->pecas[i][j] = (i == n - 1 && j == n - 1) ? 0 : (i * n + j + 1);
        }
    }
    tab->lv = n - 1;
    tab->cv = n - 1;
}

bool esta_resolvido(Tabuleiro *tab) {
    int n = tab->n;
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            int esperado = (i == n - 1 && j == n - 1) ? 0 : (i * n + j + 1);
            if (tab->pecas[i][j] != esperado) return false;
        }
    }
    return true;
}

bool mover(Tabuleiro *tab, int dir) {
    int nl = tab->lv;
    int nc = tab->cv;

    if (dir == CIMA && tab->lv > 0) nl--;
    else if (dir == BAIXO && tab->lv < tab->n - 1) nl++;
    else if (dir == ESQUERDA && tab->cv > 0) nc--;
    else if (dir == DIREITA && tab->cv < tab->n - 1) nc++;
    else return false;

    tab->pecas[tab->lv][tab->cv] = tab->pecas[nl][nc];
    tab->pecas[nl][nc] = 0;
    tab->lv = nl;
    tab->cv = nc;
    return true;
}

int direcao_oposta(int dir) {
    if (dir == CIMA) return BAIXO;
    if (dir == BAIXO) return CIMA;
    if (dir == ESQUERDA) return DIREITA;
    return ESQUERDA;
}

void embaralhar(Tabuleiro *tab, int qtd_movimentos) {
    int ultima_dir = -1;
    int feitos = 0;

    while (feitos < qtd_movimentos) {
        int dir = rand() % 4;
        if (ultima_dir != -1 && dir == direcao_oposta(ultima_dir)) {
            continue;
        }
        if (mover(tab, dir)) {
            ultima_dir = dir;
            feitos++;
        }
    }
}

void imprimir(Tabuleiro *tab) {
    printf("\n");
    for (int i = 0; i < tab->n; i++) {
        for (int j = 0; j < tab->n; j++) {
            printf("%3d ", tab->pecas[i][j]);
        }
        printf("\n");
    }
}

bool carregar_imagem(Imagem *img, const char *caminho, int n) {
    img->dados = stbi_load(caminho, &img->larg_orig, &img->alt_orig, &img->canais, 3);
    if (!img->dados) return false;

    img->canais = 3;
    img->larg_bloco = img->larg_orig / n;
    img->alt_bloco = img->alt_orig / n;

    if (img->larg_bloco <= 0 || img->alt_bloco <= 0) {
        stbi_image_free(img->dados);
        return false;
    }
    return true;
}

void salvar_passo(Tabuleiro *tab, Imagem *img, int passo) {
    int n = tab->n;
    int larg_saida = img->larg_bloco * n;
    int alt_saida = img->alt_bloco * n;
    int tamanho_buffer = larg_saida * alt_saida * 3;

    unsigned char *saida = (unsigned char *) malloc(tamanho_buffer);
    if (!saida) return;

    memset(saida, 255, tamanho_buffer);

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            int id = tab->pecas[i][j];
            if (id == 0) continue;

            int orig_i = (id - 1) / n;
            int orig_j = (id - 1) % n;

            for (int y = 0; y < img->alt_bloco; y++) {
                for (int x = 0; x < img->larg_bloco; x++) {
                    int px_orig_x = orig_j * img->larg_bloco + x;
                    int px_orig_y = orig_i * img->alt_bloco + y;
                    int idx_orig = (px_orig_y * img->larg_orig + px_orig_x) * 3;

                    int px_dest_x = j * img->larg_bloco + x;
                    int px_dest_y = i * img->alt_bloco + y;
                    int idx_dest = (px_dest_y * larg_saida + px_dest_x) * 3;

                    saida[idx_dest]     = img->dados[idx_orig];
                    saida[idx_dest + 1] = img->dados[idx_orig + 1];
                    saida[idx_dest + 2] = img->dados[idx_orig + 2];
                }
            }
        }
    }

    char nome_arquivo[64];
    sprintf(nome_arquivo, "passo_%03d.png", passo);
    stbi_write_png(nome_arquivo, larg_saida, alt_saida, 3, saida, larg_saida * 3);
    free(saida);
}

// ======================== PASSO 4: RESOLVEDOR ========================

// Executa um movimento durante a resolucao, registra no terminal e salva o PNG
void executar_passo(Tabuleiro *tab, Imagem *img, int dir, int *passo) {
    if (mover(tab, dir)) {
        (*passo)++;
        printf("Passo %03d: Vazio -> %s (salvo passo_%03d.png)\n", *passo, NOME_DIR[dir], *passo);
        salvar_passo(tab, img, *passo);
    }
}

// Localiza a linha e coluna atuais de uma peca pelo seu ID
void encontrar_peca(Tabuleiro *tab, int id, int *r, int *c) {
    for (int i = 0; i < tab->n; i++) {
        for (int j = 0; j < tab->n; j++) {
            if (tab->pecas[i][j] == id) {
                *r = i;
                *c = j;
                return;
            }
        }
    }
}

// Usa BFS para levar o espaco vazio (0) ate (dest_r, dest_c) desviando das casas fixas
void mover_vazio_ate(Tabuleiro *tab, Imagem *img, int dest_r, int dest_c, bool fixo[MAX][MAX], int *passo) {
    if (tab->lv == dest_r && tab->cv == dest_c) return;

    int n = tab->n;
    bool vis[MAX][MAX] = {false};
    int pai_r[MAX][MAX], pai_c[MAX][MAX], pai_dir[MAX][MAX];
    int fila_r[MAX * MAX], fila_c[MAX * MAX];
    int ini = 0, fim = 0;

    fila_r[fim] = tab->lv;
    fila_c[fim] = tab->cv;
    fim++;
    vis[tab->lv][tab->cv] = true;

    while (ini < fim) {
        int r = fila_r[ini];
        int c = fila_c[ini];
        ini++;

        if (r == dest_r && c == dest_c) break;

        for (int d = 0; d < 4; d++) {
            int nr = r + DR[d];
            int nc = c + DC[d];
            if (nr >= 0 && nr < n && nc >= 0 && nc < n && !vis[nr][nc] && !fixo[nr][nc]) {
                vis[nr][nc] = true;
                pai_r[nr][nc] = r;
                pai_c[nr][nc] = c;
                pai_dir[nr][nc] = d;
                fila_r[fim] = nr;
                fila_c[fim] = nc;
                fim++;
            }
        }
    }

    // Reconstroi o caminho do destino ate a origem e executa na ordem certa
    int caminho[MAX * MAX];
    int tam = 0;
    int cr = dest_r, cc = dest_c;
    while (cr != tab->lv || cc != tab->cv) {
        caminho[tam++] = pai_dir[cr][cc];
        int pr = pai_r[cr][cc];
        int pc = pai_c[cr][cc];
        cr = pr;
        cc = pc;
    }

    for (int i = tam - 1; i >= 0; i--) {
        executar_passo(tab, img, caminho[i], passo);
    }
}

// Leva a peca 'id' ate (dest_r, dest_c) sem perturbar as casas ja marcadas como fixo
void mover_peca_ate(Tabuleiro *tab, Imagem *img, int id, int dest_r, int dest_c, bool fixo[MAX][MAX], int *passo) {
    int pr, pc;
    encontrar_peca(tab, id, &pr, &pc);
    if (pr == dest_r && pc == dest_c) return;

    int n = tab->n;
    bool vis[MAX][MAX] = {false};
    int pai_r[MAX][MAX], pai_c[MAX][MAX];
    int fila_r[MAX * MAX], fila_c[MAX * MAX];
    int ini = 0, fim = 0;

    fila_r[fim] = pr;
    fila_c[fim] = pc;
    fim++;
    vis[pr][pc] = true;

    while (ini < fim) {
        int r = fila_r[ini];
        int c = fila_c[ini];
        ini++;
        if (r == dest_r && c == dest_c) break;

        for (int d = 0; d < 4; d++) {
            int nr = r + DR[d];
            int nc = c + DC[d];
            if (nr >= 0 && nr < n && nc >= 0 && nc < n && !vis[nr][nc] && !fixo[nr][nc]) {
                vis[nr][nc] = true;
                pai_r[nr][nc] = r;
                pai_c[nr][nc] = c;
                fila_r[fim] = nr;
                fila_c[fim] = nc;
                fim++;
            }
        }
    }

    // Reconstroi a lista de posicoes que a peca precisa percorrer
    int path_r[MAX * MAX], path_c[MAX * MAX];
    int tam = 0;
    int cr = dest_r, cc = dest_c;
    while (cr != pr || cc != pc) {
        path_r[tam] = cr;
        path_c[tam] = cc;
        tam++;
        int tr = pai_r[cr][cc];
        int tc = pai_c[cr][cc];
        cr = tr;
        cc = tc;
    }

    // A cada passo da peca: trava a peca, leva o vazio a frente dela e desliza
    for (int i = tam - 1; i >= 0; i--) {
        int nr = path_r[i];
        int nc = path_c[i];

        fixo[pr][pc] = true;
        mover_vazio_ate(tab, img, nr, nc, fixo, passo);
        fixo[pr][pc] = false;

        int dir_troca = 0;
        if (pr == nr - 1) dir_troca = CIMA;
        else if (pr == nr + 1) dir_troca = BAIXO;
        else if (pc == nc - 1) dir_troca = ESQUERDA;
        else dir_troca = DIREITA;

        executar_passo(tab, img, dir_troca, passo);
        pr = nr;
        pc = nc;
    }
}

// Resolve todo o tabuleiro N x N camada por camada
int resolver(Tabuleiro *tab, Imagem *img) {
    int n = tab->n;
    bool fixo[MAX][MAX] = {false};
    int passo = 0;

    // Reduz o tabuleiro de N x N ate sobrar um bloco 2 x 2 no canto inferior direito
    for (int k = 0; k < n - 2; k++) {
        // 1. Resolve a linha k (da coluna k ate n - 3)
        for (int j = k; j < n - 2; j++) {
            int id = k * n + j + 1;
            mover_peca_ate(tab, img, id, k, j, fixo, &passo);
            fixo[k][j] = true;
        }

        // Encaixa as duas ultimas pecas da linha k: A em (k, n-2) e B em (k, n-1)
        int idA = k * n + (n - 2) + 1;
        int idB = k * n + (n - 1) + 1;

        if (!(tab->pecas[k][n - 2] == idA && tab->pecas[k][n - 1] == idB)) {
            mover_peca_ate(tab, img, idA, k, n - 1, fixo, &passo);

            // Se o vazio ficou preso no canto (k, n-2), desce ele antes de checar B
            if (tab->lv == k && tab->cv == n - 2) {
                executar_passo(tab, img, BAIXO, &passo);
            }

            // Se B ficou presa no canto (k, n-2), faz manobra de 6 passos para tira-la
            if (tab->pecas[k][n - 2] == idB) {
                fixo[k][n - 2] = true;
                fixo[k][n - 1] = true;
                mover_vazio_ate(tab, img, k + 1, n - 2, fixo, &passo);
                fixo[k][n - 2] = false;
                fixo[k][n - 1] = false;

                executar_passo(tab, img, CIMA, &passo);
                executar_passo(tab, img, DIREITA, &passo);
                executar_passo(tab, img, BAIXO, &passo);
                executar_passo(tab, img, BAIXO, &passo);
                executar_passo(tab, img, ESQUERDA, &passo);
                executar_passo(tab, img, CIMA, &passo);

                // Recoloca A em (k, n-1) e desce o vazio de (k, n-2)
                fixo[k][n - 2] = true;
                mover_vazio_ate(tab, img, k, n - 1, fixo, &passo);
                fixo[k][n - 2] = false;
                executar_passo(tab, img, ESQUERDA, &passo);
                executar_passo(tab, img, BAIXO, &passo);
            }

            // Agora posiciona B logo abaixo de A em (k+1, n-1) e gira as duas pro lugar
            fixo[k][n - 1] = true;
            fixo[k][n - 2] = true;
            mover_peca_ate(tab, img, idB, k + 1, n - 1, fixo, &passo);

            fixo[k][n - 2] = false;
            fixo[k + 1][n - 1] = true;
            mover_vazio_ate(tab, img, k, n - 2, fixo, &passo);

            fixo[k][n - 1] = false;
            fixo[k + 1][n - 1] = false;
            executar_passo(tab, img, DIREITA, &passo);
            executar_passo(tab, img, BAIXO, &passo);
        }
        fixo[k][n - 2] = true;
        fixo[k][n - 1] = true;

        // 2. Resolve a coluna k (da linha k+1 ate n - 3)
        for (int i = k + 1; i < n - 2; i++) {
            int id = i * n + k + 1;
            mover_peca_ate(tab, img, id, i, k, fixo, &passo);
            fixo[i][k] = true;
        }

        // Encaixa as duas ultimas pecas da coluna k: C em (n-2, k) e D em (n-1, k)
        int idC = (n - 2) * n + k + 1;
        int idD = (n - 1) * n + k + 1;

        if (!(tab->pecas[n - 2][k] == idC && tab->pecas[n - 1][k] == idD)) {
            mover_peca_ate(tab, img, idC, n - 1, k, fixo, &passo);

            if (tab->lv == n - 2 && tab->cv == k) {
                executar_passo(tab, img, DIREITA, &passo);
            }

            if (tab->pecas[n - 2][k] == idD) {
                fixo[n - 2][k] = true;
                fixo[n - 1][k] = true;
                mover_vazio_ate(tab, img, n - 2, k + 1, fixo, &passo);
                fixo[n - 2][k] = false;
                fixo[n - 1][k] = false;

                executar_passo(tab, img, ESQUERDA, &passo);
                executar_passo(tab, img, BAIXO, &passo);
                executar_passo(tab, img, DIREITA, &passo);
                executar_passo(tab, img, DIREITA, &passo);
                executar_passo(tab, img, CIMA, &passo);
                executar_passo(tab, img, ESQUERDA, &passo);

                fixo[n - 2][k] = true;
                mover_vazio_ate(tab, img, n - 1, k, fixo, &passo);
                fixo[n - 2][k] = false;
                executar_passo(tab, img, CIMA, &passo);
                executar_passo(tab, img, DIREITA, &passo);
            }

            fixo[n - 1][k] = true;
            fixo[n - 2][k] = true;
            mover_peca_ate(tab, img, idD, n - 1, k + 1, fixo, &passo);

            fixo[n - 2][k] = false;
            fixo[n - 1][k + 1] = true;
            mover_vazio_ate(tab, img, n - 2, k, fixo, &passo);

            fixo[n - 1][k] = false;
            fixo[n - 1][k + 1] = false;
            executar_passo(tab, img, BAIXO, &passo);
            executar_passo(tab, img, DIREITA, &passo);
        }
        fixo[n - 2][k] = true;
        fixo[n - 1][k] = true;
    }

    // 3. Finaliza o bloco 2 x 2 restante girando o vazio no sentido horario
    int limite = 0;
    while (!esta_resolvido(tab) && limite < 15) {
        if (tab->lv == n - 2 && tab->cv == n - 2)      executar_passo(tab, img, DIREITA, &passo);
        else if (tab->lv == n - 2 && tab->cv == n - 1) executar_passo(tab, img, BAIXO, &passo);
        else if (tab->lv == n - 1 && tab->cv == n - 1) executar_passo(tab, img, ESQUERDA, &passo);
        else                                           executar_passo(tab, img, CIMA, &passo);
        limite++;
    }

    return passo;
}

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

    int movimentos_embaralhar = n * n * 10;
    embaralhar(&tab, movimentos_embaralhar);

    printf("\n--- Tabuleiro Embaralhado (%d movimentos) ---", movimentos_embaralhar);
    imprimir(&tab);
    salvar_passo(&tab, &img, 0);
    printf("Estado inicial salvo em: passo_000.png\n\n");

    printf("--- Iniciando Resolucao Automatica ---\n");
    int total_passos = resolver(&tab, &img);

    printf("\n--- Estado Final ---");
    imprimir(&tab);

    if (esta_resolvido(&tab)) {
        printf("\nSUCESSO! Imagem reconstruida em %d movimentos.\n", total_passos);
    } else {
        printf("\nERRO: Nao foi possivel reconstruir o tabuleiro.\n");
    }

    stbi_image_free(img.dados);
    return 0;
}
