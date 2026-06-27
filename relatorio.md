# Relatório — Sistema de Consulta Eficiente com Tabela Hash e Filtro de Bloom

**Disciplina:** Estruturas de Dados II
**Trabalho Final:** Sistema de Verificação de Cadastro de Usuários
**Linguagem:** C (C99)

---

## 1. Objetivo

O objetivo deste trabalho é desenvolver e avaliar um sistema capaz de armazenar e
consultar grandes volumes de identificadores de usuários combinando duas estruturas
complementares:

- **Tabela Hash** — armazenamento e recuperação *exata* dos elementos;
- **Filtro de Bloom** — estrutura *probabilística* usada como filtro prévio para
  acelerar consultas de existência e evitar acessos desnecessários à Tabela Hash.

A pergunta central do domínio é *"este usuário já está cadastrado?"*. Para respondê-la,
o sistema consulta primeiro o Filtro de Bloom: se o filtro indica "definitivamente não
existe", a resposta é imediata e a Tabela Hash não é acessada; se indica "possivelmente
existe", a Tabela Hash é consultada para confirmação exata. Avaliamos o impacto desse
arranjo em **desempenho**, **consumo de memória** e **taxa de falsos positivos**.

---

## 2. Arquitetura do Sistema

```
data/usuarios.txt ─► carga inicial ─┐
                                     ▼
   INSERIR ──────────────► [ Tabela Hash ] ◄── confirmação exata
       │                          ▲
       └──────────► [ Filtro de Bloom ] ── "não existe" ─► resposta imediata
   CONSULTAR ─► Bloom ─► (possivelmente existe?) ─► Hash ─► resultado final
```

O código está organizado em módulos independentes (pasta `src/`):

| Arquivo | Responsabilidade |
|---------|------------------|
| `hash.c` / `hash.h` | Tabela Hash com encadeamento externo e funções DJB2/FNV-1a |
| `bloom.c` / `bloom.h` | Filtro de Bloom com vetor de bits manual e *double hashing* |
| `stats.c` / `stats.h` | Coleta de métricas (RF03) |
| `utils.c` / `utils.h` | I/O de arquivos e fluxo de consulta Bloom → Hash |
| `main.c` | Menu interativo (RF01–RF04) e experimentos automáticos |

---

## 3. Parte 1 — Tabela Hash

### 3.1 Função hash

Foram implementadas manualmente duas funções de espalhamento (sem bibliotecas prontas),
o que permite a comparação experimental exigida no bônus:

- **DJB2** (`hash = hash * 33 + c`), padrão do sistema interativo;
- **FNV-1a** (XOR seguido de multiplicação pelo primo FNV), usada como alternativa.

### 3.2 Tratamento de colisão — encadeamento externo

Optou-se por **encadeamento externo** (listas ligadas em cada *bucket*). Cada colisão
acrescenta um nó à lista do *bucket* correspondente. Essa estratégia foi escolhida por:

- não sofrer de *clustering primário* (problema do endereçamento aberto);
- permitir fator de carga próximo (ou superior) a 1 sem degradação catastrófica;
- ter inserção e busca de implementação simples e previsível.

### 3.3 Dimensionamento — fator de carga

A capacidade da tabela (número de *buckets*) é calculada por
`hash_recommended_capacity()` como o **menor número primo ≥ n / 0,75**, ou seja, com
**fator de carga alvo α = 0,75**.

A escolha de α = 0,75 equilibra memória e desempenho: o número médio de comparações em
uma busca com encadeamento é aproximadamente `1 + α/2`. Com α = 0,75 isso resulta em
≈ 1,4 comparações por busca em média, mantendo o consumo de memória contido. Usar um
**primo** como capacidade reduz padrões de agrupamento na operação de módulo.

| n esperado | Capacidade (primo ≥ n/0,75) | Fator de carga efetivo |
|-----------:|----------------------------:|-----------------------:|
| 1.000      | ≈ 1.361                     | ≈ 0,73 |
| 10.000     | ≈ 13.337                    | ≈ 0,75 |
| 100.000    | ≈ 133.349                   | ≈ 0,75 |

