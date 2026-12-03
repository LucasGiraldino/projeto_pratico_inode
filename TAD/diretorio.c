#include "diretorio.h"

int dir_count_entries(struct FileSystem *fs, int dir_inode_block) {
    int total = 0;
    if (dir_inode_block >= 0 && dir_inode_block < fs->total_blocos) {
        int data_blocks[160];
        int num_blocks = fs_get_data_blocks(fs, dir_inode_block, data_blocks, 160);
        for (int i = 0; i < num_blocks; i++) {
            total += fs->blocos[data_blocks[i]].dir_data.qtd_entradas;
        }
    }
    return total;
}

int dir_find_entry(struct FileSystem *fs, int dir_inode_block, const char *name) {
    int res_inode = -1;
    if (dir_inode_block >= 0 && dir_inode_block < fs->total_blocos) {
        int data_blocks[160];
        int num_blocks = fs_get_data_blocks(fs, dir_inode_block, data_blocks, 160);
        int achou = 0;
        for (int i = 0; i < num_blocks && !achou; i++) {
            struct DirBlock *dblock = &fs->blocos[data_blocks[i]].dir_data;
            for (int j = 0; j < dblock->qtd_entradas && !achou; j++) {
                if (strcmp(dblock->entradas[j].nome, name) == 0) {
                    res_inode = dblock->entradas[j].bloco_inode;
                    achou = 1;
                }
            }
        }
    }
    return res_inode;
}

int dir_add_entry(struct FileSystem *fs, int dir_inode_block, const char *name, int target_inode_block) {
    int status = 0;
    if (dir_inode_block < 0 || dir_inode_block >= fs->total_blocos) {
        status = -1;
    } else if (dir_find_entry(fs, dir_inode_block, name) != -1) {
        status = -2; /* Já existe */
    } else {
        int data_blocks[160];
        int num_blocks = fs_get_data_blocks(fs, dir_inode_block, data_blocks, 160);
        int inserido = 0;
        
        /* Tenta encaixar em um bloco existente com espaço (< 10 entradas) */
        for (int i = 0; i < num_blocks && !inserido; i++) {
            struct DirBlock *dblock = &fs->blocos[data_blocks[i]].dir_data;
            if (dblock->qtd_entradas < MAX_ENTRIES_PER_DIR_BLOCK) {
                strncpy(dblock->entradas[dblock->qtd_entradas].nome, name, MAX_NAME_LEN - 1);
                dblock->entradas[dblock->qtd_entradas].nome[MAX_NAME_LEN - 1] = 0;
                dblock->entradas[dblock->qtd_entradas].bloco_inode = target_inode_block;
                dblock->qtd_entradas++;
                fs->blocos[dir_inode_block].inode_data.size_bytes += 10;
                inserido = 1;
            }
        }
        
        /* Se todos os blocos estão cheios com 10 entradas cada: aloca novo bloco para o diretório */
        if (!inserido) {
            if (fs_alloc_file_blocks(fs, dir_inode_block, num_blocks + 1) != 0) {
                status = -3; /* Sem espaço em disco */
            } else {
                num_blocks = fs_get_data_blocks(fs, dir_inode_block, data_blocks, 160);
                struct DirBlock *new_dblock = &fs->blocos[data_blocks[num_blocks - 1]].dir_data;
                new_dblock->qtd_entradas = 0;
                strncpy(new_dblock->entradas[0].nome, name, MAX_NAME_LEN - 1);
                new_dblock->entradas[0].nome[MAX_NAME_LEN - 1] = 0;
                new_dblock->entradas[0].bloco_inode = target_inode_block;
                new_dblock->qtd_entradas = 1;
                fs->blocos[dir_inode_block].inode_data.size_bytes += 10;
                status = 0;
            }
        }
    }
    return status;
}

int dir_remove_entry(struct FileSystem *fs, int dir_inode_block, const char *name) {
    int status = -1; /* Não encontrado por padrão */
    if (dir_inode_block >= 0 && dir_inode_block < fs->total_blocos) {
        int data_blocks[160];
        int num_blocks = fs_get_data_blocks(fs, dir_inode_block, data_blocks, 160);
        int removido = 0;
        
        for (int i = 0; i < num_blocks && !removido; i++) {
            struct DirBlock *dblock = &fs->blocos[data_blocks[i]].dir_data;
            for (int j = 0; j < dblock->qtd_entradas && !removido; j++) {
                if (strcmp(dblock->entradas[j].nome, name) == 0) {
                    /* Desloca as entradas para fechar o espaço */
                    for (int k = j; k < dblock->qtd_entradas - 1; k++) {
                        dblock->entradas[k] = dblock->entradas[k + 1];
                    }
                    dblock->qtd_entradas--;
                    fs->blocos[dir_inode_block].inode_data.size_bytes -= 10;
                    if (fs->blocos[dir_inode_block].inode_data.size_bytes < 10) {
                        fs->blocos[dir_inode_block].inode_data.size_bytes = 10;
                    }
                    removido = 1;
                    status = 0;
                }
            }
        }
    }
    return status;
}

