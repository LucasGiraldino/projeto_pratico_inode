#include "relatorios.h"

/* Relatório 1: Número de blocos ocupados por um arquivo escolhido pelo usuário */
void report_1_file_blocks(struct FileSystem *fs, const char *filename) {
    if (!filename || strlen(filename) == 0) {
        printf("Uso: report 1 <nome_arquivo>\n");
    } else {
        int inode_block = resolve_path_to_inode(fs, filename);
        if (inode_block == -1) {
            printf("Relatório 1: Arquivo '%s' não encontrado.\n", filename);
        } else {
            struct Inode *ino = &fs->blocos[inode_block].inode_data;
            int data_blocks[500];
            int indirect_blocks[500];
            int data_cnt = 0, ind_cnt = 0;
            
            fs_get_all_blocks(fs, inode_block, data_blocks, &data_cnt, indirect_blocks, &ind_cnt);
            int total_blocks = 1 + data_cnt + ind_cnt;
            
            printf("\n====================================================================\n");
            printf("         RELATÓRIO 1: BLOCOS OCUPADOS PELO ARQUIVO                  \n");
            printf("====================================================================\n");
            printf("Nome do Arquivo:         %s\n", filename);
            printf("Tipo:                    %s\n", (ino->type == INODE_TYPE_DIR) ? "Diretório" :
                                                    (ino->type == INODE_TYPE_SYMLINK) ? "Link Simbólico" : "Arquivo Regular");
            printf("Tamanho em Bytes:        %d bytes\n", ino->size_bytes);
            printf("Bloco do Inode Principal:%d\n", inode_block);
            printf("--------------------------------------------------------------------\n");
            
            printf("Blocos Diretos (até 5): [ ");
            for (int i = 0; i < NUM_DIRECT_PTRS; i++) {
                if (ino->direct[i] != -1) printf("%d ", ino->direct[i]);
            }
            printf("]\n");
            
            printf("Simples Indireto:       ");
            if (ino->single_indirect != -1) {
                printf("Extensão no Bloco %d -> Aponta para dados: [ ", ino->single_indirect);
                struct ExtInode *ext = &fs->blocos[ino->single_indirect].ext_inode;
                for (int i = 0; i < NUM_EXT_PTRS; i++) {
                    if (ext->ponteiros[i] != -1) printf("%d ", ext->ponteiros[i]);
                }
                printf("]\n");
            } else {
                printf("(nenhum)\n");
            }
            
            printf("Duplo Indireto:         ");
            if (ino->double_indirect != -1) {
                printf("Extensão no Bloco %d\n", ino->double_indirect);
            } else {
                printf("(nenhum)\n");
            }
            
            printf("Triplo Indireto:        ");
            if (ino->triple_indirect != -1) {
                printf("Extensão no Bloco %d\n", ino->triple_indirect);
            } else {
                printf("(nenhum)\n");
            }
            
            printf("--------------------------------------------------------------------\n");
            printf("Total de Blocos de Dados:      %d\n", data_cnt);
            printf("Total de Inodes Indiretos:     %d\n", ind_cnt);
            printf("TOTAL DE BLOCOS OCUPADOS:      %d blocos (%d bytes em disco)\n",
                   total_blocks, total_blocks * fs->tam_bloco);
            printf("====================================================================\n\n");
        }
    }
}

