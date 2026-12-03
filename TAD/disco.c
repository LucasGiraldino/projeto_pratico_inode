#include "disco.h"

/* Implementação da Pilha de Blocos Livres */
void stack_init(struct FreeStack *s, int capacidade) {
    s->topo = -1;
    s->capacidade = capacidade;
}

int stack_push(struct FreeStack *s, int block_num) {
    int status = 0;
    if (s->topo >= s->capacidade - 1) {
        status = -1; /* Pilha cheia */
    } else {
        s->topo++;
        s->itens[s->topo] = block_num;
    }
    return status;
}

int stack_pop(struct FreeStack *s) {
    int elemento = -1;
    if (s->topo >= 0) {
        elemento = s->itens[s->topo];
        s->topo--;
    }
    return elemento;
}

int stack_size(const struct FreeStack *s) {
    int tamanho = s->topo + 1;
    return tamanho;
}

/* Embaralha a pilha para que retorne blocos aleatoriamente (Requisito b) */
void stack_shuffle(struct FreeStack *s) {
    int n = s->topo + 1;
    if (n > 1) {
        for (int i = n - 1; i > 0; i--) {
            int j = rand() % (i + 1);
            int temp = s->itens[i];
            s->itens[i] = s->itens[j];
            s->itens[j] = temp;
        }
    }
}

void get_current_date_str(char *date_buf) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(date_buf, 12, "%d/%m/%Y", tm_info);
}

void get_current_time_str(char *time_buf) {
    time_t t = time(NULL);
    struct tm *tm_info = localtime(&t);
    strftime(time_buf, 10, "%H:%M:%S", tm_info);
}

void fs_init(struct FileSystem *fs, int total_blocos, int tam_bloco) {
    if (total_blocos > 5000) total_blocos = 5000;
    if (total_blocos < 20) total_blocos = 20;
    
    fs->total_blocos = total_blocos;
    fs->tam_bloco = (tam_bloco > 0) ? tam_bloco : DEFAULT_BLOCK_SIZE;
    
    stack_init(&fs->pilha_livres, total_blocos);
    
    for (int i = 0; i < total_blocos; i++) {
        fs->blocos[i].numero_bloco = i;
        fs->blocos[i].tipo = BLOCK_TYPE_FREE;
        memset(&fs->blocos[i].inode_data, 0, sizeof(struct Inode));
        memset(&fs->blocos[i].ext_inode, 0, sizeof(struct ExtInode));
        memset(&fs->blocos[i].dir_data, 0, sizeof(struct DirBlock));
        memset(fs->blocos[i].dados_brutos, 0, sizeof(fs->blocos[i].dados_brutos));
        
        stack_push(&fs->pilha_livres, i);
    }
    
    /* Embaralha para alocação aleatória conforme requisitado no item b */
    stack_shuffle(&fs->pilha_livres);
    
    /* Criação do diretório raiz '/' */
    int root_inode = fs_alloc_block(fs, BLOCK_TYPE_INODE);
    fs->bloco_inode_raiz = root_inode;
    fs->bloco_inode_atual = root_inode;
    strcpy(fs->caminho_atual, "/");
    
    struct Inode *r_inode = &fs->blocos[root_inode].inode_data;
    strcpy(r_inode->permissions, "drwxr-xr-x");
    get_current_date_str(r_inode->date);
    get_current_time_str(r_inode->time);
    r_inode->size_bytes = fs->tam_bloco;
    strcpy(r_inode->owner, "root");
    strcpy(r_inode->group, "root");
    r_inode->hard_links = 2; /* '.' e próprio */
    r_inode->type = INODE_TYPE_DIR;
    r_inode->symlink_target[0] = 0;
    
    for (int i = 0; i < NUM_DIRECT_PTRS; i++) r_inode->direct[i] = -1;
    r_inode->single_indirect = -1;
    r_inode->double_indirect = -1;
    r_inode->triple_indirect = -1;
    
    /* Aloca primeiro bloco de dados do diretório raiz */
    int root_data_block = fs_alloc_block(fs, BLOCK_TYPE_DATA);
    r_inode->direct[0] = root_data_block;
    
    struct DirBlock *dblock = &fs->blocos[root_data_block].dir_data;
    dblock->qtd_entradas = 2;
    strcpy(dblock->entradas[0].nome, ".");
    dblock->entradas[0].bloco_inode = root_inode;
    strcpy(dblock->entradas[1].nome, "..");
    dblock->entradas[1].bloco_inode = root_inode;
}

