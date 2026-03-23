#include <unistd.h> 
#include <string.h> 
#include "mm_malloc.h"

void *base = NULL;


struct block_meta *find_free_block(struct block_meta **last, size_t size) {
    struct block_meta *current = base;
    while (current && !(current->free && current->size >= size)) {
        *last = current;
        current = current->next;
    }
    return current;
}


struct block_meta *request_space(struct block_meta *last, size_t size) {
    struct block_meta *block;
    block = sbrk(0); 
    

    void *request = sbrk(size + META_SIZE);
    if (request == (void*) -1) {
        return NULL;
    }

    if (last) { 
        last->next = block;
    }
    
    block->size = size;
    block->next = NULL;
    block->free = 0;
    block->magic = 0x12345678;
    return block;
}

void coalesce() {
    struct block_meta *curr = base;
    while (curr && curr->next) {
        if (curr->free && curr->next->free) {
            curr->size += META_SIZE + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
}

void *my_malloc(size_t size) {
    struct block_meta *block;
    
    if (size <= 0) {
        return NULL;
    }

    if (!base) { 
        block = request_space(NULL, size);
        if (!block) return NULL;
        base = block;
    } else {
        struct block_meta *last = base;
        block = find_free_block(&last, size);
        
        if (!block) {
            block = request_space(last, size);
            if (!block) return NULL;
        } else {
            block->free = 0;
        }
    }
    return (block + 1); 
}

void my_free(void *ptr) {
    if (!ptr) return;
    struct block_meta *block_ptr = (struct block_meta*)ptr - 1;
    
    if (block_ptr->magic == 0x12345678) {
        block_ptr->free = 1; 
        coalesce();          
    }
}

void *my_calloc(size_t nmemb, size_t size) {
    if (nmemb == 0 || size == 0) return NULL;
    
    size_t total_size = nmemb * size;
    void *ptr = my_malloc(total_size);
    
    if (ptr) {
        memset(ptr, 0, total_size);
    }
    
    return ptr;
}

void *my_realloc(void *ptr, size_t size) {
    if (!ptr) {
        return my_malloc(size);
    }
    
    if (size == 0) {
        my_free(ptr);
        return NULL;
    }

    struct block_meta *block_ptr = (struct block_meta*)ptr - 1;
    
    if (block_ptr->size >= size) {
        return ptr;
    }

    void *new_ptr = my_malloc(size);
    if (!new_ptr) return NULL;

    memcpy(new_ptr, ptr, block_ptr->size);
    
    my_free(ptr);
    
    return new_ptr; 
}