/*
 * bicicletas.c - Gestao da frota de bicicletas.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "bicicletas.h"
#include "utils.h"

/* Coloca a loja vazia (sem memoria reservada) */
void iniciarLoja(Loja *loja)
{
    int i = 0;

    loja->bikes = NULL;
    loja->numBikes = 0;
    loja->capBikes = 0;
    loja->alugueres = NULL;
    loja->numAlugueres = 0;
    loja->capAlugueres = 0;
    loja->proximoNumAluguer = 1;
    /* tarifario a zeros ate ser lido de ficheiro */
    for (i = 0; i < NUM_TIPOS; i++) {
        loja->tarifas[i].precoHora = 0.0f;
        loja->tarifas[i].precoDia = 0.0f;
    }
}

/* Liberta a memoria dinamica da loja */
void libertarLoja(Loja *loja)
{
    free(loja->bikes);
    free(loja->alugueres);
    iniciarLoja(loja);
}

/* Devolve o nome de um tipo de bicicleta */
const char *nomeTipo(int tipo)
{
    switch (tipo) {
    case TIPO_BTT:      return "BTT";
    case TIPO_ESTRADA:  return "ESTRADA";
    case TIPO_ELETRICA: return "ELETRICA";
    case TIPO_INFANTIL: return "INFANTIL";
    default:            return "?";
    }
}

/* Devolve o tipo com o nome dado, ou TIPO_INVALIDO se nao existir */
int tipoPorNome(const char *nome)
{
    int i = 0;

    /* comparar o nome com o de cada tipo conhecido */
    for (i = 0; i < NUM_TIPOS; i++) {
        if (strcmp(nome, nomeTipo(i)) == 0)
            return i;
    }
    return TIPO_INVALIDO;
}

/* Devolve a descricao de um estado de bicicleta */
const char *nomeEstado(char estado)
{
    switch (estado) {
    case ESTADO_DISPONIVEL: return "Disponivel";
    case ESTADO_ALUGADA:    return "Alugada";
    case ESTADO_MANUTENCAO: return "Manutencao";
    default:                return "?";
    }
}

/* Devolve a descricao de um motivo de manutencao */
const char *nomeMotivo(char motivo)
{
    switch (motivo) {
    case MOTIVO_AVARIA:  return "Avaria";
    case MOTIVO_REVISAO: return "Revisao";
    case MOTIVO_OUTRO:   return "Outro";
    default:             return "-";
    }
}

/* Mostra os tipos de bicicleta e pede ao utilizador que escolha um */
int lerTipo(void)
{
    int i = 0;

    /* mostrar os tipos numerados a partir de 1 */
    for (i = 0; i < NUM_TIPOS; i++)
        printf("  %d - %s\n", i + 1, nomeTipo(i));
    return lerInteiro("Tipo de bicicleta: ", 1, NUM_TIPOS) - 1;
}

/* Conta as bicicletas que estao num dado estado */
int contarEstado(const Loja *loja, char estado)
{
    int i = 0, total = 0;

    for (i = 0; i < loja->numBikes; i++) {
        if (loja->bikes[i].estado == estado)
            total++;
    }
    return total;
}

/* Procura uma bicicleta pelo id; devolve NULL se nao existir */
Bicicleta *procurarBike(Loja *loja, int id)
{
    int i = 0;

    for (i = 0; i < loja->numBikes; i++) {
        if (loja->bikes[i].id == id)
            return &loja->bikes[i];
    }
    return NULL;
}

/* Acrescenta uma bicicleta ao vetor dinamico (aumentando-o se necessario).
   Devolve o endereco da nova bicicleta, ou NULL se faltar memoria. */
Bicicleta *adicionarBike(Loja *loja, int id, int tipo, char estado, time_t data)
{
    Bicicleta *novo = NULL;
    Bicicleta *b = NULL;

    /* vetor cheio: pedir mais um bloco de posicoes */
    if (loja->numBikes == loja->capBikes) {
        novo = realloc(loja->bikes,
                       (loja->capBikes + BLOCO_MEMORIA) * sizeof(Bicicleta));
        if (novo == NULL)
            return NULL;
        loja->bikes = novo;
        loja->capBikes += BLOCO_MEMORIA;
    }

    b = &loja->bikes[loja->numBikes];
    /* limpar a estrutura toda (inclui os bytes de alinhamento que vao
       ser gravados no ficheiro binario) */
    memset(b, 0, sizeof(Bicicleta));
    b->id = id;
    b->tipo = tipo;
    b->estado = estado;
    /* a frota inicial nao indica o motivo: assume-se "outro" */
    b->motivo = (estado == ESTADO_MANUTENCAO) ? MOTIVO_OUTRO : MOTIVO_NENHUM;
    b->dataEstado = data;
    loja->numBikes++;
    return b;
}

/* Pede o id de uma bicicleta e devolve-a; NULL (com aviso) se nao existir */
static Bicicleta *pedirBike(Loja *loja)
{
    int id = lerInteiro("Numero da bicicleta: ", 1, INT_MAX);
    Bicicleta *b = procurarBike(loja, id);

    if (b == NULL)
        printf("Nao existe nenhuma bicicleta com o numero %d.\n", id);
    return b;
}

/* Funcionalidade 9: marca uma bicicleta para manutencao, com motivo */
void marcarManutencao(Loja *loja)
{
    Bicicleta *b = NULL;

    printf("\n--- Marcar bicicleta para manutencao ---\n");
    b = pedirBike(loja);
    if (b == NULL)
        return;
    /* so uma bicicleta disponivel (na loja) pode ir para manutencao */
    if (b->estado != ESTADO_DISPONIVEL) {
        printf("A bicicleta %d nao pode ir para manutencao (estado: %s).\n",
               b->id, nomeEstado(b->estado));
        return;
    }
    b->motivo = lerOpcaoChar("Motivo - (a)varia, (r)evisao periodica, (o)utro: ",
                             MOTIVOS_VALIDOS);
    b->estado = ESTADO_MANUTENCAO;
    b->dataEstado = time(NULL);
    printf("Bicicleta %d em MANUTENCAO (%s).\n", b->id, nomeMotivo(b->motivo));
}

/* Funcionalidade 9: reverte a marcacao de manutencao */
void reverterManutencao(Loja *loja)
{
    Bicicleta *b = NULL;

    printf("\n--- Terminar/reverter manutencao ---\n");
    b = pedirBike(loja);
    if (b == NULL)
        return;
    if (b->estado != ESTADO_MANUTENCAO) {
        printf("A bicicleta %d nao esta em manutencao.\n", b->id);
        return;
    }
    b->estado = ESTADO_DISPONIVEL;
    b->motivo = MOTIVO_NENHUM;
    b->dataEstado = time(NULL);
    printf("Bicicleta %d passou a DISPONIVEL.\n", b->id);
}
