#include "TAD/tipos.h"
#include "TAD/disco.h"
#include "TAD/diretorio.h"
#include "TAD/comandos.h"
#include "TAD/relatorios.h"
#include "TAD/exemplo.h"

#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[33m"
#define ANSI_COLOR_BLUE    "\x1b[34m"
#define ANSI_COLOR_CYAN    "\x1b[36m"
#define ANSI_COLOR_RESET   "\x1b[0m"
#define ANSI_COLOR_BOLD    "\x1b[1m"

static void execute_command(struct FileSystem *fs, int argc, char *argv[]) {
    if (argc > 0) {
        char *cmd = argv[0];
        
        if (strcmp(cmd, "chmod") == 0) {
            cmd_chmod(fs, argc, argv);
        } else if (strcmp(cmd, "vi") == 0) {
            if (argc < 2) {
                printf("Uso: vi nomeArquivo\n");
            } else {
                cmd_vi(fs, argv[1]);
            }
        } else if (strcmp(cmd, "ls") == 0) {
            cmd_ls(fs, argc, argv);
        } else if (strcmp(cmd, "mkdir") == 0) {
            if (argc < 2) {
                printf("Uso: mkdir NomeDir\n");
            } else {
                cmd_mkdir(fs, argv[1]);
            }
        } else if (strcmp(cmd, "rmdir") == 0) {
            if (argc < 2) {
                printf("Uso: rmdir NomeDir\n");
            } else {
                cmd_rmdir(fs, argv[1]);
            }
        } else if (strcmp(cmd, "rm") == 0) {
            if (argc < 2) {
                printf("Uso: rm NomeArq\n");
            } else {
                cmd_rm(fs, argv[1]);
            }
        } else if (strcmp(cmd, "cd") == 0) {
            const char *target = (argc >= 2) ? argv[1] : "/";
            cmd_cd(fs, target);
        } else if (strcmp(cmd, "pwd") == 0) {
            cmd_pwd(fs);
        } else if (strcmp(cmd, "link") == 0) {
            if (argc < 4) {
                printf("Uso: link -h nomeOrigem nomeDestino (físico)\n");
                printf("     link -s nomeOrigem nomeDestino (simbólico)\n");
            } else {
                cmd_link(fs, argv[1], argv[2], argv[3]);
            }
        } else if (strcmp(cmd, "unlink") == 0) {
            if (argc < 3) {
                printf("Uso: unlink -h nomeLink (remover link físico)\n");
                printf("     unlink -s nomeLink (remover link simbólico)\n");
            } else {
                cmd_unlink(fs, argv[1], argv[2]);
            }
        } else if (strcmp(cmd, "bad") == 0) {
            if (argc < 2) {
                printf("Uso: bad numeroBloco\n");
            } else {
                int b = atoi(argv[1]);
                cmd_bad(fs, b);
            }
        } else if (strcmp(cmd, "touch") == 0) {
            if (argc < 2) {
                printf("Uso: touch NomeArquivo [TamanhoBytes]\n");
            } else {
                int sz = (argc >= 3) ? atoi(argv[2]) : 10;
                cmd_touch(fs, argv[1], sz);
            }
        } else if (strcmp(cmd, "df") == 0) {
            cmd_df(fs);
        } else if (strcmp(cmd, "report") == 0) {
            if (argc < 2) {
                show_reports_menu(fs);
            } else {
                int r = atoi(argv[1]);
                if (r == 1) {
                    if (argc < 3) {
                        printf("Uso: report 1 <nome_arquivo>\n");
                    } else {
                        report_1_file_blocks(fs, argv[2]);
                    }
                } else if (r == 2) {
                    report_2_max_file_size(fs);
                } else if (r == 3) {
                    report_3_integrity_check(fs);
                } else if (r == 4) {
                    report_4_lost_blocks(fs);
                } else if (r == 5) {
                    report_5_disk_dump(fs);
                } else if (r == 6) {
                    report_6_explorer_view(fs);
                } else if (r == 7) {
                    report_7_tree_detailed(fs);
                } else if (r == 8) {
                    report_8_links_view(fs);
                } else {
                    printf("Relatório %d inválido. Escolha de 1 a 8.\n", r);
                    show_reports_menu(fs);
                }
            }
        } else if (strcmp(cmd, "loadsample") == 0) {
            load_sample_disk(fs);
        } else if (strcmp(cmd, "clear") == 0) {
            printf("\033[H\033[J");
        } else if (strcmp(cmd, "help") == 0 || strcmp(cmd, "ajuda") == 0) {
            cmd_help();
        } else {
            printf("%s: comando não encontrado. Digite 'help' para listar comandos.\n", cmd);
        }
    }
}