bool dir_is_empty(struct FileSystem *fs, int dir_inode_block) {
    bool vazio = false;
    if (dir_inode_block >= 0 && dir_inode_block < fs->total_blocos) {
        vazio = true;
        int data_blocks[160];
        int num_blocks = fs_get_data_blocks(fs, dir_inode_block, data_blocks, 160);
        for (int i = 0; i < num_blocks && vazio; i++) {
            struct DirBlock *dblock = &fs->blocos[data_blocks[i]].dir_data;
            for (int j = 0; j < dblock->qtd_entradas && vazio; j++) {
                if (strcmp(dblock->entradas[j].nome, ".") != 0 &&
                    strcmp(dblock->entradas[j].nome, "..") != 0) {
                    vazio = false;
                }
            }
        }
    }
    return vazio;
}

/* Resolve um caminho (absoluto ou relativo) para o bloco do inode correspondente */
int resolve_path_to_inode(struct FileSystem *fs, const char *path) {
    int current_inode = -1;
    if (!path || strlen(path) == 0) {
        current_inode = fs->bloco_inode_atual;
    } else {
        if (path[0] == '/') {
            current_inode = fs->bloco_inode_raiz;
        } else {
            current_inode = fs->bloco_inode_atual;
        }
        
        char temp[MAX_PATH_LEN];
        strncpy(temp, path, sizeof(temp) - 1);
        temp[sizeof(temp) - 1] = 0;
        
        int erro = 0;
        char *token = strtok(temp, "/");
        while (token != NULL && erro == 0) {
            if (strlen(token) > 0 && strcmp(token, ".") != 0) {
                int next_inode = dir_find_entry(fs, current_inode, token);
                if (next_inode == -1) {
                    erro = 1;
                    current_inode = -1;
                } else {
                    if (fs->blocos[next_inode].inode_data.type == INODE_TYPE_SYMLINK) {
                        next_inode = resolve_path_to_inode(fs, fs->blocos[next_inode].inode_data.symlink_target);
                        if (next_inode == -1) {
                            erro = 1;
                            current_inode = -1;
                        }
                    }
                    if (erro == 0) {
                        current_inode = next_inode;
                    }
                }
            }
            token = strtok(NULL, "/");
        }
    }
    return current_inode;
}

/* Decompõe um caminho em diretório pai e nome base */
int resolve_parent_and_basename(struct FileSystem *fs, const char *path,
                                int *parent_inode, char *basename) {
    int status = 0;
    if (!path || strlen(path) == 0) {
        status = -1;
    } else {
        char temp[MAX_PATH_LEN];
        strncpy(temp, path, sizeof(temp) - 1);
        temp[sizeof(temp) - 1] = 0;
        
        /* Remove barra no final se houver */
        size_t len = strlen(temp);
        while (len > 1 && temp[len - 1] == '/') {
            temp[len - 1] = 0;
            len--;
        }
        
        char *last_slash = strrchr(temp, '/');
        if (last_slash == NULL) {
            /* Caminho relativo no diretório corrente */
            *parent_inode = fs->bloco_inode_atual;
            strncpy(basename, temp, MAX_NAME_LEN - 1);
            basename[MAX_NAME_LEN - 1] = 0;
            status = 0;
        } else if (last_slash == temp) {
            /* Arquivo na raiz: /arquivo */
            *parent_inode = fs->bloco_inode_raiz;
            strncpy(basename, last_slash + 1, MAX_NAME_LEN - 1);
            basename[MAX_NAME_LEN - 1] = 0;
            status = 0;
        } else {
            *last_slash = 0;
            *parent_inode = resolve_path_to_inode(fs, temp);
            if (*parent_inode == -1) {
                status = -1;
            } else {
                strncpy(basename, last_slash + 1, MAX_NAME_LEN - 1);
                basename[MAX_NAME_LEN - 1] = 0;
                status = 0;
            }
        }
    }
    return status;
}