int fs_alloc_block(struct FileSystem *fs, char tipo) {
    int b = stack_pop(&fs->pilha_livres);
    if (b >= 0) {
        fs->blocos[b].tipo = tipo;
        memset(&fs->blocos[b].inode_data, 0, sizeof(struct Inode));
        memset(&fs->blocos[b].ext_inode, 0, sizeof(struct ExtInode));
        memset(&fs->blocos[b].dir_data, 0, sizeof(struct DirBlock));
        memset(fs->blocos[b].dados_brutos, 0, sizeof(fs->blocos[b].dados_brutos));
    }
    return b;
}

void fs_free_block(struct FileSystem *fs, int block_num) {
    if (block_num >= 0 && block_num < fs->total_blocos) {
        fs->blocos[block_num].tipo = BLOCK_TYPE_FREE;
        memset(&fs->blocos[block_num].inode_data, 0, sizeof(struct Inode));
        memset(&fs->blocos[block_num].ext_inode, 0, sizeof(struct ExtInode));
        memset(&fs->blocos[block_num].dir_data, 0, sizeof(struct DirBlock));
        memset(fs->blocos[block_num].dados_brutos, 0, sizeof(fs->blocos[block_num].dados_brutos));
        stack_push(&fs->pilha_livres, block_num);
    }
}

int fs_create_inode(struct FileSystem *fs, int type, const char *permissions,
                    const char *owner, const char *group, int size_bytes) {
    int iblock = fs_alloc_block(fs, BLOCK_TYPE_INODE);
    if (iblock >= 0) {
        struct Inode *ino = &fs->blocos[iblock].inode_data;
        strncpy(ino->permissions, permissions, 10);
        ino->permissions[10] = 0;
        get_current_date_str(ino->date);
        get_current_time_str(ino->time);
        ino->size_bytes = size_bytes;
        if (owner != NULL) {
            strncpy(ino->owner, owner, MAX_USER_LEN - 1);
            ino->owner[MAX_USER_LEN - 1] = 0;
        } else {
            strcpy(ino->owner, "aluno");
        }
        if (group != NULL) {
            strncpy(ino->group, group, MAX_GROUP_LEN - 1);
            ino->group[MAX_GROUP_LEN - 1] = 0;
        } else {
            strcpy(ino->group, "alunos");
        }
        ino->hard_links = 1;
        ino->type = type;
        ino->symlink_target[0] = 0;
        
        for (int i = 0; i < NUM_DIRECT_PTRS; i++) ino->direct[i] = -1;
        ino->single_indirect = -1;
        ino->double_indirect = -1;
        ino->triple_indirect = -1;
    }
    return iblock;
}

