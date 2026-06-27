/*
 * main.c - Integracao do sistema: menu interativo, RF01-RF04 e experimentos.
 * Fluxo de consulta (RF02): Bloom primeiro; se possivel, consulta Hash.
 */
#include "bloom.h"
#include "hash.h"
#include "stats.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DEFAULT_FP_RATE 0.01
/* Dimensionamento maximo previsto nos experimentos (100k registros). */
#define INITIAL_EXPECTED 100000
#define DATA_FILE "data/usuarios.txt"

typedef struct {
    HashTable* ht;
    BloomFilter* bf;
    Stats stats;
    HashFuncType hash_func;
    size_t expected_elements;
} Sistema;

/* Inicializa o sistema: cria a Hash, o Bloom e zera as estatisticas. */
static void sistema_init(Sistema* sys, size_t expected, HashFuncType func) {
    size_t capacity = hash_recommended_capacity(expected);

    sys->expected_elements = expected;
    sys->hash_func = func;
    sys->ht = hash_create(capacity, func);
    sys->bf = bloom_create(expected, DEFAULT_FP_RATE);
    stats_init(&sys->stats);
}

/* Libera as estruturas (Hash e Bloom) do sistema. */
static void sistema_destroy(Sistema* sys) {
    if (sys == NULL) {
        return;
    }
    hash_destroy(sys->ht);
    bloom_destroy(sys->bf);
    sys->ht = NULL;
    sys->bf = NULL;
}

/* Cadastra um usuario na Hash e, se novo, tambem no Bloom (RF01). */
static int sistema_inserir(Sistema* sys, const char* key) {
    int status = hash_insert(sys->ht, key);
    if (status == 0) {
        bloom_insert(sys->bf, key);
        printf("Usuario '%s' cadastrado com sucesso.\n", key);
        return 0;
    }
    if (status == 1) {
        printf("Usuario '%s' ja existe.\n", key);
        return 1;
    }

    printf("Erro ao cadastrar usuario '%s'.\n", key);
    return -1;
}

/* Consulta um usuario pelo fluxo Bloom->Hash e exibe o resultado (RF02). */
static void sistema_consultar(Sistema* sys, const char* key) {
    ConsultaResult result = utils_consultar(key, sys->ht, sys->bf, &sys->stats, 1);

    if (result == CONSULTA_ENCONTRADO) {
        printf("-> Usuario encontrado\n");
    } else {
        printf("-> Usuario inexistente\n");
    }
}

/* Exibe as estatisticas acumuladas e a configuracao atual (RF03). */
static void sistema_estatisticas(const Sistema* sys) {
    stats_imprimir(&sys->stats, hash_count(sys->ht), hash_capacity(sys->ht),
                   hash_func_name(sys->hash_func), bloom_bit_size(sys->bf),
                   bloom_num_hashes(sys->bf), bloom_fp_rate(sys->bf));
}

/* Le um caminho de arquivo do usuario e insere os usuarios em lote (RF04). */
static void sistema_lote(Sistema* sys) {
    char path[256];
    LoadResult result;

    printf("Informe o caminho do arquivo: ");
    if (scanf("%255s", path) != 1) {
        printf("Entrada invalida.\n");
        return;
    }

    result = utils_load_file(path, sys->ht, sys->bf);
    printf("Lote concluido: %zu inseridos, %zu duplicados, %zu ignorados.\n",
           result.inseridos, result.duplicados, result.ignorados);
}

typedef struct {
    size_t registros;
    const char* dados_path;
    const char* negativos_path;
} Cenario;

typedef struct {
    HashFuncType func;
    double tempo_sem_bloom_ms;
    double tempo_com_bloom_ms;
    size_t total_consultas;
    size_t consultas_evitadas;
    size_t falsos_positivos;
    double taxa_fp;
    double colisoes_medias;
} ResultadoBench;

