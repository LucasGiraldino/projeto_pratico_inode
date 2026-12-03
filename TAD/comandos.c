#include "comandos.h"

/* chmod (+)(-)ugo RWX nomeArquivo */
int cmd_chmod(struct FileSystem *fs, int argc, char *argv[]) {
    int status = 0;
    if (argc < 3) {
        printf("Uso: chmod (+)(-)ugo RWX arquivo/dir\n");
        printf("     Ex: chmod +u rwx arquivo\n");
        printf("     Ex: chmod -o w arquivo\n");
        printf("     Ex: chmod 755 arquivo\n");
        status = -1;
    } else {
        char *mode_str = argv[1];
        char *target_path = argv[argc - 1];
        int inode_block = resolve_path_to_inode(fs, target_path);
        if (inode_block == -1) {
            printf("chmod: não foi possível acessar '%s': Arquivo ou diretório não encontrado\n", target_path);
            status = -1;
        } else {
            struct Inode *ino = &fs->blocos[inode_block].inode_data;
            
            /* Suporte a notação octal (ex: 755, 644) */
            if (strlen(mode_str) == 3 && mode_str[0] >= '0' && mode_str[0] <= '7') {
                int u = mode_str[0] - '0';
                int g = mode_str[1] - '0';
                int o = mode_str[2] - '0';
                
                ino->permissions[1] = (u & 4) ? 'r' : '-';
                ino->permissions[2] = (u & 2) ? 'w' : '-';
                ino->permissions[3] = (u & 1) ? 'x' : '-';
                
                ino->permissions[4] = (g & 4) ? 'r' : '-';
                ino->permissions[5] = (g & 2) ? 'w' : '-';
                ino->permissions[6] = (g & 1) ? 'x' : '-';
                
                ino->permissions[7] = (o & 4) ? 'r' : '-';
                ino->permissions[8] = (o & 2) ? 'w' : '-';
                ino->permissions[9] = (o & 1) ? 'x' : '-';
                printf("Permissões de '%s' alteradas para %s\n", target_path, ino->permissions);
                status = 0;
            } else {
                /* Notação simbólica (+/- ugo rwx) */
                char op = '+';
                char who[4] = "a";
                char perms[4] = "";
                
                int p_idx = 0;
                if (mode_str[0] == '+' || mode_str[0] == '-') {
                    op = mode_str[0];
                    strncpy(who, "ugo", 3);
                    p_idx = 1;
                } else if (mode_str[1] == '+' || mode_str[1] == '-') {
                    who[0] = mode_str[0];
                    who[1] = 0;
                    op = mode_str[1];
                    p_idx = 2;
                }
                
                if (argc >= 4) {
                    strncpy(perms, argv[2], 3);
                } else {
                    strncpy(perms, &mode_str[p_idx], 3);
                }
                
                bool apply_u = (strchr(who, 'u') != NULL || strchr(who, 'a') != NULL);
                bool apply_g = (strchr(who, 'g') != NULL || strchr(who, 'a') != NULL);
                bool apply_o = (strchr(who, 'o') != NULL || strchr(who, 'a') != NULL);
                
                bool has_r = (strchr(perms, 'r') != NULL || strchr(perms, 'R') != NULL);
                bool has_w = (strchr(perms, 'w') != NULL || strchr(perms, 'W') != NULL);
                bool has_x = (strchr(perms, 'x') != NULL || strchr(perms, 'X') != NULL);
                
                if (op == '+') {
                    if (apply_u) {
                        if (has_r) ino->permissions[1] = 'r';
                        if (has_w) ino->permissions[2] = 'w';
                        if (has_x) ino->permissions[3] = 'x';
                    }
                    if (apply_g) {
                        if (has_r) ino->permissions[4] = 'r';
                        if (has_w) ino->permissions[5] = 'w';
                        if (has_x) ino->permissions[6] = 'x';
                    }
                    if (apply_o) {
                        if (has_r) ino->permissions[7] = 'r';
                        if (has_w) ino->permissions[8] = 'w';
                        if (has_x) ino->permissions[9] = 'x';
                    }
                } else if (op == '-') {
                    if (apply_u) {
                        if (has_r) ino->permissions[1] = '-';
                        if (has_w) ino->permissions[2] = '-';
                        if (has_x) ino->permissions[3] = '-';
                    }
                    if (apply_g) {
                        if (has_r) ino->permissions[4] = '-';
                        if (has_w) ino->permissions[5] = '-';
                        if (has_x) ino->permissions[6] = '-';
                    }
                    if (apply_o) {
                        if (has_r) ino->permissions[7] = '-';
                        if (has_w) ino->permissions[8] = '-';
                        if (has_x) ino->permissions[9] = '-';
                    }
                }
                printf("Permissões de '%s' alteradas para %s\n", target_path, ino->permissions);
                status = 0;
            }
        }
    }
    return status;
}

