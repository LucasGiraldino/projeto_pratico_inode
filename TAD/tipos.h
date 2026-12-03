#ifndef TIPOS_H
#define TIPOS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/mman.h>

#define MAX_NAME_LEN 32
#define MAX_PATH_LEN 512
#define MAX_USER_LEN 16
#define MAX_GROUP_LEN 16
#define MAX_ENTRIES_PER_DIR_BLOCK 10  /* Máximo 10 entradas por bloco de diretório */

#define NUM_DIRECT_PTRS 5             /* 5 ponteiros diretos no inode principal */
#define NUM_EXT_PTRS 5                /* 5 ponteiros em cada inode de extensão */

#define DEFAULT_NUM_BLOCKS 1000       /* Padrão de 1000 blocos conforme enunciado */
#define DEFAULT_BLOCK_SIZE 10         /* 10 bytes conforme o texto */

/* Tipos de blocos no disco (Figura A do PDF) */
#define BLOCK_TYPE_FREE  'F'          /* Bloco Livre (Free) */
#define BLOCK_TYPE_BAD   'B'          /* Bloco Defeituoso (Bad) */
#define BLOCK_TYPE_INODE 'I'          /* Inode (Principal ou Extensão) */
#define BLOCK_TYPE_DATA  'A'          /* Bloco de Arquivo (regular ou diretório) */

/* Tipos Lógicos de Inode (Definidos via constantes com #define, sem o uso de enum) */
#define INODE_TYPE_FILE    0          /* Arquivo Regular '-' */
#define INODE_TYPE_DIR     1          /* Diretório 'd' */
#define INODE_TYPE_SYMLINK 2          /* Link Simbólico 'l' */
#define INODE_TYPE_EXT     3          /* Inode de Extensão / Indireto */

typedef int InodeType;

/* Entrada de Diretório (Figura B do PDF) - Atributos em Português */
struct DirEntry {
    char nome[MAX_NAME_LEN];          /* Nome do arquivo ou subdiretório */
    int bloco_inode;                  /* Ponteiro para o número do bloco do inode */
};

/* Bloco de Dados de Diretório (armazena no máximo 10 entradas) */
struct DirBlock {
    int qtd_entradas;                 /* Quantidade atual de entradas (<= 10) */
    struct DirEntry entradas[MAX_ENTRIES_PER_DIR_BLOCK];
};

/* Inode de Extensão (Inode Indireto com 5 ponteiros) */
struct ExtInode {
    int ponteiros[NUM_EXT_PTRS];      /* 5 ponteiros para blocos de dados ou sub-extensões */
};

/* Inode Principal (Figura C do PDF) - Mantido conforme solicitação */
struct Inode {
    /* Header de Atributos */
    char permissions[11];             /* 10 caracteres: ex: "-rwxr-xr-x" ou "drwxr-xr-x" + '\0' */
    char date[12];                    /* Data: ex "04/09/2026" */
    char time[10];                    /* Hora: ex "13:30:00" */
    int size_bytes;                   /* Tamanho em bytes */
    char owner[MAX_USER_LEN];         /* Nome do usuário dono */
    char group[MAX_GROUP_LEN];        /* Nome do grupo */
    int hard_links;                   /* Contador de links físicos */
    
    int type;                         /* Tipo: Arquivo (0), Diretório (1), Link Simbólico (2) */
    char symlink_target[MAX_PATH_LEN];/* Caso seja link simbólico: caminho alvo */

    /* 8 Ponteiros de Alocação:
     * 0 a 4: Alocação Direta (5 primeiros)
     * 5: Alocação Simples Indireta (6º ponteiro)
     * 6: Alocação Dupla Indireta (7º ponteiro)
     * 7: Alocação Tripla Indireta (8º ponteiro)
     */
    int direct[NUM_DIRECT_PTRS];
    int single_indirect;
    int double_indirect;
    int triple_indirect;
};

/* Estrutura de um Bloco Físico no Disco - Atributos em Português */
struct DiskBlock {
    char tipo;                        /* 'F', 'B', 'I', 'A' */
    int numero_bloco;                 /* Índice do bloco */
    
    /* Conteúdo armazenado no bloco */
    struct Inode inode_data;          /* Quando tipo == 'I' e for Inode Principal */
    struct ExtInode ext_inode;        /* Quando tipo == 'I' e for Inode de Extensão */
    struct DirBlock dir_data;         /* Quando tipo == 'A' e for bloco de diretório */
    char dados_brutos[1024];          /* Dados brutos / simulação de arquivo regular */
};

/* Pilha para Gerenciamento de Blocos Livres (Requisito b do PDF) - Atributos em Português */
struct FreeStack {
    int topo;                         /* Índice do elemento no topo da pilha */
    int capacidade;                   /* Capacidade máxima */
    int itens[5000];                  /* Array de índices de blocos livres */
};

/* Estado Global do Sistema de Arquivos (Alocado em memória compartilhada via mmap) */
struct FileSystem {
    int total_blocos;                 /* Quantidade de blocos do disco */
    int tam_bloco;                    /* Tamanho em bytes de cada bloco */
    int bloco_inode_raiz;             /* Número do bloco do inode raiz '/' */
    int bloco_inode_atual;            /* Inode do diretório corrente */
    char caminho_atual[MAX_PATH_LEN]; /* Caminho absoluto corrente */
    
    struct FreeStack pilha_livres;    /* Pilha de blocos livres */
    struct DiskBlock blocos[5000];    /* Vetor de blocos em disco */
};

#endif /* TIPOS_H */
