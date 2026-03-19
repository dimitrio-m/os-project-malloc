#include <unistd.h> // Para sbrk
#include "mm_malloc.h"

// Inicio de la lista enlazada del heap
void *base = NULL;

void *my_malloc(size_t size) {
    // TODO: Implementar First-Fit o Best-Fit
    // 1. Verificar si hay un bloque libre del tamaño adecuado.
    if (base == NULL) {
        size_t tam = size + META_SIZE;
        
        block_meta *block = sbrk(tam);
        if (block == (void*)-1) return NULL; // sbrk si falla devuelve ese tipo de dato, es buen practica
        
        block->size = size; 
        block->free = 0;
        block->next = NULL;

        base = block;

        return (void*)block + 1; // puntero base es un void, block un block_meta, debemos castearlo como void
    }

    block_meta *block = base;
    block_meta *last = block;
    while (block != NULL) {
        if (block->free == 1 && block->size >= size) {
            block->free = 0; 
            return (void*)block + 1; 
        } else {
            last = block;
            block = block->next;
        }
    }
    
    // 2. Si no, pedir espacio al OS con sbrk().
    block = last->next;

    size_t tam = size + META_SIZE;
    block = sbrk(tam);
    if (block == (void*)-1) return NULL;
        
    block->size = size; 
    block->free = 0;
    block->next = NULL;
    last->next = block;

    return (void*)block + 1; 
}

void my_free(void *ptr) {
    // TODO: Marcar el bloque como libre.
    if (ptr == NULL) {
        return;
    }
    
    block_meta *block = (block_meta*)ptr - 1; // como devuelvo una cabecera, debo traer esta y volcerlo un block_data ademas de irme uno hacia atras para manejar el bloque que es.
    block->free = 1;

    // TODO: Fusionar bloques adyacentes (Coalescing).
    while (block->next != NULL && block->next->free == 1) {
        block->size += block->next->size + META_SIZE;
        block->next = block->next->next;
    }
}

void *my_calloc(size_t nmemb, size_t size) {
    // TODO: Usar my_malloc y luego memset a 0.
    size_t tam = nmemb*size;

    size_t *block = my_malloc(tam);
    if (block == NULL) return NULL;

    char* temp = (char*) block; // char = 1 byte, puedo iterar 1 byte no un void*

    for (size_t i = 0; i < tam; ++i) { // Pueden quedar datos basura
        temp[i] = 0;
    }
    
    return block;
}

void *my_realloc(void *ptr, size_t size) {
    // TODO: Redimensionar el bloque o moverlo a uno nuevo.
    if (size == 0) {
        my_free(ptr);
        return NULL;
    }

    if (ptr == NULL) {
        return my_malloc(size);
    }

    block_meta *block = (block_meta*)ptr - 1;
    
    if (block->size < size) {
        // Llamada de my_malloc para conseguir nuevo puntero de cabecera a un bloque
        void *new_block = my_malloc(size);
        if (new_block == NULL) return NULL;

        char* temp = (char*) ptr;
        char* new_temp = (char*) new_block;

        for (size_t i = 0; i < block->size; ++i) {
            new_temp[i] = temp[i];
        }

        my_free(ptr);

        return new_block;
    } else {
        size_t rest = block->size - size;
        block->size = size;

        if (rest >= 50) { // Si el sobreante es mayor a 50, realizamos un bloque con este sobrante
            block_meta *r_block = (block_meta*)((char*) block + META_SIZE + size); // direccion del sobrante
            r_block->size = rest - META_SIZE;
            r_block->free = 1;
            r_block->next = block->next;
            block->next = r_block;

            return ptr;
        }
    }

    return ptr;
}