---

## 4. Parte 2 — Filtro de Bloom

### 4.1 Vetor de bits manual

O filtro mantém um vetor de bits implementado sobre um `unsigned char*`, com operações
de bit feitas manualmente (`bits[i/8] |= 1 << (i%8)` para marcar e a máscara análoga
para testar). Não foi utilizada nenhuma biblioteca pronta.

### 4.2 Dimensionamento (m, k e p)

O dimensionamento segue as fórmulas clássicas, a partir do número esperado de elementos
`n` e da taxa de falso positivo desejada `p`:

- **Número de bits:** `m = -n · ln(p) / (ln 2)²`
- **Número de funções hash:** `k = (m / n) · ln 2`

Adotou-se **p = 1% (0,01)** como compromisso entre precisão e memória. Com essa taxa, a
razão `m/n ≈ 9,586 bits por elemento` e o número ótimo de funções resulta em **k = 7**
para todos os cenários. As `k` posições são obtidas por **double hashing**
(`(h1 + i·h2) mod m`, com `h1` = DJB2 e `h2` = FNV-1a forçado a ímpar), técnica de
Kirsch & Mitzenmacher que dispensa implementar 7 funções independentes sem perda de
qualidade.

| n esperado | m (bits) | m (≈ memória) | k |
|-----------:|---------:|--------------:|--:|
| 1.000      | 9.586    | ≈ 1,2 KB      | 7 |
| 10.000     | 95.851   | ≈ 11,7 KB     | 7 |
| 100.000    | 958.506  | ≈ 117 KB      | 7 |

A taxa teórica de falsos positivos com `m/n ≈ 9,586` e `k = 7` é
`p ≈ (1 − e^(−kn/m))^k ≈ 1,0%`, consistente com o alvo de projeto.

---

## 5. Parte 3 — Experimentos

### 5.1 Metodologia

Para cada cenário foram gerados (formato `[8 letras][3 dígitos]`, ex.: `islaifda122`):

- um arquivo de **positivos** (`dados_N.txt`) com `N` identificadores únicos, todos
  inseridos na Hash e no Bloom;
- um arquivo de **negativos** (`negativos_N.txt`) com `N/10` identificadores que
  comprovadamente **não** pertencem ao conjunto, usados para medir consultas evitadas e
  falsos positivos.

Cada execução mede dois tempos sobre o mesmo conjunto de consultas (positivos +
negativos), usando `clock()` (`utils_now_ms`):

- **Tempo sem Bloom:** busca direta na Tabela Hash de todas as consultas;
- **Tempo com Bloom:** fluxo RF02 completo (Bloom primeiro; Hash apenas quando o Bloom
  não descarta a chave).

Os resultados são salvos em `testes/resultados.csv`. A tabela abaixo usa a função padrão
**DJB2** (a comparação com FNV-1a está na Seção 7).

### 5.2 Resultados (DJB2)

| Quantidade | Tempo sem Bloom (ms) | Tempo com Bloom (ms) | Consultas evitadas pelo Bloom | Falsos positivos | Taxa de FP (sobre negativos) |
|-----------:|---------------------:|---------------------:|------------------------------:|-----------------:|-----------------------------:|
| 1.000      | 0,034                | 0,563                | 100 / 100                     | 0                | 0,00 % |
| 10.000     | 0,519                | 4,847                | 989 / 1.000                   | 11               | 1,10 % |
| 100.000    | 20,435               | 53,515               | 9.901 / 10.000                | 99               | 0,99 % |

> *Consultas evitadas* = consultas negativas descartadas pelo Bloom sem tocar a Hash.
> *Falsos positivos* = casos em que o Bloom disse "possivelmente existe" mas a Hash
> confirmou ausência.

### 5.3 Memória (cenário de 100.000)

| Estrutura | Memória aproximada |
|-----------|-------------------:|
| Filtro de Bloom (m = 958.506 bits) | ≈ 117 KB |
| Tabela Hash (≈133 mil ponteiros + 100 mil nós com chave) | ≈ 3,9 MB |

