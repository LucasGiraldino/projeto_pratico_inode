#ifndef DISCO_H
#define DISCO_H

#include "tipos.h"

/* Funções da Pilha de Blocos Livres */
void stack_init(struct FreeStack *s, int capacity);
int stack_push(struct FreeStack *s, int block_num);
int stack_pop(struct FreeStack *s);
void stack_shuffle(struct FreeStack *s);
int stack_size(const struct FreeStack *s);

/* Funções de Inicialização e Alocação */
void fs_init(struct FileSystem *fs, int total_blocks, int block_size);
int fs_alloc_block(struct FileSystem *fs, char type);
void fs_free_block(struct FileSystem *fs, int block_num);

/* Manipulação de Inodes e Ponteiros */
void get_current_date_str(char *date_buf);
void get_current_time_str(char *time_buf);
int fs_create_inode(struct FileSystem *fs, int type, const char *permissions,
                    const char *owner, const char *group, int size_bytes);
int fs_alloc_file_blocks(struct FileSystem *fs, int inode_block, int num_blocks);
int fs_get_data_blocks(struct FileSystem *fs, int inode_block, int *block_list, int max_blocks);
void fs_get_all_blocks(struct FileSystem *fs, int inode_block,
                       int *data_blocks, int *data_count,
                       int *indirect_blocks, int *indirect_count);
void fs_free_file_blocks(struct FileSystem *fs, int inode_block);
bool fs_check_corrupted(struct FileSystem *fs, int inode_block);

#endif /* DISCO_H */