/* vi nomeArquivo: Visualizar se não corrompido */
int cmd_vi(struct FileSystem *fs, const char *filename) {
    int status = 0;
    if (!filename || strlen(filename) == 0) {
        printf("Uso: vi nomeArquivo\n");
        status = -1;
    } else {
        int inode_block = resolve_path_to_inode(fs, filename);
        if (inode_block == -1) {
            printf("vi: arquivo '%s' não encontrado.\n", filename);
            status = -1;
        } else if (fs->blocos[inode_block].inode_data.type == INODE_TYPE_DIR) {
            printf("vi: '%s' é um diretório, não um arquivo regular.\n", filename);
            status = -1;
        } else if (fs_check_corrupted(fs, inode_block)) {
            printf("ERRO: O arquivo '%s' está CORROMPIDO por blocos defeituosos (bad blocks)!\n", filename);
            status = -1;
        } else {
            printf("Arquivo '%s' visualizado com sucesso.\n", filename);
            status = 0;
        }
    }
    return status;
}

/* ls / ls -l */
int cmd_ls(struct FileSystem *fs, int argc, char *argv[]) {
    int status = 0;
    bool long_format = false;
    const char *target_path = ".";
    
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-l") == 0) {
            long_format = true;
        } else if (argv[i][0] != '-') {
            target_path = argv[i];
        }
    }
    
    int dir_inode = resolve_path_to_inode(fs, target_path);
    if (dir_inode == -1) {
        printf("ls: não foi possível acessar '%s': Arquivo ou diretório não encontrado\n", target_path);
        status = -1;
    } else if (fs->blocos[dir_inode].inode_data.type != INODE_TYPE_DIR) {
        struct Inode *ino = &fs->blocos[dir_inode].inode_data;
        if (long_format) {
            printf("%s  %2d  %-8s %-8s %6d  %s %s  %s\n",
                   ino->permissions, ino->hard_links, ino->owner, ino->group,
                   ino->size_bytes, ino->date, ino->time, target_path);
        } else {
            printf("%s\n", target_path);
        }
        status = 0;
    } else {
        int data_blocks[160];
        int num_blocks = fs_get_data_blocks(fs, dir_inode, data_blocks, 160);
        int total_files = 0;
        
        for (int b = 0; b < num_blocks; b++) {
            struct DirBlock *dblock = &fs->blocos[data_blocks[b]].dir_data;
            for (int i = 0; i < dblock->qtd_entradas; i++) {
                total_files++;
                int item_inode = dblock->entradas[i].bloco_inode;
                struct Inode *ino = &fs->blocos[item_inode].inode_data;
                
                if (long_format) {
                    if (ino->type == INODE_TYPE_SYMLINK) {
                        printf("%s  %2d  %-8s %-8s %6d  %s %s  %s -> %s\n",
                               ino->permissions, ino->hard_links, ino->owner, ino->group,
                               ino->size_bytes, ino->date, ino->time,
                               dblock->entradas[i].nome, ino->symlink_target);
                    } else {
                        printf("%s  %2d  %-8s %-8s %6d  %s %s  %s\n",
                               ino->permissions, ino->hard_links, ino->owner, ino->group,
                               ino->size_bytes, ino->date, ino->time,
                               dblock->entradas[i].nome);
                    }
                } else {
                    printf("%-16s ", dblock->entradas[i].nome);
                    if (total_files % 4 == 0) printf("\n");
                }
            }
        }
        if (!long_format && total_files % 4 != 0) printf("\n");
        status = 0;
    }
    return status;
}

