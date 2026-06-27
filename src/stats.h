#ifndef STATS_H
#define STATS_H

#include <stddef.h>

typedef struct {
    size_t total_consultas;
    size_t consultas_evitadas_bloom;
    size_t falsos_positivos;
    double tempo_total_consultas_ms;
} Stats;

void stats_init(Stats* stats);
void stats_reset(Stats* stats);

void stats_registrar_consulta(Stats* stats, double tempo_ms);
void stats_registrar_evitada_bloom(Stats* stats);
void stats_registrar_falso_positivo(Stats* stats);

double stats_tempo_medio_ms(const Stats* stats);
double stats_taxa_falsos_positivos(const Stats* stats);

void stats_imprimir(const Stats* stats, size_t elementos_armazenados,
                    size_t hash_capacity, const char* hash_name,
                    size_t bloom_bits, size_t bloom_k, double bloom_fp_rate);

#endif /* STATS_H */
