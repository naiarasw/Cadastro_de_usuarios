# Sistema de Verificacao de Cadastro de Usuarios

Trabalho Final de Estruturas de Dados II — Tabela Hash + Filtro de Bloom em C.

> **Guia passo a passo:** consulte [INSTRUCOES.md](INSTRUCOES.md) para compilar, executar e rodar os experimentos.

## Dependencias

- GCC (ou compilador C99 compativel)
- Make
- Biblioteca matematica (`-lm`)

## Compilacao

### Linux / Git Bash / MSYS

```bash
make
```

### Windows (CMD ou PowerShell)

```bat
build.bat
```

Gera o executavel em `bin/sistema_usuarios.exe` (Windows) ou `bin/sistema_usuarios` (Linux).

## Geracao de dados de teste

Antes de rodar os experimentos (opcao 5), gere os arquivos:

```bash
make gerar-dados
```

No Windows:

```bat
gerar-dados.bat
```

Isso cria em `testes/`:

- `dados_1000.txt`, `dados_10000.txt`, `dados_100000.txt`
- `negativos_1000.txt`, `negativos_10000.txt`, `negativos_100000.txt`

Formato de cada ID: **8 letras minusculas + 3 digitos** (ex.: `islaifda122`).

## Execucao

```bash
make run
```

Ou diretamente:

```bash
bin/sistema_usuarios
```

Ao iniciar, o programa carrega automaticamente `data/usuarios.txt` (se existir).

## Menu

| Opcao | Acao |
|-------|------|
| 1 | INSERIR — cadastra usuario (Bloom + Hash) |
| 2 | CONSULTAR — fluxo Bloom → Hash (RF02) |
| 3 | ESTATISTICAS — metricas RF03 |
| 4 | Lote — carrega arquivo texto (um ID por linha) |
| 5 | Experimentos — benchmarks 1k/10k/100k |
| 0 | Sair |

## Formato de entrada

### Arquivo texto (RF04)

Um identificador por linha. Linhas vazias e linhas iniciadas com `#` sao ignoradas.

```
joao123
maria98
pedro45
```

### Exemplo de sessao

```
Opcao: 1
Informe o identificador: joao123
Usuario 'joao123' ja existe.

Opcao: 2
Informe o identificador: ana777
CONSULTAR ana777
-> Usuario inexistente

Opcao: 3
=== ESTATISTICAS (RF03) ===
...
```

## Parametros de projeto

| Parametro | Valor | Justificativa |
|-----------|-------|---------------|
| Fator de carga Hash | 0,75 | Equilibrio entre memoria e colisoes |
| Capacidade Hash | primo >= n/0.75 | Reduz clustering nos buckets |
| Taxa FP Bloom | 1% (0.01) | Compromisso memoria vs precisao |
| Bits Bloom (m) | `-n*ln(p)/ln(2)^2` | Formula classica de dimensionamento |
| Funcoes Bloom (k) | `(m/n)*ln(2)` | Minimiza falsos positivos para m dado |
| Colisao Hash | Encadeamento externo | Simples e sem clustering primario |

## Funcoes hash (bonus)

Duas funcoes implementadas para comparacao experimental:

- **DJB2** — padrao do sistema interativo
- **FNV1A** — alternativa nos experimentos automaticos

Resultados comparativos em `testes/resultados.csv`.

## Experimentos

A opcao 5 executa, para cada cenario (1.000 / 10.000 / 100.000 registros) e cada funcao hash:

1. Carga dos dados positivos
2. **Tempo sem Bloom** — busca direta na Hash (positivos + negativos)
3. **Tempo com Bloom** — fluxo RF02 completo
4. Consultas evitadas, falsos positivos e colisoes medias

CSV gerado: `testes/resultados.csv`

### Perguntas do enunciado (orientacao)

1. **Bloom reduziu consultas na Hash?** Compare `consultas_evitadas_bloom` com `total_consultas`.
2. **Impacto do tamanho do vetor?** Observe `bloom_bits` crescendo proporcionalmente a `registros`.
3. **Numero de funcoes hash alterou precisao?** `bloom_k` e derivado de n e p; compare taxas de FP observadas.
4. **Cenario mais vantajoso?** Maior ganho relativo tipicamente em 100.000 registros com muitas consultas negativas.

## Estrutura do projeto

```
projeto_ed2/
├── src/          hash, bloom, stats, utils, main
├── data/         usuarios.txt
├── testes/       gerador e arquivos de benchmark
├── bin/          executaveis
├── Makefile
└── README.md
```

## Referencias sugeridas para o relatorio

- Bloom, B. H. (1970). Space/time trade-offs in hash coding with allowable errors.
- Knuth, D. E. The Art of Computer Programming, Vol. 3 — Hashing.
- Kirsch, A.; Mitzenmacher, M. Less Hashing, Same Performance (double hashing no Bloom).