/* Relatório 2: Tamanho do maior arquivo que ainda pode ser criado */
void report_2_max_file_size(struct FileSystem *fs) {
    int free_blocks = 0;
    for (int i = 0; i < fs->total_blocos; i++) {
        if (fs->blocos[i].tipo == BLOCK_TYPE_FREE) free_blocks++;
    }
    
    int max_data_blocks = 0;
    int needed_free = 0;
    
    if (free_blocks >= 2) {
        int avail = free_blocks - 1; /* desconta o inode principal */
        
        int d = (avail < 5) ? avail : 5;
        max_data_blocks += d;
        avail -= d;
        
        if (avail >= 2) {
            avail--; /* 1 bloco de extensão */
            int s = (avail < 5) ? avail : 5;
            max_data_blocks += s;
            avail -= s;
        }
        
        while (avail >= 2 && max_data_blocks < (5 + 5 + 25)) {
            avail--;
            int d2 = (avail < 5) ? avail : 5;
            max_data_blocks += d2;
            avail -= d2;
        }
        
        while (avail >= 2 && max_data_blocks < 160) {
            avail--;
            int t3 = (avail < 5) ? avail : 5;
            max_data_blocks += t3;
            avail -= t3;
        }
        needed_free = (free_blocks - 1 - avail) + 1;
    }
    
    printf("\n====================================================================\n");
    printf("         RELATÓRIO 2: MAIOR ARQUIVO POSSÍVEL NESTE DISCO            \n");
    printf("====================================================================\n");
    printf("Blocos Livres no Disco:                %d blocos\n", free_blocks);
    printf("Tamanho de Cada Bloco:                 %d bytes\n", fs->tam_bloco);
    printf("Limite Arquitetural do Inode:          160 blocos de dados\n");
    printf("  -> 5 Diretos + 5 Simples + 25 Duplos + 125 Triplos\n");
    printf("--------------------------------------------------------------------\n");
    printf("Maior Arquivo Possível Agora:          %d blocos de dados\n", max_data_blocks);
    printf("Capacidade Máxima em Bytes:            %ld bytes (%.2f KB)\n",
           (long)max_data_blocks * fs->tam_bloco, ((double)max_data_blocks * fs->tam_bloco) / 1024.0);
    printf("Blocos de Metadados/Inodes Requeridos: %d blocos\n", needed_free - max_data_blocks);
    printf("====================================================================\n\n");
}

static void scan_dir_integrity(struct FileSystem *fs, int dir_inode, const char *path_prefix) {
    int data_blocks[160];
    int num_blocks = fs_get_data_blocks(fs, dir_inode, data_blocks, 160);
    
    for (int b = 0; b < num_blocks; b++) {
        struct DirBlock *dblock = &fs->blocos[data_blocks[b]].dir_data;
        for (int i = 0; i < dblock->qtd_entradas; i++) {
            const char *name = dblock->entradas[i].nome;
            int item_inode = dblock->entradas[i].bloco_inode;
            if (strcmp(name, ".") != 0 && strcmp(name, "..") != 0) {
                char full_path[MAX_PATH_LEN];
                if (strcmp(path_prefix, "/") == 0) {
                    snprintf(full_path, sizeof(full_path), "/%s", name);
                } else {
                    snprintf(full_path, sizeof(full_path), "%s/%s", path_prefix, name);
                }
                
                bool corrupted = fs_check_corrupted(fs, item_inode);
                struct Inode *ino = &fs->blocos[item_inode].inode_data;
                
                printf("%-35s | Inode: %3d | %-15s | [%s]\n",
                       full_path, item_inode,
                       (ino->type == INODE_TYPE_DIR) ? "Diretório" :
                       (ino->type == INODE_TYPE_SYMLINK) ? "Link Simbólico" : "Arquivo Regular",
                       corrupted ? "CORROMPIDO (BAD BLOCK)" : "ÍNTEGRO (OK)");
                
                if (ino->type == INODE_TYPE_DIR) {
                    scan_dir_integrity(fs, item_inode, full_path);
                }
            }
        }
    }
}

/* Relatório 3: Integridade */
void report_3_integrity_check(struct FileSystem *fs) {
    printf("\n====================================================================\n");
    printf("         RELATÓRIO 3: INTEGRIDADE DE ARQUIVOS (BADBLOCKS)           \n");
    printf("====================================================================\n");
    printf("CAMINHO / NOME                      | INODE     | TIPO            | STATUS\n");
    printf("--------------------------------------------------------------------\n");
    scan_dir_integrity(fs, fs->bloco_inode_raiz, "/");
    printf("====================================================================\n\n");
}

