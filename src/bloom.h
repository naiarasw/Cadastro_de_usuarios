#ifndef BLOOM_H
#define BLOOM_H

#include <stddef.h>

typedef struct BloomFilter BloomFilter;

/* Cria filtro dimensionado para expected_elements e taxa de falso positivo fp_rate. */
BloomFilter* bloom_create(size_t expected_elements, double fp_rate);

void bloom_insert(BloomFilter* bf, const char* key);

/* Retorna 0 = definitivamente nao existe, 1 = possivelmente existe. */
int bloom_might_contain(const BloomFilter* bf, const char* key);

size_t bloom_bit_size(const BloomFilter* bf);
size_t bloom_num_hashes(const BloomFilter* bf);
double bloom_fp_rate(const BloomFilter* bf);
size_t bloom_expected_elements(const BloomFilter* bf);

void bloom_destroy(BloomFilter* bf);

#endif /* BLOOM_H */
