#include "huffman.h"

// 提取文件名（去掉路径）
static char* extract_filename(const char* path) {
    const char* last_slash = strrchr(path, '/');
    const char* last_backslash = strrchr(path, '\\');
    const char* filename = path;
    
    if (last_slash != NULL) {
        filename = last_slash + 1;
    }
    if (last_backslash != NULL && last_backslash > last_slash) {
        filename = last_backslash + 1;
    }
    
    return strdup(filename);
}

// ========== 单文件解压 ==========
void decompress_file(const char* input_path, const char* output_path) {
    FILE* in = fopen(input_path, "rb");
    if (!in) {
        printf("无法打开压缩文件: %s\n", input_path);
        return;
    }
    
    // 1. 读取频率表
    int freq[256];
    for (int i = 0; i < 256; i++) {
        if (fread(&freq[i], sizeof(int), 1, in) != 1) {
            printf("读取频率表失败\n");
            fclose(in);
            return;
        }
    }
    
    // 2. 读取原文件大小
    long original_size;
    if (fread(&original_size, sizeof(long), 1, in) != 1) {
        printf("读取原文件大小失败\n");
        fclose(in);
        return;
    }
    
    // 3. 如果是空文件
    if (original_size == 0) {
        FILE* out = fopen(output_path, "wb");
        if (out) {
            fclose(out);
            printf("解压完成: %s -> %s (空文件)\n", input_path, output_path);
        }
        fclose(in);
        return;
    }
    
    // 4. 重建霍夫曼树
    Node* root = build_huffman_tree(freq);
    if (!root) {
        printf("重建霍夫曼树失败\n");
        fclose(in);
        return;
    }
    
    // 5. 打开输出文件
    FILE* out = fopen(output_path, "wb");
    if (!out) {
        printf("无法创建输出文件: %s\n", output_path);
        fclose(in);
        free_huffman_tree(root);
        return;
    }
    
    // 6. 解压数据（先移动再检查叶子节点）
    long bytes_written = 0;
    Node* cur = root;
    unsigned char byte;
    
    printf("正在解压 %ld 字节...\n", original_size);
    
    while (bytes_written < original_size && fread(&byte, 1, 1, in)) {
        for (int i = 7; i >= 0 && bytes_written < original_size; i--) {
            // 根据位值先移动
            if ((byte >> i) & 1) {
                cur = cur->right;
            } else {
                cur = cur->left;
            }
            
            // 到达叶子节点后检查
            if (cur && cur->left == NULL && cur->right == NULL) {
                fwrite(&cur->data, 1, 1, out);
                bytes_written++;
                cur = root;
            }
            
            if (cur == NULL) {
                break;
            }
        }
    }
    
    fclose(in);
    fclose(out);
    free_huffman_tree(root);
    printf("解压完成: %s -> %s (%ld 字节)\n", input_path, output_path, bytes_written);
}

// ========== 多文件解压 ==========

// 从输入流解压一个文件
static int decompress_one_from_stream(FILE* in, const char* output_path, long compressed_size) {
    // 1. 读取频率表
    int freq[256];
    for (int i = 0; i < 256; i++) {
        if (fread(&freq[i], sizeof(int), 1, in) != 1) {
            printf("  读取频率表失败\n");
            return -1;
        }
    }

    // 2. 读取原文件大小
    long original_size;
    if (fread(&original_size, sizeof(long), 1, in) != 1) {
        printf("  读取原文件大小失败\n");
        return -1;
    }

    // 3. 如果是空文件
    if (original_size == 0) {
        FILE* out = fopen(output_path, "wb");
        if (out) {
            fclose(out);
        }
        printf("  解压完成: %s (空文件)\n", output_path);
        return 0;
    }

    // 4. 重建霍夫曼树
    Node* root = build_huffman_tree(freq);
    if (!root) {
        printf("  重建霍夫曼树失败\n");
        return -1;
    }

    // 5. 打开输出文件
    FILE* out = fopen(output_path, "wb");
    if (!out) {
        printf("  无法创建文件: %s\n", output_path);
        free_huffman_tree(root);
        return -1;
    }

    // 6. 计算压缩数据部分的实际字节数
    long header_size = 256 * sizeof(int) + sizeof(long);
    long data_bytes = compressed_size - header_size;
    
    if (data_bytes <= 0) {
        fclose(out);
        free_huffman_tree(root);
        printf("  解压完成: %s (空文件)\n", output_path);
        return 0;
    }
    
    // 7. 读取压缩数据
    unsigned char* compressed_data = (unsigned char*)malloc(data_bytes);
    if (!compressed_data) {
        printf("  内存分配失败\n");
        fclose(out);
        free_huffman_tree(root);
        return -1;
    }
    
    if (fread(compressed_data, 1, data_bytes, in) != (size_t)data_bytes) {
        printf("  读取压缩数据失败\n");
        free(compressed_data);
        fclose(out);
        free_huffman_tree(root);
        return -1;
    }
    
    // 8. 解码（先移动再检查叶子节点）
    long bytes_written = 0;
    Node* cur = root;
    
    for (long pos = 0; pos < data_bytes && bytes_written < original_size; pos++) {
        unsigned char byte = compressed_data[pos];
        for (int i = 7; i >= 0 && bytes_written < original_size; i--) {
            // 根据位值先移动
            if ((byte >> i) & 1) {
                cur = cur->right;
            } else {
                cur = cur->left;
            }
            
            // 到达叶子节点后检查
            if (cur && cur->left == NULL && cur->right == NULL) {
                fwrite(&cur->data, 1, 1, out);
                bytes_written++;
                cur = root;
            }
            
            if (cur == NULL) {
                break;
            }
        }
    }
    
    free(compressed_data);
    fclose(out);
    free_huffman_tree(root);
    printf("  解压完成: %s (%ld 字节)\n", output_path, bytes_written);
    
    return 0;
}

// 多文件解压
int decompress_archive(const char* archive_path) {
    FILE* in = fopen(archive_path, "rb");
    if (!in) {
        printf("无法打开 %s\n", archive_path);
        return -1;
    }

    // 读取文件数量
    int file_count;
    if (fread(&file_count, sizeof(int), 1, in) != 1) {
        printf("读取文件数量失败\n");
        fclose(in);
        return -1;
    }
    
    printf("压缩包中有 %d 个文件\n", file_count);

    for (int i = 0; i < file_count; i++) {
        // 读取文件名长度
        int namelen;
        if (fread(&namelen, sizeof(int), 1, in) != 1) {
            printf("读取文件名长度失败\n");
            break;
        }
        
        // 读取文件名
        char* name = (char*)malloc(namelen + 1);
        if (!name || fread(name, 1, namelen, in) != (size_t)namelen) {
            printf("读取文件名失败\n");
            free(name);
            break;
        }
        name[namelen] = '\0';
        
        // 读取压缩数据大小
        long compressed_size;
        if (fread(&compressed_size, sizeof(long), 1, in) != 1) {
            printf("读取压缩大小失败\n");
            free(name);
            break;
        }

        printf("[%d/%d] ", i + 1, file_count);
        
        // 提取纯文件名
        char* output_filename = extract_filename(name);
        decompress_one_from_stream(in, output_filename, compressed_size);
        
        free(name);
        free(output_filename);
    }

    fclose(in);
    printf("多文件解压完成\n");
    return 0;
}