/* mkdir NomeDir */
int cmd_mkdir(struct FileSystem *fs, const char *dirname) {
    int status = 0;
    if (!dirname || strlen(dirname) == 0) {
        printf("Uso: mkdir NomeDir\n");
        status = -1;
    } else {
        int parent_inode;
        char basename[MAX_NAME_LEN];
        if (resolve_parent_and_basename(fs, dirname, &parent_inode, basename) != 0) {
            printf("mkdir: caminho inválido '%s'\n", dirname);
            status = -1;
        } else if (dir_find_entry(fs, parent_inode, basename) != -1) {
            printf("mkdir: não foi possível criar o diretório '%s': Arquivo já existe\n", dirname);
            status = -1;
        } else {
            int new_dir_inode = fs_create_inode(fs, INODE_TYPE_DIR, "drwxr-xr-x", "aluno", "alunos", fs->tam_bloco);
            if (new_dir_inode < 0) {
                printf("mkdir: sem espaço para criar novo inode\n");
                status = -1;
            } else {
                fs->blocos[new_dir_inode].inode_data.hard_links = 2;
                int new_data_block = fs_alloc_block(fs, BLOCK_TYPE_DATA);
                if (new_data_block < 0) {
                    fs_free_block(fs, new_dir_inode);
                    printf("mkdir: sem espaço para bloco de dados\n");
                    status = -1;
                } else {
                    fs->blocos[new_dir_inode].inode_data.direct[0] = new_data_block;
                    struct DirBlock *dblock = &fs->blocos[new_data_block].dir_data;
                    dblock->qtd_entradas = 2;
                    strcpy(dblock->entradas[0].nome, ".");
                    dblock->entradas[0].bloco_inode = new_dir_inode;
                    strcpy(dblock->entradas[1].nome, "..");
                    dblock->entradas[1].bloco_inode = parent_inode;
                    
                    if (dir_add_entry(fs, parent_inode, basename, new_dir_inode) != 0) {
                        fs_free_block(fs, new_data_block);
                        fs_free_block(fs, new_dir_inode);
                        printf("mkdir: falha ao inserir entrada no diretório pai\n");
                        status = -1;
                    } else {
                        fs->blocos[parent_inode].inode_data.hard_links++;
                        printf("Diretório '%s' criado com sucesso (Inode: %d, Bloco: %d).\n",
                               dirname, new_dir_inode, new_data_block);
                        status = 0;
                    }
                }
            }
        }
    }
    return status;
}

/* rmdir NomeDir */
int cmd_rmdir(struct FileSystem *fs, const char *dirname) {
    int status = 0;
    if (!dirname || strlen(dirname) == 0) {
        printf("Uso: rmdir NomeDir\n");
        status = -1;
    } else {
        int parent_inode;
        char basename[MAX_NAME_LEN];
        if (resolve_parent_and_basename(fs, dirname, &parent_inode, basename) != 0) {
            printf("rmdir: caminho inválido '%s'\n", dirname);
            status = -1;
        } else {
            int target_inode = dir_find_entry(fs, parent_inode, basename);
            if (target_inode == -1) {
                printf("rmdir: falha ao remover '%s': Arquivo ou diretório não encontrado\n", dirname);
                status = -1;
            } else if (fs->blocos[target_inode].inode_data.type != INODE_TYPE_DIR) {
                printf("rmdir: falha ao remover '%s': Não é um diretório\n", dirname);
                status = -1;
            } else if (!dir_is_empty(fs, target_inode)) {
                printf("rmdir: falha ao remover '%s': Diretório não está vazio\n", dirname);
                status = -1;
            } else {
                fs_free_file_blocks(fs, target_inode);
                fs_free_block(fs, target_inode);
                dir_remove_entry(fs, parent_inode, basename);
                fs->blocos[parent_inode].inode_data.hard_links--;
                printf("Diretório '%s' removido com sucesso.\n", dirname);
                status = 0;
            }
        }
    }
    return status;
}

