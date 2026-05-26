#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 霍夫曼树节点
typedef struct Node {
    unsigned char data;
    int freq;
    struct Node *left, *right;
} Node;

// 编码表条目
typedef struct {
    char code[256];
    int len;
} CodeTableEntry;

typedef CodeTableEntry CodeTable[256];

// 优先队列节点
typedef struct {
    Node** array;
    int size;
    int capacity;
} PriorityQueue;

// 霍夫曼树相关函数
PriorityQueue* create_priority_queue(int capacity);
void insert_priority_queue(PriorityQueue* pq, Node* node);
Node* extract_min(PriorityQueue* pq);
Node* build_huffman_tree(int freq[]);
void generate_codes(Node* root, CodeTable table, char* code, int depth);
void free_huffman_tree(Node* root);

// 压缩函数声明
void compress_file(const char* input_path, const char* output_path);
int compress_files(const char* output_path, char* input_paths[], int file_count);

// 解压函数声明
void decompress_file(const char* input_path, const char* output_path);
int decompress_archive(const char* archive_path);

#endif