static void mark_reachable_blocks(struct FileSystem *fs, int inode_block, bool *marked) {
    if (inode_block >= 0 && inode_block < fs->total_blocos && !marked[inode_block]) {
        marked[inode_block] = true;
        
        int data_blocks[500];
        int indirect_blocks[500];
        int d_cnt = 0, ind_cnt = 0;
        
        fs_get_all_blocks(fs, inode_block, data_blocks, &d_cnt, indirect_blocks, &ind_cnt);
        
        for (int i = 0; i < ind_cnt; i++) {
            if (indirect_blocks[i] >= 0 && indirect_blocks[i] < fs->total_blocos) {
                marked[indirect_blocks[i]] = true;
            }
        }
        for (int i = 0; i < d_cnt; i++) {
            if (data_blocks[i] >= 0 && data_blocks[i] < fs->total_blocos) {
                marked[data_blocks[i]] = true;
            }
        }
        
        if (fs->blocos[inode_block].inode_data.type == INODE_TYPE_DIR) {
            for (int i = 0; i < d_cnt; i++) {
                struct DirBlock *dblock = &fs->blocos[data_blocks[i]].dir_data;
                for (int j = 0; j < dblock->qtd_entradas; j++) {
                    if (strcmp(dblock->entradas[j].nome, ".") != 0 &&
                        strcmp(dblock->entradas[j].nome, "..") != 0) {
                        mark_reachable_blocks(fs, dblock->entradas[j].bloco_inode, marked);
                    }
                }
            }
        }
    }
}

/* Relatório 4: Blocos Perdidos */
void report_4_lost_blocks(struct FileSystem *fs) {
    bool marked[5000] = {false};
    mark_reachable_blocks(fs, fs->bloco_inode_raiz, marked);
    
    int lost_blocks[5000];
    int lost_cnt = 0;
    
    for (int i = 0; i < fs->total_blocos; i++) {
        if (fs->blocos[i].tipo != BLOCK_TYPE_FREE &&
            fs->blocos[i].tipo != BLOCK_TYPE_BAD &&
            !marked[i]) {
            lost_blocks[lost_cnt++] = i;
        }
    }
    
    printf("\n====================================================================\n");
    printf("         RELATÓRIO 4: BLOCOS PERDIDOS NO DISCO (LEAK DETECTOR)     \n");
    printf("====================================================================\n");
    printf("Definição: Blocos marcados como ocupados ('I' ou 'A') que não pertencem\n");
    printf("a nenhum arquivo/diretório ativo na árvore de arquivos.\n");
    printf("--------------------------------------------------------------------\n");
    if (lost_cnt == 0) {
        printf("Parabéns: NENHUM bloco perdido encontrado! O disco está 100%% consistente.\n");
    } else {
        printf("TOTAL DE BLOCOS PERDIDOS: %d blocos (%ld bytes perdidos)\n",
               lost_cnt, (long)lost_cnt * fs->tam_bloco);
        printf("Lista dos Blocos Perdidos:\n[ ");
        for (int i = 0; i < lost_cnt; i++) {
            printf("%d(tipo '%c') ", lost_blocks[i], fs->blocos[lost_blocks[i]].tipo);
            if ((i + 1) % 10 == 0) printf("\n  ");
        }
        printf("]\n");
    }
    printf("====================================================================\n\n");
}