/* Executa um cenario de benchmark medindo consultas com e sem Bloom. */
static ResultadoBench executar_benchmark(const Cenario* cenario, HashFuncType func) {
    Sistema sys;
    char** positivas = NULL;
    char** negativas = NULL;
    size_t n_pos = 0;
    size_t n_neg = 0;
    size_t i;
    ResultadoBench rb;

    memset(&rb, 0, sizeof(rb));
    rb.func = func;

    sistema_init(&sys, cenario->registros, func);
    utils_load_file(cenario->dados_path, sys.ht, sys.bf);

    positivas = utils_read_lines(cenario->dados_path, &n_pos);
    negativas = utils_read_lines(cenario->negativos_path, &n_neg);

    if (positivas == NULL || negativas == NULL) {
        fprintf(stderr, "Erro ao ler arquivos de teste.\n");
        utils_free_lines(positivas, n_pos);
        utils_free_lines(negativas, n_neg);
        sistema_destroy(&sys);
        return rb;
    }

    rb.total_consultas = n_pos + n_neg;
    rb.colisoes_medias = hash_avg_collisions(sys.ht);

    /* Benchmark sem Bloom: consulta direta na Hash. */
    {
        double start = utils_now_ms();
        for (i = 0; i < n_pos; i++) {
            hash_search(sys.ht, positivas[i]);
        }
        for (i = 0; i < n_neg; i++) {
            hash_search(sys.ht, negativas[i]);
        }
        rb.tempo_sem_bloom_ms = utils_now_ms() - start;
    }

    /* Benchmark com Bloom: fluxo RF02 completo (sem alterar stats do menu). */
    {
        size_t evitadas = 0;
        size_t fps = 0;
        double start = utils_now_ms();

        for (i = 0; i < n_pos; i++) {
            (void)utils_consultar(positivas[i], sys.ht, sys.bf, NULL, 0);
        }

        for (i = 0; i < n_neg; i++) {
            if (!bloom_might_contain(sys.bf, negativas[i])) {
                evitadas++;
            } else if (!hash_search(sys.ht, negativas[i])) {
                fps++;
            }
        }

        rb.tempo_com_bloom_ms = utils_now_ms() - start;
        rb.consultas_evitadas = evitadas;
        rb.falsos_positivos = fps;
        if (n_neg > 0) {
            rb.taxa_fp = 100.0 * (double)fps / (double)n_neg;
        }
    }

    utils_free_lines(positivas, n_pos);
    utils_free_lines(negativas, n_neg);
    sistema_destroy(&sys);
    return rb;
}

/* Roda todos os cenarios e funcoes hash, imprime e salva resultados em CSV. */
static void executar_experimentos(void) {
    const Cenario cenarios[] = {
        {1000, "testes/dados_1000.txt", "testes/negativos_1000.txt"},
        {10000, "testes/dados_10000.txt", "testes/negativos_10000.txt"},
        {100000, "testes/dados_100000.txt", "testes/negativos_100000.txt"}
    };
    const size_t num_cenarios = sizeof(cenarios) / sizeof(cenarios[0]);
    const HashFuncType funcs[] = {HASH_DJB2, HASH_FNV1A};
    const size_t num_funcs = sizeof(funcs) / sizeof(funcs[0]);
    FILE* csv;
    FILE* probe;
    size_t c;
    size_t f;

    probe = fopen(cenarios[0].dados_path, "r");
    if (probe == NULL) {
        printf("Arquivos de teste nao encontrados. Execute: make gerar-dados\n");
        return;
    }
    fclose(probe);

    csv = fopen("testes/resultados.csv", "w");
    if (csv == NULL) {
        fprintf(stderr, "Nao foi possivel criar testes/resultados.csv\n");
        return;
    }

    fprintf(csv,
            "registros,funcao_hash,tempo_sem_bloom_ms,tempo_com_bloom_ms,"
            "total_consultas,consultas_evitadas_bloom,falsos_positivos,"
            "taxa_fp_negativos_pct,colisoes_medias,bloom_bits,bloom_k\n");

    printf("\n=== EXPERIMENTOS (Parte 3 + Bonus) ===\n");
    printf("%-10s %-8s %-16s %-16s %-10s %-10s %-8s %-10s\n",
           "Registros", "Hash", "Sem Bloom (ms)", "Com Bloom (ms)",
           "Evitadas", "FP", "FP%", "Colisoes");

    for (c = 0; c < num_cenarios; c++) {
        for (f = 0; f < num_funcs; f++) {
            ResultadoBench rb = executar_benchmark(&cenarios[c], funcs[f]);
            BloomFilter* bf_tmp = bloom_create(cenarios[c].registros, DEFAULT_FP_RATE);
            size_t bloom_m = bloom_bit_size(bf_tmp);
            size_t bloom_k = bloom_num_hashes(bf_tmp);

            printf("%-10zu %-8s %-16.3f %-16.3f %-10zu %-10zu %-8.4f %-10.3f\n",
                   cenarios[c].registros, hash_func_name(funcs[f]),
                   rb.tempo_sem_bloom_ms, rb.tempo_com_bloom_ms,
                   rb.consultas_evitadas, rb.falsos_positivos, rb.taxa_fp,
                   rb.colisoes_medias);

            fprintf(csv, "%zu,%s,%.6f,%.6f,%zu,%zu,%zu,%.6f,%.6f,%zu,%zu\n",
                    cenarios[c].registros, hash_func_name(funcs[f]),
                    rb.tempo_sem_bloom_ms, rb.tempo_com_bloom_ms,
                    rb.total_consultas, rb.consultas_evitadas, rb.falsos_positivos,
                    rb.taxa_fp, rb.colisoes_medias, bloom_m, bloom_k);

            bloom_destroy(bf_tmp);
        }
    }

    fclose(csv);

    printf("\nResultados salvos em testes/resultados.csv\n");
    printf("\nPerguntas orientativas:\n");
    printf("1. Bloom reduziu consultas na Hash? Compare coluna consultas_evitadas.\n");
    printf("2. Tamanho do vetor? Veja bloom_bits crescendo com registros no CSV.\n");
    printf("3. Funcoes hash k do Bloom derivadas de n e p; compare colisoes_medias DJB2 vs FNV1A.\n");
    printf("4. Cenario mais vantajoso? Compare reducao de tempo em 100000 registros.\n");
    printf("========================================\n\n");
}

