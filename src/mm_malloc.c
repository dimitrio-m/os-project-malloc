#include <unistd.h> // Para sbrk
#include "mm_malloc.h"

// Inicio de la lista enlazada del heap
void *base = NULL;

void *my_malloc(size_t size) {
    // TODO: Implementar First-Fit o Best-Fit
    // Caso base
    if (base == NULL) {
        size_t tam = size + META_SIZE;
        
        block_meta *block = sbrk(tam);
        if (block == (void*)-1) return NULL; // sbrk si falla devuelve ese tipo de dato, es buen practica
        
        block->size = size; 
        block->free = 0;
        block->next = NULL;
        block->prev = NULL;

        base = (void*)(block);

        return (void*)(block + 1); // puntero base es un void, block un block_meta, debemos castearlo como void
    }

    // 1. Verificar si hay un bloque libre del tamaño adecuado.
    block_meta *block = (block_meta*)base;
    block_meta *last = block;
    while (block != NULL) {
        if (block->free == 1 && block->size >= size) {
            block->free = 0; 
            return (void*)(block + 1); 
        } else {
            last = block;
            block = block->next;
        }
    }
    
    // 2. Si no, pedir espacio al OS con sbrk().
    size_t tam = size + META_SIZE;
    block = sbrk(tam);
    if (block == (void*)-1) return NULL;
        
    block->size = size; 
    block->free = 0;
    block->next = NULL;
    block->prev = last;
    last->next = block;

    return (void*)(block + 1); 
}

void my_free(void *ptr) {
    if (ptr == NULL) {
        return;
    }
    // Cambio con respecto al return de la funcion anterior
    block_meta *block = (block_meta*)ptr - 1; // como devuelvo una cabecera, debo traer esta y volcerlo un block_data ademas de irme uno hacia atras para manejar el bloque que es.
    block->free = 1;

    // TODO: Fusionar bloques adyacentes (Coalescing).
    // Usamos while para juntar todos los bloques posibles, el actual absorbe al de la derecha
    while (block->next != NULL && block->next->free == 1) {
        block->size += block->next->size + META_SIZE;
        block->next = block->next->next;
        if (block->next != NULL) block->next->prev = block;
    }

    // El anterior absorbe al actual
    while (block->prev != NULL && block->prev->free == 1) {
        block->prev->size += block->size + META_SIZE;
        block->prev->next = block->next;
        if (block->next != NULL) block->next->prev = block->prev;
        block = block->prev;
    }
}

void *my_calloc(size_t nmemb, size_t size) {
    size_t tam = nmemb*size; // Tamaño total de la memoria

    size_t *block = my_malloc(tam);
    if (block == NULL) return NULL;

    char* temp = (char*) block; // char = 1 byte, puedo iterar 1 byte no un void*

    for (size_t i = 0; i < tam; ++i) { // Pueden quedar datos basura, hay que inicializar en 0
        temp[i] = 0;
    }
    
    return block;
}

void *my_realloc(void *ptr, size_t size) {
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
            if (r_block->next != NULL) r_block->next->prev = r_block; //Evitar punteros al aire
            r_block->prev = block; // Enlazamos con prev
            block->next = r_block;

            return ptr;
        }
    }

    return ptr;
}
