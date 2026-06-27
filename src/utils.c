/*
 * utils.c - Utilitarios de I/O, trim e consulta Bloom->Hash.
 */
#include "utils.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Remove espacos/quebras de linha das pontas da string (in-place). */
void utils_trim(char* str) {
    size_t len;
    char* start;

    if (str == NULL) {
        return;
    }

    len = strlen(str);
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r' ||
                       str[len - 1] == ' ' || str[len - 1] == '\t')) {
        str[len - 1] = '\0';
        len--;
    }

    start = str;
    while (*start == ' ' || *start == '\t') {
        start++;
    }

    if (start != str) {
        memmove(str, start, strlen(start) + 1);
    }
}

/* Retorna o tempo de CPU atual em milissegundos (para benchmarks). */
double utils_now_ms(void) {
    return ((double)clock() / (double)CLOCKS_PER_SEC) * 1000.0;
}

/* Le um arquivo linha a linha inserindo na Hash e no Bloom;
 * retorna contagem de inseridos, duplicados e ignorados. */
LoadResult utils_load_file(const char* path, HashTable* ht, BloomFilter* bf) {
    FILE* file;
    char line[LINE_BUF_SIZE];
    LoadResult result;

    result.inseridos = 0;
    result.duplicados = 0;
    result.ignorados = 0;

    file = fopen(path, "r");
    if (file == NULL) {
        fprintf(stderr, "Erro ao abrir arquivo: %s\n", path);
        return result;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        int insert_status;

        utils_trim(line);

        if (line[0] == '\0' || line[0] == '#') {
            result.ignorados++;
            continue;
        }

        if (strlen(line) >= MAX_ID_LEN) {
            result.ignorados++;
            continue;
        }

        insert_status = hash_insert(ht, line);
        if (insert_status == 0) {
            bloom_insert(bf, line);
            result.inseridos++;
        } else if (insert_status == 1) {
            result.duplicados++;
        } else {
            result.ignorados++;
        }
    }

    fclose(file);
    return result;
}

/* Le todas as linhas validas de um arquivo para um vetor dinamico de strings. */
char** utils_read_lines(const char* path, size_t* count) {
    FILE* file;
    char line[LINE_BUF_SIZE];
    char** lines = NULL;
    size_t capacity = 0;
    size_t n = 0;

    if (count != NULL) {
        *count = 0;
    }

    file = fopen(path, "r");
    if (file == NULL) {
        return NULL;
    }

    while (fgets(line, sizeof(line), file) != NULL) {
        char* copy;

        utils_trim(line);
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        if (n >= capacity) {
            size_t new_cap = capacity == 0 ? 256 : capacity * 2;
            char** tmp = (char**)realloc(lines, new_cap * sizeof(char*));
            if (tmp == NULL) {
                utils_free_lines(lines, n);
                fclose(file);
                return NULL;
            }
            lines = tmp;
            capacity = new_cap;
        }

        copy = (char*)malloc(strlen(line) + 1);
        if (copy == NULL) {
            utils_free_lines(lines, n);
            fclose(file);
            return NULL;
        }

        strcpy(copy, line);
        lines[n++] = copy;
    }

    fclose(file);

    if (count != NULL) {
        *count = n;
    }

    return lines;
}

/* Libera o vetor de strings retornado por utils_read_lines. */
void utils_free_lines(char** lines, size_t count) {
    size_t i;

    if (lines == NULL) {
        return;
    }

    for (i = 0; i < count; i++) {
        free(lines[i]);
    }
    free(lines);
}

/* Fluxo RF02: consulta o Bloom primeiro e so acessa a Hash se necessario.
 * Opcionalmente registra metricas em stats quando track_stats != 0. */
ConsultaResult utils_consultar(const char* key, HashTable* ht, BloomFilter* bf,
                               Stats* stats, int track_stats) {
    double start;
    double elapsed;
    ConsultaResult result = CONSULTA_INEXISTENTE;

    if (key == NULL) {
        return CONSULTA_INEXISTENTE;
    }

    start = utils_now_ms();

    /* Bloom negou: chave com certeza nao existe, evita acesso a Hash. */
    if (!bloom_might_contain(bf, key)) {
        if (track_stats && stats != NULL) {
            elapsed = utils_now_ms() - start;
            stats_registrar_consulta(stats, elapsed);
            stats_registrar_evitada_bloom(stats);
        }
        return CONSULTA_INEXISTENTE;
    }

    /* Bloom aceitou: confirma na Hash (pode ser falso positivo do Bloom). */
    if (hash_search(ht, key)) {
        result = CONSULTA_ENCONTRADO;
    } else {
        result = CONSULTA_FALSO_POSITIVO;
        if (track_stats && stats != NULL) {
            stats_registrar_falso_positivo(stats);
        }
    }

    if (track_stats && stats != NULL) {
        elapsed = utils_now_ms() - start;
        stats_registrar_consulta(stats, elapsed);
    }

    return result;
}