/* rm NomeArq */
int cmd_rm(struct FileSystem *fs, const char *filename) {
    int status = 0;
    if (!filename || strlen(filename) == 0) {
        printf("Uso: rm NomeArq\n");
        status = -1;
    } else {
        int parent_inode;
        char basename[MAX_NAME_LEN];
        if (resolve_parent_and_basename(fs, filename, &parent_inode, basename) != 0) {
            printf("rm: caminho inválido '%s'\n", filename);
            status = -1;
        } else {
            int target_inode = dir_find_entry(fs, parent_inode, basename);
            if (target_inode == -1) {
                printf("rm: não foi possível remover '%s': Arquivo não encontrado\n", filename);
                status = -1;
            } else if (fs->blocos[target_inode].inode_data.type == INODE_TYPE_DIR) {
                printf("rm: não é possível remover '%s': É um diretório (use rmdir)\n", filename);
                status = -1;
            } else {
                dir_remove_entry(fs, parent_inode, basename);
                struct Inode *ino = &fs->blocos[target_inode].inode_data;
                ino->hard_links--;
                if (ino->hard_links <= 0) {
                    fs_free_file_blocks(fs, target_inode);
                    fs_free_block(fs, target_inode);
                    printf("Arquivo '%s' removido e blocos liberados com sucesso.\n", filename);
                } else {
                    printf("Entrada '%s' removida (links físicos restantes: %d).\n", filename, ino->hard_links);
                }
                status = 0;
            }
        }
    }
    return status;
}

/* cd NomeDir */
int cmd_cd(struct FileSystem *fs, const char *path) {
    int status = 0;
    if (!path || strlen(path) == 0) {
        fs->bloco_inode_atual = fs->bloco_inode_raiz;
        strcpy(fs->caminho_atual, "/");
        status = 0;
    } else {
        int target_inode = resolve_path_to_inode(fs, path);
        if (target_inode == -1) {
            printf("cd: %s: Arquivo ou diretório não encontrado\n", path);
            status = -1;
        } else if (fs->blocos[target_inode].inode_data.type != INODE_TYPE_DIR) {
            printf("cd: %s: Não é um diretório\n", path);
            status = -1;
        } else {
            fs->bloco_inode_atual = target_inode;
            if (path[0] == '/') {
                strncpy(fs->caminho_atual, path, MAX_PATH_LEN - 1);
                fs->caminho_atual[MAX_PATH_LEN - 1] = 0;
            } else if (strcmp(path, ".") == 0) {
                /* Permanece */
            } else if (strcmp(path, "..") == 0) {
                if (strcmp(fs->caminho_atual, "/") != 0) {
                    char *last_slash = strrchr(fs->caminho_atual, '/');
                    if (last_slash == fs->caminho_atual) {
                        fs->caminho_atual[1] = 0;
                    } else if (last_slash != NULL) {
                        *last_slash = 0;
                    }
                }
            } else {
                if (strcmp(fs->caminho_atual, "/") == 0) {
                    snprintf(fs->caminho_atual, MAX_PATH_LEN, "/%s", path);
                } else {
                    size_t len = strlen(fs->caminho_atual);
                    snprintf(fs->caminho_atual + len, MAX_PATH_LEN - len, "/%s", path);
                }
            }
            status = 0;
        }
    }
    return status;
}