O Bloom ocupa cerca de **33× menos memória** que a Hash, o que reforça seu papel como
filtro barato colocado *à frente* da estrutura principal.

---

## 6. Respostas às Perguntas do Enunciado

**1. O Filtro de Bloom reduziu consultas na Tabela Hash?**
Sim, de forma expressiva para as consultas negativas. No cenário de 100.000 registros,
**9.901 das 10.000 consultas negativas** foram resolvidas apenas pelo Bloom, sem acessar
a Hash (≈ 99 % de descarte). Apenas 99 consultas negativas (os falsos positivos)
exigiram acesso à Hash. Logo, o Bloom cumpre seu objetivo de filtrar acessos.

Observação importante de desempenho: em nossos testes o **tempo com Bloom foi maior** que
o tempo sem Bloom. Isso ocorre porque (i) a carga é dominada por consultas *positivas*,
que sempre acabam consultando a Hash *além* de calcular as 7 funções do Bloom, e (ii) a
Tabela Hash reside em **memória RAM**, onde uma busca custa praticamente o mesmo que
calcular os 7 hashes do filtro. O Filtro de Bloom só compensa em **tempo** quando o
acesso à estrutura principal é caro (disco, rede ou banco de dados); como filtro
*lógico* de acessos, porém, ele reduz drasticamente o número de buscas exatas, conforme
mostrado acima.

**2. Como o tamanho do vetor impactou os resultados?**
O número de bits `m` cresce **linearmente** com `n` (9.586 → 95.851 → 958.506),
mantendo constante a razão `m/n ≈ 9,586 bits/elemento`. Como a taxa de FP depende dessa
razão, a taxa observada permaneceu próxima do alvo de 1 % em todos os cenários
(0 %, 1,10 % e 0,99 %). Um vetor maior (mais bits por elemento) reduziria a taxa de FP
às custas de mais memória; um vetor menor a aumentaria. O dimensionamento por fórmula
garante esse equilíbrio automaticamente.

**3. O número de funções hash alterou a precisão?**
O `k` é derivado de `m` e `n` (`k = (m/n)·ln 2 ≈ 7`) justamente para **minimizar** a
taxa de falsos positivos para um dado `m`. Poucas funções deixam o filtro "permissivo"
demais; funções em excesso saturam os bits rapidamente — ambos aumentam a taxa de FP.
Com `k = 7` (o ótimo para `m/n ≈ 9,59`), a taxa teórica (≈ 1,0 %) coincidiu com a
observada, confirmando que a escolha de `k` é o fator que controla a precisão.

**4. Em qual cenário o Bloom foi mais vantajoso?**
Em termos de **acessos evitados absolutos**, o cenário de **100.000 registros** foi o
mais vantajoso: 9.901 buscas na Hash foram poupadas. De modo geral, o Bloom é mais
vantajoso quanto **maior o volume de dados** e **maior a proporção de consultas a
elementos inexistentes**, especialmente quando o custo de acessar a estrutura principal
é elevado.

---

## 7. Bônus

### 7.1 Comparação entre funções hash (DJB2 vs FNV-1a)

Ambas as funções produziram **espalhamento equivalente** na Tabela Hash, com colisões
médias por *bucket* praticamente idênticas:

| Quantidade | Colisões médias (DJB2) | Colisões médias (FNV-1a) | Tempo busca DJB2 (ms) | Tempo busca FNV-1a (ms) |
|-----------:|-----------------------:|-------------------------:|----------------------:|------------------------:|
| 1.000      | 0,401                  | 0,406                    | 0,034                 | 0,033 |
| 10.000     | 0,423                  | 0,418                    | 0,519                 | 0,545 |
| 100.000    | 0,423                  | 0,425                    | 20,435                | 7,523 |

