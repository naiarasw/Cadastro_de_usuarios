# Instruções de Uso — Sistema Hash + Bloom Filter

Trabalho Final de Estruturas de Dados II  
Sistema de Verificação de Cadastro de Usuários

---

## 1. Pré-requisitos

Antes de compilar, verifique se o compilador GCC está instalado:

```bat
gcc --version
```

Se o comando não for reconhecido, instale o **MinGW-w64** ou use o terminal do **MSYS2** / **Git Bash**.

Opcional (Linux/Git Bash):

```bash
make --version
```

---

## 2. Obter o projeto

Clone ou copie a pasta do projeto para sua máquina. A estrutura esperada é:

```
projeto_ed2/
├── src/              Código-fonte (.c e .h)
├── data/             Arquivo inicial usuarios.txt
├── testes/           Gerador e arquivos de benchmark
├── bin/              Executáveis (gerado após compilar)
├── build.bat         Script de compilação (Windows)
├── gerar-dados.bat   Script para gerar dados de teste (Windows)
├── Makefile          Compilação (Linux/Git Bash)
├── README.md         Documentação técnica
└── INSTRUCOES.md     Este arquivo
```

Abra o terminal na pasta raiz do projeto:

```bat
cd C:\Users\Josy\projeto_ed2
```

*(Ajuste o caminho conforme a localização na sua máquina.)*

---

## 3. Compilar o programa

### Windows (CMD ou PowerShell)

```bat
build.bat
```

### Compilação manual (qualquer sistema)

```bat
gcc -Wall -Wextra -std=c99 -O2 -Isrc -o bin/sistema_usuarios.exe src/main.c src/hash.c src/bloom.c src/stats.c src/utils.c -lm
```

No Linux, troque a saída para `bin/sistema_usuarios` (sem `.exe`).

### Linux / Git Bash / MSYS

```bash
make
```

Se a compilação for bem-sucedida, o executável estará em:

- Windows: `bin\sistema_usuarios.exe`
- Linux: `bin/sistema_usuarios`

---

## 4. Executar o programa

### Windows

```bat
bin\sistema_usuarios.exe
```

### Linux / Git Bash

```bash
bin/sistema_usuarios
```

Ou, se tiver Make:

```bash
make run
```

### Carregamento automático

Ao iniciar, o sistema tenta carregar o arquivo `data\usuarios.txt`.  
Se o arquivo existir e contiver identificadores, eles já entram no Filtro de Bloom e na Tabela Hash.

Por padrão o arquivo vem **vazio**, então nenhum usuário é carregado no início.  
Para pré-carregar usuários, adicione um identificador por linha, por exemplo:

```
joao123
maria98
pedro45
```

---

## 5. Menu principal

Após executar, use as opções numéricas:

| Opção | Função | Descrição |
|-------|--------|-----------|
| **1** | INSERIR | Cadastra um novo usuário (Bloom + Hash) |
| **2** | CONSULTAR | Verifica se o usuário existe (Bloom → Hash) |
| **3** | ESTATÍSTICAS | Exibe métricas de desempenho (RF03) |
| **4** | LOTE | Carrega usuários a partir de um arquivo texto |
| **5** | EXPERIMENTOS | Roda benchmarks automáticos (1k, 10k, 100k) |
| **0** | SAIR | Encerra o programa |

---

## 6. Exemplos de uso

### Inserir usuário (RF01)

```
Opcao: 1
Informe o identificador: novouser1
Usuario 'novouser1' cadastrado com sucesso.
```

### Consultar usuário (RF02)

Fluxo interno:

1. Consulta o Filtro de Bloom  
2. Se **não existe** no Bloom → retorna imediatamente  
3. Se **possivelmente existe** → consulta a Tabela Hash  
4. Informa o resultado final  

```
Opcao: 2
Informe o identificador: novouser1
CONSULTAR novouser1
-> Usuario encontrado

Opcao: 2
Informe o identificador: ana777
CONSULTAR ana777
-> Usuario inexistente
```

