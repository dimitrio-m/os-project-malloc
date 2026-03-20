#include <unistd.h> //para sbrk
#include <string.h> //para memset
#include <assert.h> //para assert
#include "mm_malloc.h"

// Inicio de la lista enlazada del heap
void *base = NULL;

//busca el bloque que sea lo más cercano posible al tamaño solicitado
struct block_meta *find_free_block_best_fit(struct block_meta **last, size_t size)
{
    struct block_meta *current = base; 
    struct block_meta *best_fit = NULL;

    while (current)
    {
        if (current->free && current->size >= size)
        {
            if (!best_fit || current->size < best_fit->size)
            {
                best_fit = current;
            }
        }
        // me ayuda a saber cual es el ultimo bloque visitado para pedir más espacio si no encuentro uno adecuado
        *last = current; 
        current = current->next;
    }
    // retorno el bloque que mejor se ajusta o NULL si no hay ninguno que me sirva
    return best_fit;
};

// pide espacio al sistema operativo usando sbrk y lo organiza como un bloque meta
struct block_meta *request_space(size_t size, struct block_meta *last) 
{
    // sbrk(0) devuelve el puntero al final del heap(es donde inicia el nuevo bloque)
    struct block_meta *block = sbrk(0);
    //le pido el espacio necesario para el bloque y el bloque de datos
    void *request = sbrk(size + META_SIZE);
    if (request == (void*) - 1)
    {
        return NULL;
    }   
    if(last)
    {
        last->next = block;
    }

    //inicializo el bloque 
    block->size = size;
    block->next = NULL;
    block->free = 0;
    block->magic = 0x12345678;
    
    return block;
};


void *my_malloc(size_t size) {                                                                                   
    // 1. Verificar si hay un bloque libre del tamaño adecuado.
    // 2. Si no, pedir espacio al OS con sbrk().
    struct block_meta *block;

    if(size <= 0) {
        return NULL;
    }

    if(!base) {
        block = request_space(size, NULL);
        if(!block) {
            return NULL;
        }
        // el primer bloque del heap
        base = block;
    } else {
        struct block_meta *last = base; 
        block = find_free_block_best_fit(&last, size);
        if(!block) {
            block = request_space(size, last);
            if(!block) {
                return NULL;
            }
        } else {
            // el bloque encontrado es lo suficientemente grande, lo marco como ocupado
            block->free = 0; 
            block->magic = 0x12345678;
        }
    }
    // +1 porque el puntero al espacio de datos está justo después del bloque meta
    return (block + 1); 
}

struct block_meta *get_block_ptr(void *ptr)
{
    return (struct block_meta *)ptr - 1;// - 1 para obtener los metadatos del bloque
};

void merge_blocks(struct block_meta *block) {
    //el bloque actual "se come" al siguiente
    block->size += META_SIZE + block->next->size;
    //uso el siguiente del siguiente para asegurarme de enlazar todos los bloques que puedan estar libres
    block->next = block->next->next;
}


void my_free(void *ptr) {
    // TODO: Marcar el bloque como libre.
    // TODO: Fusionar bloques adyacentes (Coalescing).
    if(!ptr) {
        return;
    }
    struct block_meta *block_ptr = get_block_ptr(ptr); 
    assert(block_ptr->free == 0);
    assert(block_ptr->magic == 0x77777777 || block_ptr->magic == 0x12345678);
    block_ptr->free = 1;
    block_ptr->magic = 0x55555555;

    //fusiona los bloques adyacentes libres
    struct block_meta *current = base;
    while (current && current->next) {
        if (current->free && current->next->free) {
            merge_blocks(current);
        } else {
            current = current->next;
        }
    }
}

void *my_calloc(size_t nmemb, size_t size) {
    // TODO: Usar my_malloc y luego memset a 0.
    void *ptr = my_malloc(nmemb * size);
    if (ptr) {
        memset(ptr, 0, nmemb * size);
    }
    return ptr;
}

//para truncar un bloque grande en uno más pequeño y crear un nuevo con el espacio restante
void split_block(struct block_meta *block, size_t size) {
    size_t remaining_size = block->size - size - META_SIZE;
    if (remaining_size >= META_SIZE + 8) 
    {
        //el char * me ayuda a hacer la aritmetica de punteros (ocupa un byte) por lo tanto puedo moverme seguún
        //el tamaño del bloque de datos y el block + 1 me da el puntero al bloque de datos
        struct block_meta *new_block = (struct block_meta *)((char *)(block + 1) + size);
        new_block->size = remaining_size;
        new_block->next = block->next;
        new_block->free = 1;
        new_block->magic = 0x12345678;

        block->size = size;
        block->next = new_block;
        if (new_block->next->free) {
            merge_blocks(new_block);
        }
    }
}

void *my_realloc(void *ptr, size_t size) {

    if(!ptr)
    {
        return my_malloc(size);
    }

    //si el tamaño solicitado es 0, libero el bloque y retorno NULL
    if(size <= 0)
    {
        my_free(ptr);
        return NULL;
    }

    struct  block_meta *block = get_block_ptr(ptr);

    //si el tamaño del bloque al que apunta ptr es menor al del bloque uso split_block para dividirlo 
    if(size < block->size)
    {
        split_block(block, size);
        return ptr;
    }

    //si es mayor, pido un nuevo bloque del tamaño solicitado, 
    //copio los datos del bloque antiguo al nuevo y libero el bloque antiguo
    if(size > block->size)
    {
        void *new_ptr = my_malloc(size);
        if(!new_ptr)
        {
            return NULL;
        }
        memcpy(new_ptr, ptr, block->size);//copia los datos del bloque antiguo al nuevo
        my_free(ptr);
        return new_ptr;
    }
    return ptr;
}

