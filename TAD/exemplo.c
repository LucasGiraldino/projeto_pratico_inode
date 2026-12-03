#include "exemplo.h"

void load_sample_disk(struct FileSystem *fs) {
    fs_init(fs, 1000, 10);
    
    /* 1. Readme.txt: Inode 16 -> 7, 12, 23, 26, 1 (diretos) e 58 (via indireto 45) */
    fs->blocos[16].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_readme = &fs->blocos[16].inode_data;
    strcpy(ino_readme->permissions, "-rw-r--r--");
    strcpy(ino_readme->date, "04/09/2026");
    strcpy(ino_readme->time, "10:15:00");
    ino_readme->size_bytes = 60;
    strcpy(ino_readme->owner, "aluno");
    strcpy(ino_readme->group, "alunos");
    ino_readme->hard_links = 1;
    ino_readme->type = INODE_TYPE_FILE;
    ino_readme->direct[0] = 7;
    ino_readme->direct[1] = 12;
    ino_readme->direct[2] = 23;
    ino_readme->direct[3] = 26;
    ino_readme->direct[4] = 1;
    ino_readme->single_indirect = 45;
    ino_readme->double_indirect = -1;
    ino_readme->triple_indirect = -1;
    
    fs->blocos[7].tipo = BLOCK_TYPE_DATA;
    fs->blocos[12].tipo = BLOCK_TYPE_DATA;
    fs->blocos[23].tipo = BLOCK_TYPE_DATA;
    fs->blocos[26].tipo = BLOCK_TYPE_DATA;
    fs->blocos[1].tipo = BLOCK_TYPE_DATA;
    
    fs->blocos[45].tipo = BLOCK_TYPE_INODE;
    for (int i = 0; i < NUM_EXT_PTRS; i++) fs->blocos[45].ext_inode.ponteiros[i] = -1;
    fs->blocos[45].ext_inode.ponteiros[0] = 58;
    fs->blocos[58].tipo = BLOCK_TYPE_DATA;
    
    /* 2. Ícone.gif: Inode 14 -> 63, 51, 46 */
    fs->blocos[14].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_icone = &fs->blocos[14].inode_data;
    strcpy(ino_icone->permissions, "-rw-r--r--");
    strcpy(ino_icone->date, "04/09/2026");
    strcpy(ino_icone->time, "10:20:00");
    ino_icone->size_bytes = 30;
    strcpy(ino_icone->owner, "aluno");
    strcpy(ino_icone->group, "alunos");
    ino_icone->hard_links = 1;
    ino_icone->type = INODE_TYPE_FILE;
    ino_icone->direct[0] = 63;
    ino_icone->direct[1] = 51;
    ino_icone->direct[2] = 46;
    for (int i = 3; i < 5; i++) ino_icone->direct[i] = -1;
    ino_icone->single_indirect = -1;
    ino_icone->double_indirect = -1;
    ino_icone->triple_indirect = -1;
    fs->blocos[63].tipo = BLOCK_TYPE_DATA;
    fs->blocos[51].tipo = BLOCK_TYPE_DATA;
    fs->blocos[46].tipo = BLOCK_TYPE_DATA;
    
    /* 3. programa: Inode 3 -> 19 */
    fs->blocos[3].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_prog = &fs->blocos[3].inode_data;
    strcpy(ino_prog->permissions, "-rwxr-xr-x");
    strcpy(ino_prog->date, "04/09/2026");
    strcpy(ino_prog->time, "10:25:00");
    ino_prog->size_bytes = 10;
    strcpy(ino_prog->owner, "aluno");
    strcpy(ino_prog->group, "alunos");
    ino_prog->hard_links = 1;
    ino_prog->type = INODE_TYPE_FILE;
    ino_prog->direct[0] = 19;
    for (int i = 1; i < 5; i++) ino_prog->direct[i] = -1;
    ino_prog->single_indirect = -1;
    ino_prog->double_indirect = -1;
    ino_prog->triple_indirect = -1;
    fs->blocos[19].tipo = BLOCK_TYPE_DATA;
    
    /* 4. Retrato.jpg: Inode 29 -> 36, 20, 33 */
    fs->blocos[29].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_retrato = &fs->blocos[29].inode_data;
    strcpy(ino_retrato->permissions, "-rw-r--r--");
    strcpy(ino_retrato->date, "04/09/2026");
    strcpy(ino_retrato->time, "10:30:00");
    ino_retrato->size_bytes = 30;
    strcpy(ino_retrato->owner, "aluno");
    strcpy(ino_retrato->group, "alunos");
    ino_retrato->hard_links = 1;
    ino_retrato->type = INODE_TYPE_FILE;
    ino_retrato->direct[0] = 36;
    ino_retrato->direct[1] = 20;
    ino_retrato->direct[2] = 33;
    for (int i = 3; i < 5; i++) ino_retrato->direct[i] = -1;
    ino_retrato->single_indirect = -1;
    ino_retrato->double_indirect = -1;
    ino_retrato->triple_indirect = -1;
    fs->blocos[36].tipo = BLOCK_TYPE_DATA;
    fs->blocos[20].tipo = BLOCK_TYPE_DATA;
    fs->blocos[33].tipo = BLOCK_TYPE_DATA;
    
    /* 5. Relat.pdf: Inode 6 -> 17, 28, 11, 53, 59, 72, 10, 13 (8 blocos) */
    fs->blocos[6].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_relat = &fs->blocos[6].inode_data;
    strcpy(ino_relat->permissions, "-rw-r--r--");
    strcpy(ino_relat->date, "04/09/2026");
    strcpy(ino_relat->time, "10:35:00");
    ino_relat->size_bytes = 80;
    strcpy(ino_relat->owner, "aluno");
    strcpy(ino_relat->group, "alunos");
    ino_relat->hard_links = 1;
    ino_relat->type = INODE_TYPE_FILE;
    ino_relat->direct[0] = 17;
    ino_relat->direct[1] = 28;
    ino_relat->direct[2] = 11;
    ino_relat->direct[3] = 53;
    ino_relat->direct[4] = 59;
    ino_relat->single_indirect = 65;
    ino_relat->double_indirect = -1;
    ino_relat->triple_indirect = -1;
    fs->blocos[17].tipo = BLOCK_TYPE_DATA;
    fs->blocos[28].tipo = BLOCK_TYPE_DATA;
    fs->blocos[11].tipo = BLOCK_TYPE_DATA;
    fs->blocos[53].tipo = BLOCK_TYPE_DATA;
    fs->blocos[59].tipo = BLOCK_TYPE_DATA;
    fs->blocos[65].tipo = BLOCK_TYPE_INODE;
    for (int i = 0; i < 5; i++) fs->blocos[65].ext_inode.ponteiros[i] = -1;
    fs->blocos[65].ext_inode.ponteiros[0] = 72;
    fs->blocos[65].ext_inode.ponteiros[1] = 10;
    fs->blocos[65].ext_inode.ponteiros[2] = 13;
    fs->blocos[72].tipo = BLOCK_TYPE_DATA;
    fs->blocos[10].tipo = BLOCK_TYPE_DATA;
    fs->blocos[13].tipo = BLOCK_TYPE_DATA;
    
    /* 6. Format.exe: Inode 31 -> 37 */
    fs->blocos[31].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_format = &fs->blocos[31].inode_data;
    strcpy(ino_format->permissions, "-rwxr-xr-x");
    strcpy(ino_format->date, "04/09/2026");
    strcpy(ino_format->time, "10:40:00");
    ino_format->size_bytes = 10;
    strcpy(ino_format->owner, "aluno");
    strcpy(ino_format->group, "alunos");
    ino_format->hard_links = 1;
    ino_format->type = INODE_TYPE_FILE;
    ino_format->direct[0] = 37;
    for (int i = 1; i < 5; i++) ino_format->direct[i] = -1;
    ino_format->single_indirect = -1;
    ino_format->double_indirect = -1;
    ino_format->triple_indirect = -1;
    fs->blocos[37].tipo = BLOCK_TYPE_DATA;
    
    /* 7. Carta.doc: Inode 67 -> 60, 44 */
    fs->blocos[67].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_carta = &fs->blocos[67].inode_data;
    strcpy(ino_carta->permissions, "-rw-r--r--");
    strcpy(ino_carta->date, "04/09/2026");
    strcpy(ino_carta->time, "10:45:00");
    ino_carta->size_bytes = 20;
    strcpy(ino_carta->owner, "aluno");
    strcpy(ino_carta->group, "alunos");
    ino_carta->hard_links = 1;
    ino_carta->type = INODE_TYPE_FILE;
    ino_carta->direct[0] = 60;
    ino_carta->direct[1] = 44;
    for (int i = 2; i < 5; i++) ino_carta->direct[i] = -1;
    ino_carta->single_indirect = -1;
    ino_carta->double_indirect = -1;
    ino_carta->triple_indirect = -1;
    fs->blocos[60].tipo = BLOCK_TYPE_DATA;
    fs->blocos[44].tipo = BLOCK_TYPE_DATA;
    
    /* 8. Programa.c: Inode 73 -> 27, 55 */
    fs->blocos[73].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_pgmc = &fs->blocos[73].inode_data;
    strcpy(ino_pgmc->permissions, "-rw-r--r--");
    strcpy(ino_pgmc->date, "04/09/2026");
    strcpy(ino_pgmc->time, "10:50:00");
    ino_pgmc->size_bytes = 20;
    strcpy(ino_pgmc->owner, "aluno");
    strcpy(ino_pgmc->group, "alunos");
    ino_pgmc->hard_links = 1;
    ino_pgmc->type = INODE_TYPE_FILE;
    ino_pgmc->direct[0] = 27;
    ino_pgmc->direct[1] = 55;
    for (int i = 2; i < 5; i++) ino_pgmc->direct[i] = -1;
    ino_pgmc->single_indirect = -1;
    ino_pgmc->double_indirect = -1;
    ino_pgmc->triple_indirect = -1;
    fs->blocos[27].tipo = BLOCK_TYPE_DATA;
    fs->blocos[55].tipo = BLOCK_TYPE_DATA;
    
    /* 9. Diretório Boot: Inode 4 -> Bloco de dados 70 */
    fs->blocos[4].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_boot = &fs->blocos[4].inode_data;
    strcpy(ino_boot->permissions, "drwxr-xr-x");
    strcpy(ino_boot->date, "04/09/2026");
    strcpy(ino_boot->time, "10:00:00");
    ino_boot->size_bytes = 30;
    strcpy(ino_boot->owner, "root");
    strcpy(ino_boot->group, "root");
    ino_boot->hard_links = 2;
    ino_boot->type = INODE_TYPE_DIR;
    ino_boot->direct[0] = 70;
    for (int i = 1; i < 5; i++) ino_boot->direct[i] = -1;
    ino_boot->single_indirect = -1;
    ino_boot->double_indirect = -1;
    ino_boot->triple_indirect = -1;
    
    fs->blocos[70].tipo = BLOCK_TYPE_DATA;
    struct DirBlock *d_boot = &fs->blocos[70].dir_data;
    d_boot->qtd_entradas = 3;
    strcpy(d_boot->entradas[0].nome, ".");
    d_boot->entradas[0].bloco_inode = 4;
    strcpy(d_boot->entradas[1].nome, "..");
    d_boot->entradas[1].bloco_inode = fs->bloco_inode_raiz;
    strcpy(d_boot->entradas[2].nome, "kernel");
    d_boot->entradas[2].bloco_inode = 35;
    
    fs->blocos[35].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_kernel = &fs->blocos[35].inode_data;
    strcpy(ino_kernel->permissions, "-rwxr-xr-x");
    strcpy(ino_kernel->date, "04/09/2026");
    strcpy(ino_kernel->time, "09:00:00");
    ino_kernel->size_bytes = 20;
    strcpy(ino_kernel->owner, "root");
    strcpy(ino_kernel->group, "root");
    ino_kernel->hard_links = 1;
    ino_kernel->type = INODE_TYPE_FILE;
    ino_kernel->direct[0] = 82;
    for (int i = 1; i < 5; i++) ino_kernel->direct[i] = -1;
    ino_kernel->single_indirect = -1;
    ino_kernel->double_indirect = -1;
    ino_kernel->triple_indirect = -1;
    fs->blocos[82].tipo = BLOCK_TYPE_DATA;
    
    /* 10. Diretório bin: Inode 62 -> Bloco de dados 39 */
    fs->blocos[62].tipo = BLOCK_TYPE_INODE;
    struct Inode *ino_bin = &fs->blocos[62].inode_data;
    strcpy(ino_bin->permissions, "drwxr-xr-x");
    strcpy(ino_bin->date, "04/09/2026");
    strcpy(ino_bin->time, "10:05:00");
    ino_bin->size_bytes = 40;
    strcpy(ino_bin->owner, "root");
    strcpy(ino_bin->group, "root");
    ino_bin->hard_links = 2;
    ino_bin->type = INODE_TYPE_DIR;
    ino_bin->direct[0] = 39;
    for (int i = 1; i < 5; i++) ino_bin->direct[i] = -1;
    ino_bin->single_indirect = -1;
    ino_bin->double_indirect = -1;
    ino_bin->triple_indirect = -1;
    
    fs->blocos[39].tipo = BLOCK_TYPE_DATA;
    struct DirBlock *d_bin = &fs->blocos[39].dir_data;
    d_bin->qtd_entradas = 4;
    strcpy(d_bin->entradas[0].nome, ".");
    d_bin->entradas[0].bloco_inode = 62;
    strcpy(d_bin->entradas[1].nome, "..");
    d_bin->entradas[1].bloco_inode = fs->bloco_inode_raiz;
    strcpy(d_bin->entradas[2].nome, "sh");
    d_bin->entradas[2].bloco_inode = 83;
    strcpy(d_bin->entradas[3].nome, "ls");
    d_bin->entradas[3].bloco_inode = 84;
    
    fs->blocos[83].tipo = BLOCK_TYPE_INODE;
    strcpy(fs->blocos[83].inode_data.permissions, "-rwxr-xr-x");
    strcpy(fs->blocos[83].inode_data.date, "04/09/2026");
    strcpy(fs->blocos[83].inode_data.time, "09:00:00");
    fs->blocos[83].inode_data.size_bytes = 10;
    strcpy(fs->blocos[83].inode_data.owner, "root");
    strcpy(fs->blocos[83].inode_data.group, "root");
    fs->blocos[83].inode_data.hard_links = 1;
    fs->blocos[83].inode_data.type = INODE_TYPE_FILE;
    fs->blocos[83].inode_data.direct[0] = 85;
    for (int i = 1; i < 5; i++) fs->blocos[83].inode_data.direct[i] = -1;
    fs->blocos[83].inode_data.single_indirect = -1;
    fs->blocos[83].inode_data.double_indirect = -1;
    fs->blocos[83].inode_data.triple_indirect = -1;
    fs->blocos[85].tipo = BLOCK_TYPE_DATA;
    
    fs->blocos[84].tipo = BLOCK_TYPE_INODE;
    strcpy(fs->blocos[84].inode_data.permissions, "-rwxr-xr-x");
    strcpy(fs->blocos[84].inode_data.date, "04/09/2026");
    strcpy(fs->blocos[84].inode_data.time, "09:00:00");
    fs->blocos[84].inode_data.size_bytes = 10;
    strcpy(fs->blocos[84].inode_data.owner, "root");
    strcpy(fs->blocos[84].inode_data.group, "root");
    fs->blocos[84].inode_data.hard_links = 1;
    fs->blocos[84].inode_data.type = INODE_TYPE_FILE;
    fs->blocos[84].inode_data.direct[0] = 86;
    for (int i = 1; i < 5; i++) fs->blocos[84].inode_data.direct[i] = -1;
    fs->blocos[84].inode_data.single_indirect = -1;
    fs->blocos[84].inode_data.double_indirect = -1;
    fs->blocos[84].inode_data.triple_indirect = -1;
    fs->blocos[86].tipo = BLOCK_TYPE_DATA;
    
    /* Preenche entradas do diretório raiz '/' */
    dir_add_entry(fs, fs->bloco_inode_raiz, "Readme.txt", 16);
    dir_add_entry(fs, fs->bloco_inode_raiz, "Ícone.gif", 14);
    dir_add_entry(fs, fs->bloco_inode_raiz, "programa", 3);
    dir_add_entry(fs, fs->bloco_inode_raiz, "Retrato.jpg", 29);
    dir_add_entry(fs, fs->bloco_inode_raiz, "Relat.pdf", 6);
    dir_add_entry(fs, fs->bloco_inode_raiz, "Format.exe", 31);
    dir_add_entry(fs, fs->bloco_inode_raiz, "Carta.doc", 67);
    dir_add_entry(fs, fs->bloco_inode_raiz, "Programa.c", 73);
    dir_add_entry(fs, fs->bloco_inode_raiz, "Boot", 4);
    dir_add_entry(fs, fs->bloco_inode_raiz, "bin", 62);
    
    /* Configura bad blocks da Figura A */
    fs->blocos[34].tipo = BLOCK_TYPE_BAD;
    fs->blocos[38].tipo = BLOCK_TYPE_BAD;
    fs->blocos[40].tipo = BLOCK_TYPE_BAD;
    
    /* Reconstrói a pilha com os blocos que permaneceram livres */
    stack_init(&fs->pilha_livres, fs->total_blocos);
    for (int i = 0; i < fs->total_blocos; i++) {
        if (fs->blocos[i].tipo == BLOCK_TYPE_FREE) {
            stack_push(&fs->pilha_livres, i);
        }
    }
    stack_shuffle(&fs->pilha_livres);
    
    printf("\n>>> Disco de Exemplo das Figuras A, B, C e D carregado com SUCESSO! <<<\n");
    printf("Total de arquivos na raiz: 10 (+ '.' e '..'). Diretórios: /Boot e /bin.\n\n");
}