/* Relatório 5: Mapa Geral dos Blocos (Figura A) */
void report_5_disk_dump(struct FileSystem *fs) {
    printf("\n====================================================================\n");
    printf("         RELATÓRIO 5: MAPA GERAL DOS BLOCOS (FIGURA A)              \n");
    printf("====================================================================\n");
    printf("Legenda: F = Livre | B = Defeituoso (Bad) | I = Inode | A = Arquivo/Dados\n");
    printf("--------------------------------------------------------------------\n");
    
    int max_display = fs->total_blocos;
    if (max_display > 120) {
        max_display = 120;
    }
    
    int per_line = 20;
    for (int start = 0; start < max_display; start += per_line) {
        int end = start + per_line;
        if (end > max_display) end = max_display;
        
        for (int i = start; i < end; i++) {
            printf("%3d ", i);
        }
        printf("\n");
        
        for (int i = start; i < end; i++) {
            printf("  %c ", fs->blocos[i].tipo);
        }
        printf("\n\n");
    }
    
    if (fs->total_blocos > 120) {
        printf("... [Exibindo primeiros 120 blocos para brevidade; total: %d blocos] ...\n\n", fs->total_blocos);
    }
    printf("====================================================================\n");
}

static void print_explorer(struct FileSystem *fs, int inode_block, int depth) {
    int data_blocks[160];
    int d_cnt = fs_get_data_blocks(fs, inode_block, data_blocks, 160);
    
    for (int b = 0; b < d_cnt; b++) {
        struct DirBlock *dblock = &fs->blocos[data_blocks[b]].dir_data;
        for (int i = 0; i < dblock->qtd_entradas; i++) {
            const char *name = dblock->entradas[i].nome;
            int child_inode = dblock->entradas[i].bloco_inode;
            if (strcmp(name, ".") != 0 && strcmp(name, "..") != 0) {
                struct Inode *ino = &fs->blocos[child_inode].inode_data;
                
                for (int k = 0; k < depth; k++) printf("  │ ");
                printf("  ├── ");
                
                int child_data[500], child_ind[500];
                int cd_cnt = 0, cind_cnt = 0;
                fs_get_all_blocks(fs, child_inode, child_data, &cd_cnt, child_ind, &cind_cnt);
                
                if (ino->type == INODE_TYPE_DIR) {
                    printf("[DIR]  %-14s (Inode: %3d) -> Blocos: [ ", name, child_inode);
                    for (int k = 0; k < cd_cnt; k++) printf("%d ", child_data[k]);
                    printf("]\n");
                    print_explorer(fs, child_inode, depth + 1);
                } else if (ino->type == INODE_TYPE_SYMLINK) {
                    printf("[LNK]  %-14s (Inode: %3d) -> Link para '%s'\n", name, child_inode, ino->symlink_target);
                } else {
                    printf("[ARQ]  %-14s (Inode: %3d) -> Blocos: [ ", name, child_inode);
                    for (int k = 0; k < cd_cnt; k++) printf("%d ", child_data[k]);
                    if (cind_cnt > 0) {
                        printf("| Indiretos: ");
                        for (int k = 0; k < cind_cnt; k++) printf("%d ", child_ind[k]);
                    }
                    printf("]\n");
                }
            }
        }
    }
}

/* Relatório 6: Explorer View */
void report_6_explorer_view(struct FileSystem *fs) {
    printf("\n====================================================================\n");
    printf("         RELATÓRIO 6: VISUALIZADOR DE ARQUIVOS (ESTILO EXPLORER)     \n");
    printf("====================================================================\n");
    printf("[DIR]  / (Raiz - Inode: %d)\n", fs->bloco_inode_raiz);
    print_explorer(fs, fs->bloco_inode_raiz, 0);
    printf("====================================================================\n\n");
}