int main(int argc, char *argv[]) {
    srand(time(NULL));
    
    int codigo_retorno = 0;
    struct FileSystem *fs = mmap(NULL, sizeof(struct FileSystem),
                                 PROT_READ | PROT_WRITE,
                                 MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (fs == MAP_FAILED) {
        perror("mmap falhou ao alocar memória compartilhada");
        codigo_retorno = 1;
    } else {
        printf(ANSI_COLOR_CYAN ANSI_COLOR_BOLD);
        printf("====================================================================\n");
        printf("    SIMULADOR DE SISTEMA DE ARQUIVOS COM INODE (SISTEMAS OPERACIONAIS 2)\n");
        printf("         Docente: Prof. Robson Siscoutto  -  Ano: 2026              \n");
        printf("====================================================================\n");
        printf(ANSI_COLOR_RESET);
        
        int choice = 1;
        if (argc > 1 && strcmp(argv[1], "--sample") == 0) {
            choice = 1;
        } else {
            printf("Escolha o modo de inicialização do disco:\n");
            printf("  [1] Carregar Disco de Exemplo Oficial (Figuras A, B, C e D do PDF)\n");
            printf("  [2] Configurar Novo Disco Personalizado (definir quantidade de blocos)\n");
            printf("Opção [padrão 1]: ");
            
            char line[64];
            if (fgets(line, sizeof(line), stdin) != NULL) {
                if (line[0] == '2') {
                    choice = 2;
                }
            }
        }
        
        if (choice == 1) {
            load_sample_disk(fs);
        } else {
            int num_blocks = DEFAULT_NUM_BLOCKS;
            int blk_size = DEFAULT_BLOCK_SIZE;
            
            printf("Informe o número total de blocos do disco [padrão %d]: ", DEFAULT_NUM_BLOCKS);
            char buf[64];
            if (fgets(buf, sizeof(buf), stdin) != NULL && atoi(buf) > 0) {
                num_blocks = atoi(buf);
            }
            printf("Informe o tamanho em bytes de cada bloco [padrão %d]: ", DEFAULT_BLOCK_SIZE);
            if (fgets(buf, sizeof(buf), stdin) != NULL && atoi(buf) > 0) {
                blk_size = atoi(buf);
            }
            
            fs_init(fs, num_blocks, blk_size);
            printf("Disco inicializado com %d blocos de %d bytes. Diretório raiz '/' pronto.\n\n",
                   num_blocks, blk_size);
        }
        
        printf("Digite " ANSI_COLOR_YELLOW "'help'" ANSI_COLOR_RESET " para instruções ou "
               ANSI_COLOR_YELLOW "'report'" ANSI_COLOR_RESET " para ver os relatórios.\n\n");
        
        char input[MAX_PATH_LEN];
        int executando = 1;
        while (executando) {
            printf(ANSI_COLOR_GREEN "aluno@so2-inode" ANSI_COLOR_RESET ":"
                   ANSI_COLOR_BLUE "%s" ANSI_COLOR_RESET "$ ", fs->caminho_atual);
            fflush(stdout);
            
            if (fgets(input, sizeof(input), stdin) == NULL) {
                executando = 0;
            } else {
                size_t len = strlen(input);
                if (len > 0 && input[len - 1] == '\n') {
                    input[len - 1] = 0;
                    len--;
                }
                
                if (len > 0) {
                    char input_copy[MAX_PATH_LEN];
                    strncpy(input_copy, input, sizeof(input_copy) - 1);
                    input_copy[sizeof(input_copy) - 1] = 0;
                    
                    char *cmd_args[32];
                    int cmd_argc = 0;
                    char *tok = strtok(input_copy, " \t");
                    while (tok != NULL && cmd_argc < 30) {
                        cmd_args[cmd_argc++] = tok;
                        tok = strtok(NULL, " \t");
                    }
                    cmd_args[cmd_argc] = NULL;
                    
                    if (cmd_argc > 0) {
                        if (strcmp(cmd_args[0], "exit") == 0 || strcmp(cmd_args[0], "sair") == 0) {
                            printf("Encerrando o simulador de arquivos Inode... Até logo!\n");
                            executando = 0;
                        } else {
                            pid_t pid = fork();
                            if (pid < 0) {
                                perror("Erro ao criar processo filho com fork");
                            } else if (pid == 0) {
                                execute_command(fs, cmd_argc, cmd_args);
                                exit(0);
                            } else {
                                int status = 0;
                                waitpid(pid, &status, 0);
                            }
                        }
                    }
                }
            }
        }
        
        munmap(fs, sizeof(struct FileSystem));
    }
    
    return codigo_retorno;
}
