CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -Isrc
LDFLAGS = -lm

SRC_DIR = src
TEST_DIR = testes
BIN_DIR = bin

# Deteccao de SO: comandos que diferem entre Windows (cmd.exe) e Linux/macOS.
ifeq ($(OS),Windows_NT)
    EXEEXT := .exe
    RM := del /Q
    RUNPREFIX :=
    # Converte / em \ para comandos do cmd.exe (del).
    FixPath = $(subst /,\,$1)
    # mkdir do cmd.exe falha se a pasta existe; protege com "if not exist".
    MKDIR = if not exist "$(call FixPath,$1)" mkdir "$(call FixPath,$1)"
else
    EXEEXT :=
    RM := rm -f
    RUNPREFIX := ./
    FixPath = $1
    MKDIR = mkdir -p "$1"
endif

MAIN_SRC = $(SRC_DIR)/main.c $(SRC_DIR)/hash.c $(SRC_DIR)/bloom.c \
           $(SRC_DIR)/stats.c $(SRC_DIR)/utils.c
GERADOR_SRC = $(TEST_DIR)/gerar_dados.c

TARGET = $(BIN_DIR)/sistema_usuarios$(EXEEXT)
GERADOR = $(BIN_DIR)/gerar_dados$(EXEEXT)

.PHONY: all run gerar-dados clean dirs

all: dirs $(TARGET)

dirs:
	@$(call MKDIR,$(BIN_DIR))
	@$(call MKDIR,$(TEST_DIR))
	@$(call MKDIR,data)

$(TARGET): $(MAIN_SRC) $(SRC_DIR)/hash.h $(SRC_DIR)/bloom.h $(SRC_DIR)/stats.h $(SRC_DIR)/utils.h
	$(CC) $(CFLAGS) -o $(TARGET) $(MAIN_SRC) $(LDFLAGS)

$(GERADOR): dirs $(GERADOR_SRC)
	$(CC) $(CFLAGS) -o $(GERADOR) $(GERADOR_SRC) $(LDFLAGS)

gerar-dados: $(GERADOR)
	$(RUNPREFIX)$(GERADOR)

run: all
	$(RUNPREFIX)$(TARGET)

clean:
	-$(RM) $(call FixPath,$(BIN_DIR)/sistema_usuarios.exe)
	-$(RM) $(call FixPath,$(BIN_DIR)/gerar_dados.exe)
	-$(RM) $(call FixPath,$(BIN_DIR)/sistema_usuarios)
	-$(RM) $(call FixPath,$(BIN_DIR)/gerar_dados)
