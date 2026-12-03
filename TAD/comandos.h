#ifndef COMANDOS_H
#define COMANDOS_H

#include "tipos.h"
#include "disco.h"
#include "diretorio.h"

/* Comandos do Sistema de Arquivos */
int cmd_chmod(struct FileSystem *fs, int argc, char *argv[]);
int cmd_vi(struct FileSystem *fs, const char *filename);
int cmd_ls(struct FileSystem *fs, int argc, char *argv[]);
int cmd_mkdir(struct FileSystem *fs, const char *dirname);
int cmd_rmdir(struct FileSystem *fs, const char *dirname);
int cmd_rm(struct FileSystem *fs, const char *filename);
int cmd_cd(struct FileSystem *fs, const char *path);
int cmd_link(struct FileSystem *fs, const char *flag, const char *origem, const char *destino);
int cmd_unlink(struct FileSystem *fs, const char *flag, const char *linkname);
int cmd_bad(struct FileSystem *fs, int block_num);
int cmd_touch(struct FileSystem *fs, const char *filename, int size_bytes);
int cmd_df(struct FileSystem *fs);
int cmd_pwd(struct FileSystem *fs);
void cmd_help(void);

#endif /* COMANDOS_H */
