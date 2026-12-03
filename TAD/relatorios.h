#ifndef RELATORIOS_H
#define RELATORIOS_H

#include "tipos.h"
#include "disco.h"
#include "diretorio.h"

/* Os 8 Relatórios Especiais do Trabalho Prático */
void report_1_file_blocks(struct FileSystem *fs, const char *filename);
void report_2_max_file_size(struct FileSystem *fs);
void report_3_integrity_check(struct FileSystem *fs);
void report_4_lost_blocks(struct FileSystem *fs);
void report_5_disk_dump(struct FileSystem *fs);
void report_6_explorer_view(struct FileSystem *fs);
void report_7_tree_detailed(struct FileSystem *fs);
void report_8_links_view(struct FileSystem *fs);

void show_reports_menu(struct FileSystem *fs);

#endif /* RELATORIOS_H */