/* link -h e link -s */
int cmd_link(struct FileSystem *fs, const char *flag, const char *origem, const char *destino) {
    int status = 0;
    if (!flag || !origem || !destino) {
        printf("Uso: link -h nomeOrigem nomeDestino (físico)\n");
        printf("     link -s nomeOrigem nomeDestino (simbólico)\n");
        status = -1;
    } else {
        int orig_inode = resolve_path_to_inode(fs, origem);
        if (orig_inode == -1) {
            printf("link: arquivo de origem '%s' não encontrado\n", origem);
            status = -1;
        } else {
            int dest_parent;
            char dest_name[MAX_NAME_LEN];
            if (resolve_parent_and_basename(fs, destino, &dest_parent, dest_name) != 0) {
                printf("link: caminho de destino inválido '%s'\n", destino);
                status = -1;
            } else if (dir_find_entry(fs, dest_parent, dest_name) != -1) {
                printf("link: arquivo de destino '%s' já existe\n", destino);
                status = -1;
            } else if (strcmp(flag, "-h") == 0) {
                if (fs->blocos[orig_inode].inode_data.type == INODE_TYPE_DIR) {
                    printf("link: não é permitido criar hard link para diretórios\n");
                    status = -1;
                } else if (dir_add_entry(fs, dest_parent, dest_name, orig_inode) != 0) {
                    printf("link: falha ao criar link físico\n");
                    status = -1;
                } else {
                    fs->blocos[orig_inode].inode_data.hard_links++;
                    printf("Link físico '%s' criado apontando para o Inode %d (links: %d).\n",
                           destino, orig_inode, fs->blocos[orig_inode].inode_data.hard_links);
                    status = 0;
                }
            } else if (strcmp(flag, "-s") == 0) {
                int sym_inode = fs_create_inode(fs, INODE_TYPE_SYMLINK, "lrwxrwxrwx", "aluno", "alunos", (int)strlen(origem));
                if (sym_inode < 0) {
                    printf("link: sem espaço para criar inode do link simbólico\n");
                    status = -1;
                } else {
                    strncpy(fs->blocos[sym_inode].inode_data.symlink_target, origem, MAX_PATH_LEN - 1);
                    fs->blocos[sym_inode].inode_data.symlink_target[MAX_PATH_LEN - 1] = 0;
                    if (dir_add_entry(fs, dest_parent, dest_name, sym_inode) != 0) {
                        fs_free_block(fs, sym_inode);
                        printf("link: falha ao adicionar link simbólico no diretório\n");
                        status = -1;
                    } else {
                        printf("Link simbólico '%s' -> '%s' criado com sucesso (Inode: %d).\n",
                               destino, origem, sym_inode);
                        status = 0;
                    }
                }
            } else {
                printf("link: opção inválida '%s'. Use -h ou -s\n", flag);
                status = -1;
            }
        }
    }
    return status;
}

/* unlink -h e unlink -s */
int cmd_unlink(struct FileSystem *fs, const char *flag, const char *linkname) {
    int status = 0;
    if (!flag || !linkname) {
        printf("Uso: unlink -h nomeLink\n");
        printf("     unlink -s nomeLink\n");
        status = -1;
    } else {
        int parent_inode;
        char basename[MAX_NAME_LEN];
        if (resolve_parent_and_basename(fs, linkname, &parent_inode, basename) != 0) {
            printf("unlink: caminho inválido '%s'\n", linkname);
            status = -1;
        } else {
            int target_inode = dir_find_entry(fs, parent_inode, basename);
            if (target_inode == -1) {
                printf("unlink: '%s' não encontrado\n", linkname);
                status = -1;
            } else if (strcmp(flag, "-h") == 0) {
                dir_remove_entry(fs, parent_inode, basename);
                fs->blocos[target_inode].inode_data.hard_links--;
                if (fs->blocos[target_inode].inode_data.hard_links <= 0) {
                    fs_free_file_blocks(fs, target_inode);
                    fs_free_block(fs, target_inode);
                    printf("Link físico '%s' removido (último link: arquivo excluído e blocos liberados).\n", linkname);
                } else {
                    printf("Link físico '%s' removido (restam %d links).\n",
                           linkname, fs->blocos[target_inode].inode_data.hard_links);
                }
                status = 0;
            } else if (strcmp(flag, "-s") == 0) {
                if (fs->blocos[target_inode].inode_data.type != INODE_TYPE_SYMLINK) {
                    printf("unlink: '%s' não é um link simbólico\n", linkname);
                    status = -1;
                } else {
                    dir_remove_entry(fs, parent_inode, basename);
                    fs_free_block(fs, target_inode);
                    printf("Link simbólico '%s' removido com sucesso.\n", linkname);
                    status = 0;
                }
            } else {
                printf("unlink: opção inválida '%s'. Use -h ou -s\n", flag);
                status = -1;
            }
        }
    }
    return status;
}

