#include "huffman.h"

// ========== 单文件压缩 ==========
void compress_file(const char* input_path, const char* output_path) {
    FILE* in = fopen(input_path, "rb");
    if (!in) {
        printf("无法打开输入文件: %s\n", input_path);
        return;
    }
    
    // 统计频率
    int freq[256] = {0};
    unsigned char ch;
    while (fread(&ch, 1, 1, in)) {
        freq[ch]++;
    }
    
    // 获取原文件大小
    fseek(in, 0, SEEK_END);
    long original_size = ftell(in);
    fseek(in, 0, SEEK_SET);
    
    // 打开输出文件
    FILE* out = fopen(output_path, "wb");
    if (!out) {
        printf("无法创建输出文件: %s\n", output_path);
        fclose(in);
        return;
    }
    
    // 写入频率表
    for (int i = 0; i < 256; i++) {
        fwrite(&freq[i], sizeof(int), 1, out);
    }
    
    // 写入原文件大小
    fwrite(&original_size, sizeof(long), 1, out);
    
    // 如果是空文件，直接返回
    if (original_size == 0) {
        fclose(in);
        fclose(out);
        printf("压缩完成: %s -> %s (空文件)\n", input_path, output_path);
        return;
    }
    
    // 构建霍夫曼树和编码表
    Node* root = build_huffman_tree(freq);
    if (!root) {
        printf("构建霍夫曼树失败\n");
        fclose(in);
        fclose(out);
        return;
    }
    
    CodeTable table;
    char buffer[256];
    for (int i = 0; i < 256; i++) {
        table[i].len = 0;
        table[i].code[0] = '\0';
    }
    generate_codes(root, table, buffer, 0);
    
    // 写入压缩数据
    unsigned char bit_buffer = 0;
    int bit_count = 0;
    
    while (fread(&ch, 1, 1, in)) {
        for (int i = 0; i < table[ch].len; i++) {
            if (table[ch].code[i] == '1') {
                bit_buffer |= (1 << (7 - bit_count));
            }
            bit_count++;
            if (bit_count == 8) {
                fwrite(&bit_buffer, 1, 1, out);
                bit_buffer = 0;
                bit_count = 0;
            }
        }
    }
    
    if (bit_count > 0) {
        fwrite(&bit_buffer, 1, 1, out);
    }
    
    printf("压缩完成: %s -> %s\n", input_path, output_path);
   printf("原始大小: %ld 字节, 压缩后: %lld 字节\n", 
       original_size, (long long)(ftell(out) - 1024 - sizeof(long)));
    
    fclose(in);
    fclose(out);
    free_huffman_tree(root);
}

// ========== 多文件压缩 ==========

// 压缩单个文件到输出流，返回压缩后的字节数
static long compress_one_to_stream(FILE* out, const char* input_path) {
    FILE* in = fopen(input_path, "rb");
    if (!in) {
        printf("  无法打开文件: %s\n", input_path);
        return -1;
    }

    // 统计频率
    int freq[256] = {0};
    unsigned char ch;
    while (fread(&ch, 1, 1, in)) {
        freq[ch]++;
    }

    // 获取原文件大小
    fseek(in, 0, SEEK_END);
    long original_size = ftell(in);
    fseek(in, 0, SEEK_SET);

    long start_pos = ftell(out);

    // 写入频率表
    for (int i = 0; i < 256; i++) {
        fwrite(&freq[i], sizeof(int), 1, out);
    }

    // 写入原文件大小
    fwrite(&original_size, sizeof(long), 1, out);

    // 如果是空文件
    if (original_size == 0) {
        fclose(in);
        return ftell(out) - start_pos;
    }

    // 构建霍夫曼树和编码表
    Node* root = build_huffman_tree(freq);
    if (!root) {
        fclose(in);
        return -1;
    }
    
    CodeTable table;
    char buf[256];
    for (int i = 0; i < 256; i++) {
        table[i].len = 0;
        table[i].code[0] = '\0';
    }
    generate_codes(root, table, buf, 0);

    // 写入压缩数据
    unsigned char bitbuf = 0;
    int bitcnt = 0;
    while (fread(&ch, 1, 1, in)) {
        for (int i = 0; i < table[ch].len; i++) {
            if (table[ch].code[i] == '1') {
                bitbuf |= (1 << (7 - bitcnt));
            }
            bitcnt++;
            if (bitcnt == 8) {
                fwrite(&bitbuf, 1, 1, out);
                bitbuf = 0;
                bitcnt = 0;
            }
        }
    }
    if (bitcnt > 0) {
        fwrite(&bitbuf, 1, 1, out);
    }

    long end_pos = ftell(out);
    fclose(in);
    free_huffman_tree(root);
    return end_pos - start_pos;
}

// 多文件压缩
int compress_files(const char* output_path, char* input_paths[], int file_count) {
    if (file_count == 0) {
        printf("没有要压缩的文件\n");
        return -1;
    }

    FILE* out = fopen(output_path, "wb");
    if (!out) {
        printf("无法创建 %s\n", output_path);
        return -1;
    }

    // 写入文件数量
    fwrite(&file_count, sizeof(int), 1, out);

    for (int i = 0; i < file_count; i++) {
        printf("[%d/%d] 压缩 %s\n", i + 1, file_count, input_paths[i]);
        
        // 写入文件名长度和文件名
        int namelen = strlen(input_paths[i]);
        fwrite(&namelen, sizeof(int), 1, out);
        fwrite(input_paths[i], 1, namelen, out);

        // 先占位写入压缩数据大小（稍后回填）
        long size_pos = ftell(out);
        long placeholder = 0;
        fwrite(&placeholder, sizeof(long), 1, out);

        // 压缩数据
        long csize = compress_one_to_stream(out, input_paths[i]);
        if (csize < 0) {
            printf("  压缩 %s 失败\n", input_paths[i]);
            fseek(out, size_pos, SEEK_SET);
            fwrite(&placeholder, sizeof(long), 1, out);
            fseek(out, 0, SEEK_END);
        } else {
            printf("  压缩后 %ld 字节\n", csize);
            long end_pos = ftell(out);
            fseek(out, size_pos, SEEK_SET);
            fwrite(&csize, sizeof(long), 1, out);
            fseek(out, end_pos, SEEK_SET);
        }
    }

    fclose(out);
    printf("多文件压缩完成: %s\n", output_path);
    return 0;
}