/* Mostra as opcoes do menu interativo. */
static void imprimir_menu(const Sistema* sys) {
    printf("\n--- Sistema de Verificacao de Cadastro ---\n");
    printf("Funcao hash ativa: %s\n", hash_func_name(sys->hash_func));
    printf("1 - INSERIR usuario\n");
    printf("2 - CONSULTAR usuario\n");
    printf("3 - ESTATISTICAS\n");
    printf("4 - INSERIR em lote (arquivo)\n");
    printf("5 - EXPERIMENTOS automaticos\n");
    printf("0 - SAIR\n");
    printf("Opcao: ");
}

/* Carrega o arquivo de usuarios padrao na inicializacao. */
static void carregar_inicial(Sistema* sys) {
    LoadResult result = utils_load_file(DATA_FILE, sys->ht, sys->bf);
    if (result.inseridos > 0) {
        printf("Carregados %zu usuarios de %s\n", result.inseridos, DATA_FILE);
    }
}

/* Ponto de entrada: inicializa o sistema e executa o laco do menu. */
int main(void) {
    Sistema sys;
    int opcao = -1;
    char id[MAX_ID_LEN];

    sistema_init(&sys, INITIAL_EXPECTED, HASH_DJB2);

    printf("Sistema Hash + Bloom Filter - Trabalho Final ED2\n");
    carregar_inicial(&sys);

    while (opcao != 0) {
        imprimir_menu(&sys);

        if (scanf("%d", &opcao) != 1) {
            printf("Entrada invalida.\n");
            while (getchar() != '\n') {
                continue;
            }
            continue;
        }
        while (getchar() != '\n') {
            continue;
        }

        switch (opcao) {
            case 1:
                printf("Informe o identificador: ");
                if (scanf("%63s", id) == 1) {
                    sistema_inserir(&sys, id);
                } else {
                    printf("Entrada invalida.\n");
                }
                while (getchar() != '\n') {
                    continue;
                }
                break;

            case 2:
                printf("Informe o identificador: ");
                if (scanf("%63s", id) == 1) {
                    printf("CONSULTAR %s\n", id);
                    sistema_consultar(&sys, id);
                } else {
                    printf("Entrada invalida.\n");
                }
                while (getchar() != '\n') {
                    continue;
                }
                break;

            case 3:
                sistema_estatisticas(&sys);
                break;

            case 4:
                sistema_lote(&sys);
                break;

            case 5:
                executar_experimentos();
                break;

            case 0:
                printf("Encerrando...\n");
                break;

            default:
                printf("Opcao invalida.\n");
                break;
        }
    }

    sistema_destroy(&sys);
    return 0;
}