/* bad numeroBloco */
int cmd_bad(struct FileSystem *fs, int block_num) {
    int status = 0;
    if (block_num < 0 || block_num >= fs->total_blocos) {
        printf("bad: número de bloco %d fora dos limites (0 a %d)\n", block_num, fs->total_blocos - 1);
        status = -1;
    } else {
        char prev_type = fs->blocos[block_num].tipo;
        fs->blocos[block_num].tipo = BLOCK_TYPE_BAD;
        
        printf("Bloco %d marcado como 'B' (Bad Block). Estado anterior: '%c'\n", block_num, prev_type);
        if (prev_type == BLOCK_TYPE_DATA || prev_type == BLOCK_TYPE_INODE) {
            printf("ATENÇÃO: O bloco %d pertencia a dados/inode. O arquivo associado agora está CORROMPIDO!\n", block_num);
        }
        status = 0;
    }
    return status;
}

/* touch NomeArquivo TamanhoBytes */
int cmd_touch(struct FileSystem *fs, const char *filename, int size_bytes) {
    int status = 0;
    if (!filename || strlen(filename) == 0) {
        printf("Uso: touch NomeArquivo [TamanhoBytes]\n");
        status = -1;
    } else {
        if (size_bytes < 0) size_bytes = 0;
        
        int parent_inode;
        char basename[MAX_NAME_LEN];
        if (resolve_parent_and_basename(fs, filename, &parent_inode, basename) != 0) {
            printf("touch: caminho inválido '%s'\n", filename);
            status = -1;
        } else if (dir_find_entry(fs, parent_inode, basename) != -1) {
            printf("touch: arquivo '%s' já existe\n", filename);
            status = -1;
        } else {
            int num_blocks = 0;
            if (size_bytes > 0) {
                num_blocks = (size_bytes + fs->tam_bloco - 1) / fs->tam_bloco;
            } else {
                num_blocks = 1;
            }
            
            int new_inode = fs_create_inode(fs, INODE_TYPE_FILE, "-rw-r--r--", "aluno", "alunos", size_bytes);
            if (new_inode < 0) {
                printf("touch: sem espaço para criar inode\n");
                status = -1;
            } else {
                int alloc_ok = 1;
                if (num_blocks > 0) {
                    if (fs_alloc_file_blocks(fs, new_inode, num_blocks) != 0) {
                        fs_free_block(fs, new_inode);
                        printf("touch: espaço insuficiente para alocar %d blocos\n", num_blocks);
                        status = -1;
                        alloc_ok = 0;
                    }
                }
                if (alloc_ok) {
                    if (dir_add_entry(fs, parent_inode, basename, new_inode) != 0) {
                        fs_free_file_blocks(fs, new_inode);
                        fs_free_block(fs, new_inode);
                        printf("touch: falha ao adicionar entrada no diretório\n");
                        status = -1;
                    } else {
                        printf("Arquivo '%s' criado com sucesso! Tamanho: %d bytes (%d blocos alocados). Inode: %d\n",
                               filename, size_bytes, num_blocks, new_inode);
                        status = 0;
                    }
                }
            }
        }
    }
    return status;
}