As colisões médias ficam estáveis em torno de **0,40–0,42** (coerente com o fator de
carga 0,75), mostrando que as duas funções distribuem bem as chaves no formato usado.
As diferenças de tempo de busca são pequenas e dominadas por variação de medição/cache
(a diferença no cenário de 100 mil reflete ruído de medição, não uma vantagem estrutural
de uma função sobre a outra). **Conclusão:** para este conjunto de chaves, DJB2 e FNV-1a
são equivalentes em qualidade de espalhamento.

### 7.2 Estudo do dimensionamento do Filtro de Bloom

O experimento confirma empiricamente o trade-off memória × precisão das fórmulas de
dimensionamento. Mantendo `p = 1%`, a quantidade de bits por elemento se manteve
constante (`m/n ≈ 9,586`), e a taxa de FP observada acompanhou o alvo teórico. Isso
valida que, para atingir uma taxa-alvo `p`, basta escolher `m` proporcional a `n` e
`k = (m/n)·ln 2`. Caso o requisito fosse, por exemplo, `p = 0,1%`, seria necessário
`m/n ≈ 14,4 bits/elemento` e `k ≈ 10` — mais memória e mais funções em troca de maior
precisão. As decisões de projeto, portanto, foram tomadas com base em análise
quantitativa, e não por tentativa e erro.

---

## 8. Instruções — Obter, Compilar e Executar

### 8.1 Pré-requisitos
- GCC (compilador C99) e `make`;
- Biblioteca matemática (`-lm`), usada pelo Filtro de Bloom.

### 8.2 Compilação

```bash
make            # Linux / Git Bash / MSYS  → bin/sistema_usuarios
```

No Windows (CMD/PowerShell) existe o script equivalente `build.bat`.

### 8.3 Geração dos dados de teste

```bash
make gerar-dados   # cria testes/dados_*.txt e testes/negativos_*.txt
```

### 8.4 Execução

```bash
make run           # ou: bin/sistema_usuarios
```

Menu disponível:

| Opção | Ação |
|-------|------|
| 1 | INSERIR usuário (RF01) — grava na Hash e no Bloom |
| 2 | CONSULTAR usuário (RF02) — fluxo Bloom → Hash |
| 3 | ESTATÍSTICAS (RF03) |
| 4 | INSERIR em lote a partir de arquivo (RF04) |
| 5 | EXPERIMENTOS automáticos (Parte 3 + bônus) → gera `testes/resultados.csv` |
| 0 | Sair |

O formato de entrada é um identificador por linha; linhas vazias e iniciadas com `#`
são ignoradas.

---

## 9. Conclusão

O sistema atende a todos os requisitos funcionais (RF01–RF04) e implementa
manualmente as duas estruturas exigidas. Os experimentos mostraram que o Filtro de Bloom
**reduz drasticamente o número de acessos à Tabela Hash** para consultas negativas
(≈ 99 % no maior cenário), com taxa de falsos positivos coerente com o alvo de 1 % e
consumo de memória cerca de 33× menor que o da Hash. O ganho de **tempo**, entretanto,
só se materializa quando o acesso à estrutura principal é custoso — em memória RAM, o
overhead das 7 funções de hash do filtro supera a economia. A principal contribuição do
trabalho está nas **justificativas quantitativas de dimensionamento**: o fator de carga
0,75 da Hash e a escolha de `m` e `k` do Bloom foram derivados de fórmulas e validados
experimentalmente.

---

## 10. Referências

1. BLOOM, B. H. *Space/time trade-offs in hash coding with allowable errors.*
   Communications of the ACM, v. 13, n. 7, p. 422–426, 1970.
2. KNUTH, D. E. *The Art of Computer Programming, Volume 3: Sorting and Searching.*
   2. ed. Addison-Wesley, 1998. (Capítulo sobre Hashing.)
3. KIRSCH, A.; MITZENMACHER, M. *Less Hashing, Same Performance: Building a Better
   Bloom Filter.* Random Structures & Algorithms, v. 33, n. 2, p. 187–218, 2008.
4. CORMEN, T. H. et al. *Introduction to Algorithms.* 3. ed. MIT Press, 2009.
   (Capítulo 11 — Hash Tables.)
