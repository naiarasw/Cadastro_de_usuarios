/*
 * hash.c - Tabela hash com encadeamento externo.
 * Implementa funcoes DJB2 e FNV1A para comparacao experimental (bonus).
 * Fator de carga alvo: 0.75 (capacidade = primo >= n/0.75).
 */
#include "hash.h"

#include <stdlib.h>
#include <string.h>

#define LOAD_FACTOR_TARGET 0.75

/* No da lista encadeada em cada bucket. */
typedef struct HashNode {
    char* key;
    struct HashNode* next;
} HashNode;

struct HashTable {
    HashNode** buckets;
    size_t capacity;
    size_t count;
    HashFuncType func;
};

/* Retorna o proximo numero primo >= n (para reduzir clustering). */
static size_t next_prime(size_t n) {
    if (n < 2) {
        return 2;
    }

    size_t candidate = (n % 2 == 0) ? n + 1 : n;
    for (;;) {
        size_t i;
        int is_prime = 1;

        for (i = 3; i * i <= candidate; i += 2) {
            if (candidate % i == 0) {
                is_prime = 0;
                break;
            }
        }

        if (is_prime) {
            return candidate;
        }
        candidate += 2;
    }
}

/* Funcao hash DJB2: combina os caracteres usando hash*33 + c. */
unsigned long hash_djb2(const char* key) {
    unsigned long hash = 5381;
    int c;

    while ((c = (unsigned char)*key++) != '\0') {
        hash = ((hash << 5) + hash) + (unsigned long)c;
    }
    return hash;
}

/* Funcao hash FNV-1a: para cada byte aplica XOR e multiplica pelo primo FNV. */
unsigned long hash_fnv1a(const char* key) {
    unsigned long hash = 2166136261UL;
    int c;

    while ((c = (unsigned char)*key++) != '\0') {
        hash ^= (unsigned long)c;
        hash *= 16777619UL;
    }
    return hash;
}

/* Aplica a funcao hash selecionada (DJB2 por padrao). */
static unsigned long apply_hash(HashFuncType func, const char* key) {
    if (func == HASH_FNV1A) {
        return hash_fnv1a(key);
    }
    return hash_djb2(key);
}

/* Retorna o nome textual da funcao hash (para relatorios). */
const char* hash_func_name(HashFuncType f) {
    if (f == HASH_FNV1A) {
        return "FNV1A";
    }
    return "DJB2";
}

/* Calcula a capacidade ideal (primo) para o numero esperado de elementos. */
size_t hash_recommended_capacity(size_t expected_elements) {
    if (expected_elements == 0) {
        return 11;
    }

    /* capacity = n / 0.75, arredondado para primo. */
    size_t raw = (size_t)((double)expected_elements / LOAD_FACTOR_TARGET + 0.5);
    if (raw < 11) {
        raw = 11;
    }
    return next_prime(raw);
}

/* Cria a tabela hash, alocando o vetor de buckets vazio. */
HashTable* hash_create(size_t capacity, HashFuncType func) {
    HashTable* ht;
    size_t i;

    if (capacity == 0) {
        capacity = 11;
    }

    ht = (HashTable*)malloc(sizeof(HashTable));
    if (ht == NULL) {
        return NULL;
    }

    ht->buckets = (HashNode**)calloc(capacity, sizeof(HashNode*));
    if (ht->buckets == NULL) {
        free(ht);
        return NULL;
    }

    ht->capacity = capacity;
    ht->count = 0;
    ht->func = func;

    for (i = 0; i < capacity; i++) {
        ht->buckets[i] = NULL;
    }

    return ht;
}

/* Cria um no da lista encadeada com copia propria da chave. */
static HashNode* hash_node_create(const char* key) {
    HashNode* node = (HashNode*)malloc(sizeof(HashNode));
    if (node == NULL) {
        return NULL;
    }

    node->key = (char*)malloc(strlen(key) + 1);
    if (node->key == NULL) {
        free(node);
        return NULL;
    }

    strcpy(node->key, key);
    node->next = NULL;
    return node;
}

/* Insere a chave. Retorna 0 (inserido), 1 (ja existe) ou -1 (erro). */
int hash_insert(HashTable* ht, const char* key) {
    size_t index;
    HashNode* current;
    HashNode* node;

    if (ht == NULL || key == NULL || key[0] == '\0') {
        return -1;
    }

    /* Indice do bucket = hash da chave modulo capacidade. */
    index = apply_hash(ht->func, key) % ht->capacity;
    current = ht->buckets[index];

    /* Percorre a lista do bucket evitando chaves duplicadas. */
    while (current != NULL) {
        if (strcmp(current->key, key) == 0) {
            return 1;
        }
        current = current->next;
    }

    node = hash_node_create(key);
    if (node == NULL) {
        return -1;
    }

    /* Insercao no inicio da lista (encadeamento externo). */
    node->next = ht->buckets[index];
    ht->buckets[index] = node;
    ht->count++;
    return 0;
}

/* Busca a chave. Retorna 1 se encontrada, 0 caso contrario. */
int hash_search(const HashTable* ht, const char* key) {
    size_t index;
    HashNode* current;

    if (ht == NULL || key == NULL) {
        return 0;
    }

    /* Localiza o bucket e percorre sua lista encadeada. */
    index = apply_hash(ht->func, key) % ht->capacity;
    current = ht->buckets[index];

    while (current != NULL) {
        if (strcmp(current->key, key) == 0) {
            return 1;
        }
        current = current->next;
    }

    return 0;
}

/* Retorna a quantidade de elementos armazenados. */
size_t hash_count(const HashTable* ht) {
    if (ht == NULL) {
        return 0;
    }
    return ht->count;
}

/* Retorna a capacidade (numero de buckets) da tabela. */
size_t hash_capacity(const HashTable* ht) {
    if (ht == NULL) {
        return 0;
    }
    return ht->capacity;
}

/* Retorna qual funcao hash a tabela esta usando. */
HashFuncType hash_func_type(const HashTable* ht) {
    if (ht == NULL) {
        return HASH_DJB2;
    }
    return ht->func;
}

/* Conta quantos buckets possuem ao menos um elemento. */
size_t hash_occupied_buckets(const HashTable* ht) {
    size_t i;
    size_t occupied = 0;

    if (ht == NULL) {
        return 0;
    }

    for (i = 0; i < ht->capacity; i++) {
        if (ht->buckets[i] != NULL) {
            occupied++;
        }
    }

    return occupied;
}

/* Estima as colisoes medias (elementos extras por bucket ocupado). */
double hash_avg_collisions(const HashTable* ht) {
    size_t occupied;

    if (ht == NULL || ht->count == 0) {
        return 0.0;
    }

    occupied = hash_occupied_buckets(ht);
    if (occupied == 0) {
        return 0.0;
    }

    /* Elementos extras alem de 1 por bucket ocupado. */
    return (double)(ht->count - occupied) / (double)occupied;
}

/* Libera todos os nos, as chaves e a propria tabela. */
void hash_destroy(HashTable* ht) {
    size_t i;

    if (ht == NULL) {
        return;
    }

    for (i = 0; i < ht->capacity; i++) {
        HashNode* current = ht->buckets[i];
        while (current != NULL) {
            HashNode* next = current->next;
            free(current->key);
            free(current);
            current = next;
        }
    }

    free(ht->buckets);
    free(ht);
}
