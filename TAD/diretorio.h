#ifndef DIRETORIO_H
#define DIRETORIO_H

#include "tipos.h"
#include "disco.h"

/* Operações em Diretórios com paginação de blocos (máx 10 entradas por bloco) */
int dir_add_entry(struct FileSystem *fs, int dir_inode_block, const char *name, int target_inode_block);
int dir_remove_entry(struct FileSystem *fs, int dir_inode_block, const char *name);
int dir_find_entry(struct FileSystem *fs, int dir_inode_block, const char *name);
bool dir_is_empty(struct FileSystem *fs, int dir_inode_block);
int dir_count_entries(struct FileSystem *fs, int dir_inode_block);

/* Resolução de Caminhos */
int resolve_path_to_inode(struct FileSystem *fs, const char *path);
int resolve_parent_and_basename(struct FileSystem *fs, const char *path,
                                int *parent_inode, char *basename);

#endif /* DIRETORIO_H */