/* df */
int cmd_df(struct FileSystem *fs) {
    int free_cnt = 0;
    int bad_cnt = 0;
    int inode_cnt = 0;
    int data_cnt = 0;
    
    for (int i = 0; i < fs->total_blocos; i++) {
        if (fs->blocos[i].tipo == BLOCK_TYPE_FREE) {
            free_cnt++;
        } else if (fs->blocos[i].tipo == BLOCK_TYPE_BAD) {
            bad_cnt++;
        } else if (fs->blocos[i].tipo == BLOCK_TYPE_INODE) {
            inode_cnt++;
        } else if (fs->blocos[i].tipo == BLOCK_TYPE_DATA) {
            data_cnt++;
        }
    }
    
    int used_cnt = inode_cnt + data_cnt;
    long total_bytes = (long)fs->total_blocos * fs->tam_bloco;
    long used_bytes = (long)used_cnt * fs->tam_bloco;
    long free_bytes = (long)free_cnt * fs->tam_bloco;
    long bad_bytes = (long)bad_cnt * fs->tam_bloco;
    
    printf("====================================================================\n");
    printf("              DISCO: RESUMO DE ESPAÇO (COMANDO DF)                  \n");
    printf("====================================================================\n");
    printf("Tamanho do Bloco: %d bytes\n", fs->tam_bloco);
    printf("Capacidade Total: %d blocos (%ld bytes)\n", fs->total_blocos, total_bytes);
    printf("--------------------------------------------------------------------\n");
    printf("Espaço Ocupado:   %4d blocos (%8ld bytes) [%5.1f%%]\n",
           used_cnt, used_bytes, (used_cnt * 100.0) / fs->total_blocos);
    printf("  -> Inodes:      %4d blocos (%8ld bytes)\n", inode_cnt, (long)inode_cnt * fs->tam_bloco);
    printf("  -> Dados:       %4d blocos (%8ld bytes)\n", data_cnt, (long)data_cnt * fs->tam_bloco);
    printf("Espaço Livre:     %4d blocos (%8ld bytes) [%5.1f%%]\n",
           free_cnt, free_bytes, (free_cnt * 100.0) / fs->total_blocos);
    printf("Blocos Bad:       %4d blocos (%8ld bytes) [%5.1f%%]\n",
           bad_cnt, bad_bytes, (bad_cnt * 100.0) / fs->total_blocos);
    printf("Itens na Pilha Livre: %d\n", stack_size(&fs->pilha_livres));
    printf("====================================================================\n");
    return 0;
}

int cmd_pwd(struct FileSystem *fs) {
    printf("%s\n", fs->caminho_atual);
    return 0;
}

void cmd_help(void) {
    printf("\n===================== COMANDOS DO SISTEMA INODE =====================\n");
    printf("  chmod (+)(-)ugo RWX arq  : Altera permissões de arquivos/diretórios\n");
    printf("  vi nomeArquivo           : Visualiza arquivo regular (checa integridade)\n");
    printf("  ls [-l] [caminho]        : Lista arquivos e atributos\n");
    printf("  mkdir NomeDir            : Cria diretório\n");
    printf("  rmdir NomeDir            : Remove diretório vazio\n");
    printf("  rm NomeArq               : Remove arquivo ou link\n");
    printf("  cd NomeDir ou . ou ..    : Navega na árvore de diretórios\n");
    printf("  pwd                      : Exibe o caminho do diretório atual\n");
    printf("  link -h origem destino   : Cria hard link (ligação física)\n");
    printf("  link -s origem destino   : Cria soft link (link simbólico)\n");
    printf("  unlink -h nomeLink       : Remove link físico\n");
    printf("  unlink -s nomeLink       : Remove link simbólico\n");
    printf("  bad numeroBloco          : Marca bloco como defeituoso ('B')\n");
    printf("  touch NomeArq [tamanho]  : Cria arquivo regular com tamanho em bytes\n");
    printf("  df                       : Apresenta espaço livre e ocupado em bytes\n");
    printf("  report <1 a 8>           : Exibe relatórios especiais do trabalho\n");
    printf("  loadsample               : Carrega o disco de exemplo das figuras do PDF\n");
    printf("  clear                    : Limpa a tela\n");
    printf("  exit / sair              : Encerra o simulador\n");
    printf("=====================================================================\n\n");
}