> O exemplo acima assume que `novouser1` foi cadastrado antes (RF01) ou carregado de um arquivo. Como `data\usuarios.txt` vem vazio, qualquer consulta antes de inserir/carregar retornará "Usuario inexistente".

### Ver estatísticas (RF03)

```
Opcao: 3
```

Exibe:

- Quantidade de elementos armazenados  
- Total de consultas realizadas  
- Consultas evitadas pelo Bloom  
- Falsos positivos e taxa percentual  
- Tempo médio de consulta  
- Configuração da Hash e do Bloom  

### Inserir em lote (RF04)

```
Opcao: 4
Informe o caminho do arquivo: data\usuarios.txt
Lote concluido: X inseridos, Y duplicados, Z ignorados.
```

**Formato do arquivo:** um identificador por linha.

```
joao123
maria98
pedro45
```

- Linhas vazias são ignoradas  
- Linhas que começam com `#` são ignoradas (comentários)  

---

## 7. Gerar dados para experimentos

A opção **5** do menu exige arquivos de teste na pasta `testes\`.

### Windows

```bat
gerar-dados.bat
```

### Linux / Git Bash

```bash
make gerar-dados
```

Arquivos gerados:

| Arquivo | Conteúdo |
|---------|----------|
| `testes/dados_1000.txt` | 1.000 IDs válidos |
| `testes/dados_10000.txt` | 10.000 IDs válidos |
| `testes/dados_100000.txt` | 100.000 IDs válidos |
| `testes/negativos_*.txt` | IDs que **não** estão nos dados (para medir falsos positivos) |

**Formato de cada ID:** 8 letras minúsculas + 3 dígitos  

Exemplo: `islaifda122`, `djskalsa297`

---

## 8. Rodar experimentos (Parte 3)

1. Gere os dados (passo 7)  
2. Execute o programa  
3. Escolha a opção **5**  

O sistema irá:

- Testar cenários de 1.000, 10.000 e 100.000 registros  
- Comparar tempo **sem Bloom** e **com Bloom**  
- Comparar funções hash **DJB2** e **FNV1A** (bônus)  
- Medir falsos positivos e colisões médias  

Resultados exibidos no terminal e salvos em:

```
testes/resultados.csv
```

Use esse CSV para montar tabelas e gráficos no relatório.

---

## 9. Solução de problemas

### `gcc` não é reconhecido

Instale MinGW-w64 ou MSYS2 e adicione `C:\mingw64\bin` ao PATH do Windows.

### Erro ao compilar

Confirme que está na pasta raiz do projeto e que a pasta `src\` existe.

### Opção 5 diz que arquivos não foram encontrados

Execute primeiro:

```bat
gerar-dados.bat
```

### Pasta `bin` não existe

O script `build.bat` cria automaticamente. Ou crie manualmente:

```bat
mkdir bin
```

---

## 10. Limpar arquivos compilados

### Windows

Apague manualmente `bin\sistema_usuarios.exe` e `bin\gerar_dados.exe`.

### Linux / Git Bash

```bash
make clean
```

---

## 11. Referência rápida de comandos (Windows)

```bat
cd C:\Users\Josy\projeto_ed2
build.bat
gerar-dados.bat
bin\sistema_usuarios.exe
```

---

## 12. Entregáveis do trabalho

| Item | Arquivo / ação |
|------|----------------|
| Código-fonte | Pasta `src/` |
| Instruções | Este arquivo + `README.md` |
| Relatório | `relatorio.pdf` (3–5 páginas, redigido pelo grupo) |
| Dados experimentais | `testes/resultados.csv` (gerado pela opção 5) |
| Apresentação | Demonstração remota do menu e experimentos |

Para o relatório, inclua: como obter, compilar e executar (seções 2–4 deste documento), análise dos resultados do CSV e referências bibliográficas.
