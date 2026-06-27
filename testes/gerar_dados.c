/*
 * Gerador de arquivos de teste para experimentos.
 * Formato do ID: 8 letras minusculas + 3 digitos (ex.: islaifda122)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ID_LEN 11

typedef char IdStr[ID_LEN + 1];

/* Gera um ID aleatorio: 8 letras minusculas seguidas de 3 digitos. */
static void gerar_id(char* buffer) {
    int i;
    for (i = 0; i < 8; i++) {
        buffer[i] = 'a' + (rand() % 26);
    }
    sprintf(buffer + 8, "%03d", rand() % 1000);
    buffer[ID_LEN] = '\0';
}

/* Verifica se o id ja foi gerado (evita duplicatas). */
static int id_existe(IdStr* ids, size_t count, const char* id) {
    size_t i;
    for (i = 0; i < count; i++) {
        if (strcmp(ids[i], id) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Gera um arquivo com 'quantidade' IDs unicos e os armazena em ids. */
static int gerar_arquivo(const char* path, size_t quantidade,
                         IdStr* ids, size_t offset) {
    FILE* file = fopen(path, "w");
    size_t i;

    if (file == NULL) {
        fprintf(stderr, "Erro ao criar %s\n", path);
        return 0;
    }

    for (i = 0; i < quantidade; i++) {
        do {
            gerar_id(ids[offset + i]);
        } while (id_existe(ids, offset + i, ids[offset + i]));

        fprintf(file, "%s\n", ids[offset + i]);
    }

    fclose(file);
    return 1;
}

/* Gera IDs que nao existem entre os positivos (casos de consulta negativa). */
static int gerar_negativos(const char* path, size_t quantidade,
                           IdStr* ids, size_t total_positivos) {
    FILE* file = fopen(path, "w");
    size_t i;
    char id[ID_LEN + 1];

    if (file == NULL) {
        fprintf(stderr, "Erro ao criar %s\n", path);
        return 0;
    }

    for (i = 0; i < quantidade; i++) {
        do {
            gerar_id(id);
        } while (id_existe(ids, total_positivos, id));

        fprintf(file, "%s\n", id);
    }

    fclose(file);
    return 1;
}

/* Gera os arquivos de dados e negativos para cada tamanho de cenario. */
int main(void) {
    size_t tamanhos[] = {1000, 10000, 100000};
    size_t num = sizeof(tamanhos) / sizeof(tamanhos[0]);
    /* Os positivos sao acumulados em 'ids', logo o vetor precisa comportar a
     * soma de todos os cenarios (1000 + 10000 + 100000), nao apenas o maior. */
    size_t total_max = 0;
    IdStr* ids;
    size_t offset = 0;
    size_t i;

    for (i = 0; i < num; i++) {
        total_max += tamanhos[i];
    }

    ids = (IdStr*)calloc(total_max, sizeof(IdStr));
    if (ids == NULL) {
        fprintf(stderr, "Erro de memoria.\n");
        return 1;
    }

    srand((unsigned)time(NULL));

    for (i = 0; i < num; i++) {
        char dados_path[64];
        char negativos_path[64];
        size_t neg_count = tamanhos[i] / 10;
        if (neg_count == 0) {
            neg_count = 1;
        }

        sprintf(dados_path, "testes/dados_%zu.txt", tamanhos[i]);
        sprintf(negativos_path, "testes/negativos_%zu.txt", tamanhos[i]);

        if (!gerar_arquivo(dados_path, tamanhos[i], ids, offset)) {
            free(ids);
            return 1;
        }

        if (!gerar_negativos(negativos_path, neg_count, ids, offset + tamanhos[i])) {
            free(ids);
            return 1;
        }

        printf("Gerado: %s (%zu registros) e %s (%zu negativos)\n",
               dados_path, tamanhos[i], negativos_path, neg_count);

        offset += tamanhos[i];
    }

    free(ids);
    printf("Arquivos de teste gerados com sucesso.\n");
    return 0;
}
