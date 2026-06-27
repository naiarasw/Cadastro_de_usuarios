/*
 * bloom.c - Filtro de Bloom com vetor de bits manual.
 * Dimensionamento: m = -n*ln(p)/ln(2)^2, k = (m/n)*ln(2).
 * Usa double hashing (h1 + i*h2) mod m para as k posicoes.
 */
#include "bloom.h"
#include "hash.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

struct BloomFilter {
    unsigned char* bits;
    size_t m;              /* numero de bits */
    size_t k;              /* numero de funcoes hash */
    size_t byte_size;
    double fp_rate;
    size_t expected_elements;
};

/* Operacoes manuais sobre vetor de bits. */
static void bit_set(unsigned char* bits, size_t index) {
    bits[index / 8] |= (unsigned char)(1U << (index % 8));
}

static int bit_test(const unsigned char* bits, size_t index) {
    return (bits[index / 8] & (unsigned char)(1U << (index % 8))) != 0;
}

/* Calcula m bits: m = -n*ln(p) / (ln(2)^2). */
static size_t calculate_m(size_t n, double p) {
    double ln2 = log(2.0);
    double m = (-(double)n * log(p)) / (ln2 * ln2);
    return (size_t)ceil(m);
}

/* Calcula k funcoes: k = (m/n)*ln(2). */
static size_t calculate_k(size_t m, size_t n) {
    double k = ((double)m / (double)n) * log(2.0);
    size_t rounded = (size_t)(k + 0.5);

    if (rounded == 0) {
        return 1;
    }
    return rounded;
}

/* Garante h2 impar para melhor cobertura no double hashing. */
static unsigned long bloom_hash2(const char* key) {
    unsigned long h2 = hash_fnv1a(key);
    if (h2 % 2 == 0) {
        h2++;
    }
    return h2;
}

/* i-esima posicao via double hashing: (h1 + i*h2) mod m. */
static size_t bloom_hash_i(const char* key, size_t i, size_t m) {
    unsigned long h1 = hash_djb2(key);
    unsigned long h2 = bloom_hash2(key);
    return (size_t)((h1 + i * h2) % m);
}

/* Cria o filtro dimensionando m e k a partir de n e da taxa de FP desejada. */
BloomFilter* bloom_create(size_t expected_elements, double fp_rate) {
    BloomFilter* bf;

    if (expected_elements == 0) {
        expected_elements = 1;
    }
    if (fp_rate <= 0.0 || fp_rate >= 1.0) {
        fp_rate = 0.01;
    }

    bf = (BloomFilter*)malloc(sizeof(BloomFilter));
    if (bf == NULL) {
        return NULL;
    }

    bf->expected_elements = expected_elements;
    bf->fp_rate = fp_rate;
    bf->m = calculate_m(expected_elements, fp_rate);
    bf->k = calculate_k(bf->m, expected_elements);
    bf->byte_size = (bf->m + 7) / 8;

    bf->bits = (unsigned char*)calloc(bf->byte_size, sizeof(unsigned char));
    if (bf->bits == NULL) {
        free(bf);
        return NULL;
    }

    return bf;
}

/* Marca os k bits correspondentes a chave no vetor. */
void bloom_insert(BloomFilter* bf, const char* key) {
    size_t i;

    if (bf == NULL || key == NULL) {
        return;
    }

    for (i = 0; i < bf->k; i++) {
        size_t index = bloom_hash_i(key, i, bf->m);
        bit_set(bf->bits, index);
    }
}

/* Testa a presenca: 0 = definitivamente ausente, 1 = talvez presente.
 * Basta um bit zerado para garantir que a chave nunca foi inserida. */
int bloom_might_contain(const BloomFilter* bf, const char* key) {
    size_t i;

    if (bf == NULL || key == NULL) {
        return 0;
    }

    for (i = 0; i < bf->k; i++) {
        size_t index = bloom_hash_i(key, i, bf->m);
        if (!bit_test(bf->bits, index)) {
            return 0;
        }
    }

    return 1;
}

/* Retorna o numero de bits (m) do filtro. */
size_t bloom_bit_size(const BloomFilter* bf) {
    if (bf == NULL) {
        return 0;
    }
    return bf->m;
}

/* Retorna o numero de funcoes hash (k) do filtro. */
size_t bloom_num_hashes(const BloomFilter* bf) {
    if (bf == NULL) {
        return 0;
    }
    return bf->k;
}

/* Retorna a taxa de falsos positivos alvo configurada. */
double bloom_fp_rate(const BloomFilter* bf) {
    if (bf == NULL) {
        return 0.0;
    }
    return bf->fp_rate;
}

/* Retorna o numero de elementos esperado (n) usado no dimensionamento. */
size_t bloom_expected_elements(const BloomFilter* bf) {
    if (bf == NULL) {
        return 0;
    }
    return bf->expected_elements;
}

/* Libera o vetor de bits e a estrutura do filtro. */
void bloom_destroy(BloomFilter* bf) {
    if (bf == NULL) {
        return;
    }

    free(bf->bits);
    free(bf);
}
