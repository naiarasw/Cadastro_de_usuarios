#ifndef HASH_H
#define HASH_H

#include <stddef.h>

/* Tipos de funcao hash disponiveis para comparacao experimental (bonus). */
typedef enum {
    HASH_DJB2,
    HASH_FNV1A
} HashFuncType;

typedef struct HashTable HashTable;

/* Cria tabela hash com capacidade (numero de buckets) e funcao hash escolhida. */
HashTable* hash_create(size_t capacity, HashFuncType func);

/* Insere chave. Retorna 0=ok, 1=duplicado, -1=erro de memoria. */
int hash_insert(HashTable* ht, const char* key);

/* Busca chave. Retorna 1=encontrado, 0=nao encontrado. */
int hash_search(const HashTable* ht, const char* key);

/* Quantidade de elementos armazenados. */
size_t hash_count(const HashTable* ht);

/* Capacidade (numero de buckets). */
size_t hash_capacity(const HashTable* ht);

/* Funcao hash ativa na tabela. */
HashFuncType hash_func_type(const HashTable* ht);

/* Calcula capacidade recomendada para n elementos (fator de carga ~0.75). */
size_t hash_recommended_capacity(size_t expected_elements);

/* Media de colisoes por bucket (elementos - buckets ocupados) / buckets. */
double hash_avg_collisions(const HashTable* ht);

/* Numero de buckets nao vazios. */
size_t hash_occupied_buckets(const HashTable* ht);

/* Nome legivel da funcao hash. */
const char* hash_func_name(HashFuncType f);

/* Libera memoria da tabela. */
void hash_destroy(HashTable* ht);

/* Funcoes hash expostas para uso externo (ex.: bloom). */
unsigned long hash_djb2(const char* key);
unsigned long hash_fnv1a(const char* key);

#endif /* HASH_H */
