#include "huffman.h"

// 创建优先队列
PriorityQueue* create_priority_queue(int capacity) {
    PriorityQueue* pq = (PriorityQueue*)malloc(sizeof(PriorityQueue));
    pq->array = (Node**)malloc(capacity * sizeof(Node*));
    pq->size = 0;
    pq->capacity = capacity;
    return pq;
}

// 交换两个节点
static void swap_nodes(Node** a, Node** b) {
    Node* temp = *a;
    *a = *b;
    *b = temp;
}

// 上浮操作
static void heapify_up(PriorityQueue* pq, int idx) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (pq->array[idx]->freq < pq->array[parent]->freq) {
            swap_nodes(&pq->array[idx], &pq->array[parent]);
            idx = parent;
        } else {
            break;
        }
    }
}

// 下沉操作
static void heapify_down(PriorityQueue* pq, int idx) {
    int smallest = idx;
    int left = 2 * idx + 1;
    int right = 2 * idx + 2;
    
    if (left < pq->size && pq->array[left]->freq < pq->array[smallest]->freq)
        smallest = left;
    if (right < pq->size && pq->array[right]->freq < pq->array[smallest]->freq)
        smallest = right;
        
    if (smallest != idx) {
        swap_nodes(&pq->array[idx], &pq->array[smallest]);
        heapify_down(pq, smallest);
    }
}

// 插入优先队列
void insert_priority_queue(PriorityQueue* pq, Node* node) {
    if (pq->size >= pq->capacity) {
        printf("优先队列已满\n");
        return;
    }
    pq->array[pq->size] = node;
    heapify_up(pq, pq->size);
    pq->size++;
}

// 提取最小值
Node* extract_min(PriorityQueue* pq) {
    if (pq->size <= 0) return NULL;
    
    Node* min = pq->array[0];
    pq->array[0] = pq->array[pq->size - 1];
    pq->size--;
    
    if (pq->size > 0) {
        heapify_down(pq, 0);
    }
    
    return min;
}

// 创建新节点
static Node* create_node(unsigned char data, int freq) {
    Node* node = (Node*)malloc(sizeof(Node));
    node->data = data;
    node->freq = freq;
    node->left = NULL;
    node->right = NULL;
    return node;
}

// 构建霍夫曼树
Node* build_huffman_tree(int freq[]) {
    // 统计非零频率的字符数
    int count = 0;
    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) count++;
    }
    
    if (count == 0) return NULL;
    
    // 创建优先队列
    PriorityQueue* pq = create_priority_queue(count);
    
    // 将所有字符加入队列
    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            Node* node = create_node((unsigned char)i, freq[i]);
            insert_priority_queue(pq, node);
        }
    }
    
    // 特殊情况：只有一个字符
    if (pq->size == 1) {
        Node* node = extract_min(pq);
        Node* parent = create_node(0, node->freq);
        parent->left = node;
        free(pq->array);
        free(pq);
        return parent;
    }
    
    // 构建树
    while (pq->size > 1) {
        Node* left = extract_min(pq);
        Node* right = extract_min(pq);
        
        Node* parent = create_node(0, left->freq + right->freq);
        parent->left = left;
        parent->right = right;
        
        insert_priority_queue(pq, parent);
    }
    
    Node* root = extract_min(pq);
    free(pq->array);
    free(pq);
    
    return root;
}

// 生成编码表
void generate_codes(Node* root, CodeTable table, char* code, int depth) {
    if (!root) return;
    
    // 叶子节点
    if (!root->left && !root->right) {
        code[depth] = '\0';
        strcpy(table[root->data].code, code);
        table[root->data].len = depth;
        return;
    }
    
    // 左子树
    if (root->left) {
        code[depth] = '0';
        generate_codes(root->left, table, code, depth + 1);
    }
    
    // 右子树
    if (root->right) {
        code[depth] = '1';
        generate_codes(root->right, table, code, depth + 1);
    }
}

// 释放霍夫曼树
void free_huffman_tree(Node* root) {
    if (root == NULL) return;
    free_huffman_tree(root->left);
    free_huffman_tree(root->right);
    free(root);
}