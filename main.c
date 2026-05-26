#include "huffman.h"
#include <windows.h>

// 读取一行输入
void read_line(char* buffer, int size) {
    fflush(stdin);
    fgets(buffer, size, stdin);
    int len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    }
}

void print_menu() {
    system("cls");
    printf("╔══════════════════════════════════════╗\n");
    printf("║       霍夫曼压缩/解压工具           ║\n");
    printf("╠══════════════════════════════════════╣\n");
    printf("║  1. 单文件压缩                      ║\n");
    printf("║  2. 单文件解压                      ║\n");
    printf("║  3. 多文件打包压缩                  ║\n");
    printf("║  4. 多文件解压                      ║\n");
    printf("║  5. 查看文件信息                    ║\n");
    printf("║  0. 退出                            ║\n");
    printf("╚══════════════════════════════════════╝\n");
    printf("\n请选择操作 [0-5]: ");
}

long get_file_size(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fclose(f);
    return size;
}

void view_file_info() {
    system("cls");
    printf("========== 查看文件信息 ==========\n\n");
    
    char path[512];
    printf("请输入文件路径: ");
    getchar();  // 吃掉菜单留下的换行符
    fgets(path, 512, stdin);
    path[strcspn(path, "\n")] = 0;
    
    long size = get_file_size(path);
    if (size < 0) {
        printf("\n无法打开文件: %s\n", path);
    } else {
        printf("\n文件: %s\n", path);
        printf("大小: %ld 字节 (%.2f KB)\n", size, size / 1024.0);
    }
    
    printf("\n按回车键返回菜单...");
    getchar();
}

void interactive_compress() {
    system("cls");
    printf("========== 单文件压缩 ==========\n\n");
    
    char input[512], output[512];
    
    getchar();  // 吃掉菜单留下的换行符
    
    printf("请输入要压缩的文件路径: ");
    fgets(input, 512, stdin);
    input[strcspn(input, "\n")] = 0;
    
    printf("请输入压缩后的文件路径: ");
    fgets(output, 512, stdin);
    output[strcspn(output, "\n")] = 0;
    
    printf("\n开始压缩...\n\n");
    compress_file(input, output);
    
    long orig = get_file_size(input);
    long comp = get_file_size(output);
    if (orig > 0 && comp > 0) {
        printf("\n压缩率: %.1f%%\n", (1.0 - (double)comp / orig) * 100);
    }
    
    printf("\n按回车键返回菜单...");
    getchar();
}

void interactive_decompress() {
    system("cls");
    printf("========== 单文件解压 ==========\n\n");
    
    char input[512], output[512];
    
    getchar();
    
    printf("请输入压缩文件路径: ");
    fgets(input, 512, stdin);
    input[strcspn(input, "\n")] = 0;
    
    printf("请输入解压后的文件路径: ");
    fgets(output, 512, stdin);
    output[strcspn(output, "\n")] = 0;
    
    printf("\n开始解压...\n\n");
    decompress_file(input, output);
    
    printf("\n按回车键返回菜单...");
    getchar();
}

void interactive_multi_compress() {
    system("cls");
    printf("========== 多文件打包压缩 ==========\n\n");
    
    char output[512];
    int count;
    
    getchar();
    
    printf("请输入压缩包路径: ");
    fgets(output, 512, stdin);
    output[strcspn(output, "\n")] = 0;
    
    printf("请输入要压缩的文件数量: ");
    scanf("%d", &count);
    
    if (count <= 0) {
        printf("文件数量无效！\n");
        printf("\n按回车键返回菜单...");
        getchar(); getchar();
        return;
    }
    
    char** files = (char**)malloc(count * sizeof(char*));
    getchar();  // 吃掉数字后的换行符
    for (int i = 0; i < count; i++) {
        files[i] = (char*)malloc(512);
        printf("请输入第 %d 个文件路径: ", i + 1);
        fgets(files[i], 512, stdin);
        files[i][strcspn(files[i], "\n")] = 0;
    }
    
    printf("\n开始压缩...\n\n");
    compress_files(output, files, count);
    
    printf("\n========== 压缩总结 ==========\n");
    long total_orig = 0;
    for (int i = 0; i < count; i++) {
        long size = get_file_size(files[i]);
        if (size > 0) {
            printf("  %s: %ld 字节\n", files[i], size);
            total_orig += size;
        }
    }
    long total_comp = get_file_size(output);
    printf("\n原始总大小: %ld 字节\n", total_orig);
    printf("压缩包大小: %ld 字节\n", total_comp);
    if (total_orig > 0) {
        printf("压缩率: %.1f%%\n", (1.0 - (double)total_comp / total_orig) * 100);
    }
    
    for (int i = 0; i < count; i++) free(files[i]);
    free(files);
    
    printf("\n按回车键返回菜单...");
    getchar();
}

void interactive_multi_decompress() {
    system("cls");
    printf("========== 多文件解压 ==========\n\n");
    
    char archive[512];
    
    getchar();
    
    printf("请输入压缩包路径: ");
    fgets(archive, 512, stdin);
    archive[strcspn(archive, "\n")] = 0;
    
    printf("\n解压文件将输出到当前目录\n");
    printf("开始解压...\n\n");
    decompress_archive(archive);
    
    printf("\n按回车键返回菜单...");
    getchar();
}

int command_line_mode(int argc, char* argv[]) {
    if (strcmp(argv[1], "c") == 0) {
        if (argc != 4) {
            printf("用法: huffman c <输入文件> <输出文件>\n");
            return 1;
        }
        compress_file(argv[2], argv[3]);
    }
    else if (strcmp(argv[1], "d") == 0) {
        if (argc != 4) {
            printf("用法: huffman d <压缩文件> <输出文件>\n");
            return 1;
        }
        decompress_file(argv[2], argv[3]);
    }
    else if (strcmp(argv[1], "cm") == 0) {
        if (argc < 4) {
            printf("用法: huffman cm <输出包> <文件1> <文件2> ...\n");
            return 1;
        }
        compress_files(argv[2], &argv[3], argc - 3);
    }
    else if (strcmp(argv[1], "dm") == 0) {
        if (argc != 3) {
            printf("用法: huffman dm <压缩包>\n");
            return 1;
        }
        decompress_archive(argv[2]);
    }
    else if (strcmp(argv[1], "help") == 0 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0) {
        printf("霍夫曼压缩工具\n\n");
        printf("命令行模式:\n");
        printf("  huffman c <输入> <输出>\n");
        printf("  huffman d <压缩> <输出>\n");
        printf("  huffman cm <输出包> <文件1> ...\n");
        printf("  huffman dm <压缩包>\n");
        printf("\n交互模式: 直接运行 huffman\n");
    }
    else {
        printf("未知命令: %s\n", argv[1]);
    }
    return 0;
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(65001);
    
    if (argc > 1) {
        return command_line_mode(argc, argv);
    }
    
    int choice;
    while (1) {
        print_menu();
        scanf("%d", &choice);
        
        switch (choice) {
            case 1: interactive_compress(); break;
            case 2: interactive_decompress(); break;
            case 3: interactive_multi_compress(); break;
            case 4: interactive_multi_decompress(); break;
            case 5: view_file_info(); break;
            case 0:
                system("cls");
                printf("感谢使用，再见！\n");
                return 0;
            default:
                printf("\n无效选择！按回车键继续...");
                getchar(); getchar();
        }
    }
    
    return 0;
}