static void print_tree_detailed(struct FileSystem *fs, int inode_block, const char *name, int depth) {
    struct Inode *ino = &fs->blocos[inode_block].inode_data;
    
    for (int k = 0; k < depth; k++) printf("    ");
    printf("┌── [%s] '%s' (Inode Bloco %d)\n",
           (ino->type == INODE_TYPE_DIR) ? "DIRETÓRIO" :
           (ino->type == INODE_TYPE_SYMLINK) ? "SYMLINK" : "ARQUIVO",
           name, inode_block);
    
    for (int k = 0; k < depth; k++) printf("    ");
    printf("│   Permissões: %s | Dono: %s:%s | Tamanho: %d bytes | Links: %d\n",
           ino->permissions, ino->owner, ino->group, ino->size_bytes, ino->hard_links);
    
    for (int k = 0; k < depth; k++) printf("    ");
    printf("│   Data/Hora: %s %s\n", ino->date, ino->time);
    
    for (int k = 0; k < depth; k++) printf("    ");
    printf("│   Ponteiros Diretos: [ ");
    for (int i = 0; i < NUM_DIRECT_PTRS; i++) {
        if (ino->direct[i] != -1) printf("%d ", ino->direct[i]);
    }
    printf("]\n");
    
    if (ino->single_indirect != -1) {
        for (int k = 0; k < depth; k++) printf("    ");
        printf("│   Indireto Simples: Bloco %d\n", ino->single_indirect);
    }
    if (ino->double_indirect != -1) {
        for (int k = 0; k < depth; k++) printf("    ");
        printf("│   Indireto Duplo: Bloco %d\n", ino->double_indirect);
    }
    if (ino->triple_indirect != -1) {
        for (int k = 0; k < depth; k++) printf("    ");
        printf("│   Indireto Triplo: Bloco %d\n", ino->triple_indirect);
    }
    
    if (ino->type == INODE_TYPE_DIR) {
        int data_blocks[160];
        int d_cnt = fs_get_data_blocks(fs, inode_block, data_blocks, 160);
        for (int b = 0; b < d_cnt; b++) {
            struct DirBlock *dblock = &fs->blocos[data_blocks[b]].dir_data;
            for (int i = 0; i < dblock->qtd_entradas; i++) {
                if (strcmp(dblock->entradas[i].nome, ".") != 0 &&
                    strcmp(dblock->entradas[i].nome, "..") != 0) {
                    print_tree_detailed(fs, dblock->entradas[i].bloco_inode, dblock->entradas[i].nome, depth + 1);
                }
            }
        }
    }
}

/* Relatório 7: Árvore Hierárquica Figura D */
void report_7_tree_detailed(struct FileSystem *fs) {
    printf("\n====================================================================\n");
    printf("         RELATÓRIO 7: ÁRVORE HIERÁRQUICA DETALHADA (FIGURA D)       \n");
    printf("====================================================================\n");
    print_tree_detailed(fs, fs->bloco_inode_raiz, "/", 0);
    printf("====================================================================\n\n");
}

struct InodeLinkTracker {
    int inode_block;
    int count;
    char paths[20][MAX_PATH_LEN];
};

static void find_links_recursive(struct FileSystem *fs, int dir_inode, const char *prefix,
                                struct InodeLinkTracker *trackers, int *tracker_cnt) {
    int data_blocks[160];
    int d_cnt = fs_get_data_blocks(fs, dir_inode, data_blocks, 160);
    
    for (int b = 0; b < d_cnt; b++) {
        struct DirBlock *dblock = &fs->blocos[data_blocks[b]].dir_data;
        for (int i = 0; i < dblock->qtd_entradas; i++) {
            const char *name = dblock->entradas[i].nome;
            int child_inode = dblock->entradas[i].bloco_inode;
            if (strcmp(name, ".") != 0 && strcmp(name, "..") != 0) {
                char full_path[MAX_PATH_LEN];
                if (strcmp(prefix, "/") == 0) {
                    snprintf(full_path, sizeof(full_path), "/%s", name);
                } else {
                    snprintf(full_path, sizeof(full_path), "%s/%s", prefix, name);
                }
                
                struct Inode *ino = &fs->blocos[child_inode].inode_data;
                if (ino->type != INODE_TYPE_DIR && ino->hard_links > 1) {
                    int found = -1;
                    for (int t = 0; t < *tracker_cnt && found == -1; t++) {
                        if (trackers[t].inode_block == child_inode) {
                            found = t;
                        }
                    }
                    if (found == -1) {
                        found = (*tracker_cnt)++;
                        trackers[found].inode_block = child_inode;
                        trackers[found].count = 0;
                    }
                    strncpy(trackers[found].paths[trackers[found].count++], full_path, MAX_PATH_LEN - 1);
                }
                
                if (ino->type == INODE_TYPE_DIR) {
                    find_links_recursive(fs, child_inode, full_path, trackers, tracker_cnt);
                }
            }
        }
    }
}

