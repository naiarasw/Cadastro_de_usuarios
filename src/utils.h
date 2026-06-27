#ifndef UTILS_H
#define UTILS_H

#include "bloom.h"
#include "hash.h"
#include "stats.h"

#include <stddef.h>
#include <stdio.h>

#define MAX_ID_LEN 64
#define LINE_BUF_SIZE 128

/* Remove espacos e quebras de linha do fim da string. */
void utils_trim(char* str);

/* Retorna tempo atual em milissegundos usando clock(). */
double utils_now_ms(void);

typedef struct {
    size_t inseridos;
    size_t duplicados;
    size_t ignorados;
} LoadResult;

/* Carrega arquivo texto (um ID por linha) para Bloom e Hash. */
LoadResult utils_load_file(const char* path, HashTable* ht, BloomFilter* bf);

/* Le todas as linhas de um arquivo para array dinamico. */
char** utils_read_lines(const char* path, size_t* count);

/* Libera array de linhas. */
void utils_free_lines(char** lines, size_t count);

/* Resultado de uma consulta usando fluxo Bloom -> Hash. */
typedef enum {
    CONSULTA_ENCONTRADO,
    CONSULTA_INEXISTENTE,
    CONSULTA_FALSO_POSITIVO
} ConsultaResult;

ConsultaResult utils_consultar(const char* key, HashTable* ht, BloomFilter* bf,
                               Stats* stats, int track_stats);

#endif /* UTILS_H */