/* Alocação de blocos de dados e inodes de extensão - lógica íntegra sem return/break/continue */
int fs_alloc_file_blocks(struct FileSystem *fs, int inode_block, int num_blocks) {
    int status = 0;
    if (inode_block < 0 || inode_block >= fs->total_blocos) {
        status = -1;
    } else {
        struct Inode *ino = &fs->blocos[inode_block].inode_data;
        int allocated = 0;
        
        /* 1. Alocação Direta (5 primeiros blocos) */
        for (int i = 0; i < NUM_DIRECT_PTRS && allocated < num_blocks && status == 0; i++) {
            if (ino->direct[i] == -1) {
                int b = fs_alloc_block(fs, BLOCK_TYPE_DATA);
                if (b < 0) {
                    status = -1;
                } else {
                    ino->direct[i] = b;
                    allocated++;
                }
            } else {
                allocated++;
            }
        }
        
        /* 2. Alocação Simples Indireta (6º ponteiro: aponta para Inode de Extensão com 5 ponteiros diretos) */
        if (status == 0 && allocated < num_blocks) {
            if (ino->single_indirect == -1) {
                int ext = fs_alloc_block(fs, BLOCK_TYPE_INODE);
                if (ext < 0) {
                    status = -1;
                } else {
                    ino->single_indirect = ext;
                    for (int p = 0; p < NUM_EXT_PTRS; p++) fs->blocos[ext].ext_inode.ponteiros[p] = -1;
                }
            }
            if (status == 0) {
                struct ExtInode *ext1 = &fs->blocos[ino->single_indirect].ext_inode;
                for (int p = 0; p < NUM_EXT_PTRS && allocated < num_blocks && status == 0; p++) {
                    if (ext1->ponteiros[p] == -1) {
                        int b = fs_alloc_block(fs, BLOCK_TYPE_DATA);
                        if (b < 0) {
                            status = -1;
                        } else {
                            ext1->ponteiros[p] = b;
                            allocated++;
                        }
                    } else {
                        allocated++;
                    }
                }
            }
        }
        
        /* 3. Alocação Dupla Indireta (7º ponteiro: aponta para Extensão que aponta para 5 Extensões) */
        if (status == 0 && allocated < num_blocks) {
            if (ino->double_indirect == -1) {
                int ext2 = fs_alloc_block(fs, BLOCK_TYPE_INODE);
                if (ext2 < 0) {
                    status = -1;
                } else {
                    ino->double_indirect = ext2;
                    for (int p = 0; p < NUM_EXT_PTRS; p++) fs->blocos[ext2].ext_inode.ponteiros[p] = -1;
                }
            }
            if (status == 0) {
                struct ExtInode *ext_d2 = &fs->blocos[ino->double_indirect].ext_inode;
                for (int i = 0; i < NUM_EXT_PTRS && allocated < num_blocks && status == 0; i++) {
                    if (ext_d2->ponteiros[i] == -1) {
                        int sub_ext = fs_alloc_block(fs, BLOCK_TYPE_INODE);
                        if (sub_ext < 0) {
                            status = -1;
                        } else {
                            ext_d2->ponteiros[i] = sub_ext;
                            for (int p = 0; p < NUM_EXT_PTRS; p++) fs->blocos[sub_ext].ext_inode.ponteiros[p] = -1;
                        }
                    }
                    if (status == 0) {
                        struct ExtInode *sub = &fs->blocos[ext_d2->ponteiros[i]].ext_inode;
                        for (int p = 0; p < NUM_EXT_PTRS && allocated < num_blocks && status == 0; p++) {
                            if (sub->ponteiros[p] == -1) {
                                int b = fs_alloc_block(fs, BLOCK_TYPE_DATA);
                                if (b < 0) {
                                    status = -1;
                                } else {
                                    sub->ponteiros[p] = b;
                                    allocated++;
                                }
                            } else {
                                allocated++;
                            }
                        }
                    }
                }
            }
        }
        
        /* 4. Alocação Tripla Indireta (8º ponteiro: 5 x 5 x 5 = 125 blocos) */
        if (status == 0 && allocated < num_blocks) {
            if (ino->triple_indirect == -1) {
                int ext3 = fs_alloc_block(fs, BLOCK_TYPE_INODE);
                if (ext3 < 0) {
                    status = -1;
                } else {
                    ino->triple_indirect = ext3;
                    for (int p = 0; p < NUM_EXT_PTRS; p++) fs->blocos[ext3].ext_inode.ponteiros[p] = -1;
                }
            }
            if (status == 0) {
                struct ExtInode *ext_t3 = &fs->blocos[ino->triple_indirect].ext_inode;
                for (int i = 0; i < NUM_EXT_PTRS && allocated < num_blocks && status == 0; i++) {
                    if (ext_t3->ponteiros[i] == -1) {
                        int d2 = fs_alloc_block(fs, BLOCK_TYPE_INODE);
                        if (d2 < 0) {
                            status = -1;
                        } else {
                            ext_t3->ponteiros[i] = d2;
                            for (int p = 0; p < NUM_EXT_PTRS; p++) fs->blocos[d2].ext_inode.ponteiros[p] = -1;
                        }
                    }
                    if (status == 0) {
                        struct ExtInode *d2_ext = &fs->blocos[ext_t3->ponteiros[i]].ext_inode;
                        for (int j = 0; j < NUM_EXT_PTRS && allocated < num_blocks && status == 0; j++) {
                            if (d2_ext->ponteiros[j] == -1) {
                                int s1 = fs_alloc_block(fs, BLOCK_TYPE_INODE);
                                if (s1 < 0) {
                                    status = -1;
                                } else {
                                    d2_ext->ponteiros[j] = s1;
                                    for (int p = 0; p < NUM_EXT_PTRS; p++) fs->blocos[s1].ext_inode.ponteiros[p] = -1;
                                }
                            }
                            if (status == 0) {
                                struct ExtInode *s1_ext = &fs->blocos[d2_ext->ponteiros[j]].ext_inode;
                                for (int p = 0; p < NUM_EXT_PTRS && allocated < num_blocks && status == 0; p++) {
                                    if (s1_ext->ponteiros[p] == -1) {
                                        int b = fs_alloc_block(fs, BLOCK_TYPE_DATA);
                                        if (b < 0) {
                                            status = -1;
                                        } else {
                                            s1_ext->ponteiros[p] = b;
                                            allocated++;
                                        }
                                    } else {
                                        allocated++;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return status;
}

/* Recupera os blocos de dados de um arquivo na ordem exata */
int fs_get_data_blocks(struct FileSystem *fs, int inode_block, int *block_list, int max_blocks) {
    int count = 0;
    if (inode_block >= 0 && inode_block < fs->total_blocos) {
        struct Inode *ino = &fs->blocos[inode_block].inode_data;
        
        /* Diretos */
        for (int i = 0; i < NUM_DIRECT_PTRS && count < max_blocks; i++) {
            if (ino->direct[i] != -1) {
                block_list[count] = ino->direct[i];
                count++;
            }
        }
        
        /* Simples Indireto */
        if (ino->single_indirect != -1 && count < max_blocks) {
            struct ExtInode *ext1 = &fs->blocos[ino->single_indirect].ext_inode;
            for (int i = 0; i < NUM_EXT_PTRS && count < max_blocks; i++) {
                if (ext1->ponteiros[i] != -1) {
                    block_list[count] = ext1->ponteiros[i];
                    count++;
                }
            }
        }
        
        /* Duplo Indireto */
        if (ino->double_indirect != -1 && count < max_blocks) {
            struct ExtInode *ext2 = &fs->blocos[ino->double_indirect].ext_inode;
            for (int i = 0; i < NUM_EXT_PTRS && count < max_blocks; i++) {
                if (ext2->ponteiros[i] != -1) {
                    struct ExtInode *sub = &fs->blocos[ext2->ponteiros[i]].ext_inode;
                    for (int j = 0; j < NUM_EXT_PTRS && count < max_blocks; j++) {
                        if (sub->ponteiros[j] != -1) {
                            block_list[count] = sub->ponteiros[j];
                            count++;
                        }
                    }
                }
            }
        }
        
        /* Triplo Indireto */
        if (ino->triple_indirect != -1 && count < max_blocks) {
            struct ExtInode *ext3 = &fs->blocos[ino->triple_indirect].ext_inode;
            for (int i = 0; i < NUM_EXT_PTRS && count < max_blocks; i++) {
                if (ext3->ponteiros[i] != -1) {
                    struct ExtInode *d2 = &fs->blocos[ext3->ponteiros[i]].ext_inode;
                    for (int j = 0; j < NUM_EXT_PTRS && count < max_blocks; j++) {
                        if (d2->ponteiros[j] != -1) {
                            struct ExtInode *s1 = &fs->blocos[d2->ponteiros[j]].ext_inode;
                            for (int k = 0; k < NUM_EXT_PTRS && count < max_blocks; k++) {
                                if (s1->ponteiros[k] != -1) {
                                    block_list[count] = s1->ponteiros[k];
                                    count++;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    return count;
}

/* Recupera todos os blocos alocados para o arquivo: tanto blocos de dados quanto inodes indiretos */
void fs_get_all_blocks(struct FileSystem *fs, int inode_block,
                       int *data_blocks, int *data_count,
                       int *indirect_blocks, int *indirect_count) {
    *data_count = 0;
    *indirect_count = 0;
    if (inode_block >= 0 && inode_block < fs->total_blocos) {
        struct Inode *ino = &fs->blocos[inode_block].inode_data;
        
        for (int i = 0; i < NUM_DIRECT_PTRS; i++) {
            if (ino->direct[i] != -1) {
                data_blocks[*data_count] = ino->direct[i];
                (*data_count)++;
            }
        }
        if (ino->single_indirect != -1) {
            indirect_blocks[*indirect_count] = ino->single_indirect;
            (*indirect_count)++;
            struct ExtInode *ext1 = &fs->blocos[ino->single_indirect].ext_inode;
            for (int i = 0; i < NUM_EXT_PTRS; i++) {
                if (ext1->ponteiros[i] != -1) {
                    data_blocks[*data_count] = ext1->ponteiros[i];
                    (*data_count)++;
                }
            }
        }
        if (ino->double_indirect != -1) {
            indirect_blocks[*indirect_count] = ino->double_indirect;
            (*indirect_count)++;
            struct ExtInode *ext2 = &fs->blocos[ino->double_indirect].ext_inode;
            for (int i = 0; i < NUM_EXT_PTRS; i++) {
                if (ext2->ponteiros[i] != -1) {
                    indirect_blocks[*indirect_count] = ext2->ponteiros[i];
                    (*indirect_count)++;
                    struct ExtInode *sub = &fs->blocos[ext2->ponteiros[i]].ext_inode;
                    for (int j = 0; j < NUM_EXT_PTRS; j++) {
                        if (sub->ponteiros[j] != -1) {
                            data_blocks[*data_count] = sub->ponteiros[j];
                            (*data_count)++;
                        }
                    }
                }
            }
        }
        if (ino->triple_indirect != -1) {
            indirect_blocks[*indirect_count] = ino->triple_indirect;
            (*indirect_count)++;
            struct ExtInode *ext3 = &fs->blocos[ino->triple_indirect].ext_inode;
            for (int i = 0; i < NUM_EXT_PTRS; i++) {
                if (ext3->ponteiros[i] != -1) {
                    indirect_blocks[*indirect_count] = ext3->ponteiros[i];
                    (*indirect_count)++;
                    struct ExtInode *d2 = &fs->blocos[ext3->ponteiros[i]].ext_inode;
                    for (int j = 0; j < NUM_EXT_PTRS; j++) {
                        if (d2->ponteiros[j] != -1) {
                            indirect_blocks[*indirect_count] = d2->ponteiros[j];
                            (*indirect_count)++;
                            struct ExtInode *s1 = &fs->blocos[d2->ponteiros[j]].ext_inode;
                            for (int k = 0; k < NUM_EXT_PTRS; k++) {
                                if (s1->ponteiros[k] != -1) {
                                    data_blocks[*data_count] = s1->ponteiros[k];
                                    (*data_count)++;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

/* Libera todos os blocos de dados e inodes de extensão */
void fs_free_file_blocks(struct FileSystem *fs, int inode_block) {
    int data_blocks[500];
    int indirect_blocks[500];
    int data_cnt = 0, ind_cnt = 0;
    
    fs_get_all_blocks(fs, inode_block, data_blocks, &data_cnt, indirect_blocks, &ind_cnt);
    
    for (int i = 0; i < data_cnt; i++) {
        fs_free_block(fs, data_blocks[i]);
    }
    for (int i = 0; i < ind_cnt; i++) {
        fs_free_block(fs, indirect_blocks[i]);
    }
}

/* Verifica se o arquivo está corrompido por algum bad block - sem break/return antecipado */
bool fs_check_corrupted(struct FileSystem *fs, int inode_block) {
    bool corrompido = false;
    if (inode_block < 0 || inode_block >= fs->total_blocos) {
        corrompido = true;
    } else if (fs->blocos[inode_block].tipo == BLOCK_TYPE_BAD) {
        corrompido = true;
    } else {
        int data_blocks[500];
        int indirect_blocks[500];
        int data_cnt = 0, ind_cnt = 0;
        
        fs_get_all_blocks(fs, inode_block, data_blocks, &data_cnt, indirect_blocks, &ind_cnt);
        
        for (int i = 0; i < data_cnt && !corrompido; i++) {
            if (fs->blocos[data_blocks[i]].tipo == BLOCK_TYPE_BAD) {
                corrompido = true;
            }
        }
        for (int i = 0; i < ind_cnt && !corrompido; i++) {
            if (fs->blocos[indirect_blocks[i]].tipo == BLOCK_TYPE_BAD) {
                corrompido = true;
            }
        }
    }
    return corrompido;
}