static void find_symlinks_recursive(struct FileSystem *fs, int dir_inode, const char *prefix) {
    int data_blocks[160];
    int d_cnt = fs_get_data_blocks(fs, dir_inode, data_blocks, 160);
    
    for (int b = 0; b < d_cnt; b++) {
        struct DirBlock *dblock = &fs->blocos[data_blocks[b]].dir_data;
        for (int i = 0; i < dblock->qtd_entradas; i++) {
            const char *name = dblock->entradas[i].nome;
            int child_inode = dblock->entradas[i].bloco_inode;
            if (strcmp(name, ".") != 0 && strcmp(name, "..") != 0) {
                char full_path[MAX_PATH_LEN];
                if (strcmp(prefix, "/") == 0) {
                    snprintf(full_path, sizeof(full_path), "/%s", name);
                } else {
                    snprintf(full_path, sizeof(full_path), "%s/%s", prefix, name);
                }
                
                struct Inode *ino = &fs->blocos[child_inode].inode_data;
                if (ino->type == INODE_TYPE_SYMLINK) {
                    printf("  -> Entrada: '%s' | Inode Próprio: %d | Aponta para Alvo: '%s'\n",
                           full_path, child_inode, ino->symlink_target);
                }
                if (ino->type == INODE_TYPE_DIR) {
                    find_symlinks_recursive(fs, child_inode, full_path);
                }
            }
        }
    }
}

/* Relatório 8: Links Físicos e Simbólicos */
void report_8_links_view(struct FileSystem *fs) {
    printf("\n====================================================================\n");
    printf("         RELATÓRIO 8: LINKS FÍSICOS E LINKS SIMBÓLICOS             \n");
    printf("====================================================================\n");
    
    printf("--- 1. LINKS FÍSICOS (HARD LINKS) ----------------------------------\n");
    struct InodeLinkTracker trackers[100];
    int tracker_cnt = 0;
    find_links_recursive(fs, fs->bloco_inode_raiz, "/", trackers, &tracker_cnt);
    
    if (tracker_cnt == 0) {
        printf("Nenhum hard link compartilhado encontrado (todos possuem link único = 1).\n");
    } else {
        for (int i = 0; i < tracker_cnt; i++) {
            printf("Inode Compartilhado: %d (Total de Ligações Físicas: %d)\n",
                   trackers[i].inode_block, trackers[i].count);
            for (int j = 0; j < trackers[i].count; j++) {
                printf("    [%d] Entrada: %s\n", j + 1, trackers[i].paths[j]);
            }
        }
    }
    
    printf("\n--- 2. LINKS SIMBÓLICOS (SOFT LINKS) --------------------------------\n");
    find_symlinks_recursive(fs, fs->bloco_inode_raiz, "/");
    printf("====================================================================\n\n");
}

void show_reports_menu(struct FileSystem *fs) {
    (void)fs;
    printf("\n============= MENU DE RELATÓRIOS DO SISTEMA =============\n");
    printf("  1. Número de blocos ocupados por um arquivo\n");
    printf("  2. Tamanho do maior arquivo que pode ser criado\n");
    printf("  3. Arquivos íntegros vs corrompidos (Badblocks)\n");
    printf("  4. Blocos perdidos no disco (Leak detector)\n");
    printf("  5. Mapa geral do estado dos blocos (Figura A)\n");
    printf("  6. Visualizador estilo Windows Explorer\n");
    printf("  7. Árvore hierárquica detalhada (Figura D)\n");
    printf("  8. Links físicos e simbólicos detalhados\n");
    printf("===========================================================\n");
    printf("Digite 'report <1-8> [argumento]' no prompt para executar.\n\n");
}
