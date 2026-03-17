#include <unistd.h> // Para sbrk
#include <string.h> // Para memset
#include <assert.h> // Para assert
#include "mm_malloc.h"

// Inicio de la lista enlazada del heap
void *base = NULL;

//buscan el bloque que sea lo más cercano posible al tamaño solicitado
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
    //le pido el espacio necesario para el bloque meta y el bloque de datos
    void *request = sbrk(size + META_SIZE);
    if (request == (void*) - 1)
    {
        return NULL;
    }   
    if(last)
    {
        last->next = block;
    }

    // Inicializo el bloque meta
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
        base = block;// el primer bloque del heap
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
            //l bloque actual "se come" al siguiente
            current->size += META_SIZE + current->next->size;
            //uso el siguiente del siguiente para asegurarme de enlazar todos los bloques que puedan estar libres
            current->next = current->next->next;
        } else {
            current = current->next;
        }
    }
}

void *my_calloc(size_t nmemb, size_t size) {
    // TODO: Usar my_malloc y luego memset a 0.
    (void)nmemb; 
    (void)size;
    return NULL;
}

void *my_realloc(void *ptr, size_t size) {
    // TODO: Redimensionar el bloque o moverlo a uno nuevo.
    (void)ptr;
    (void)size;
    return NULL;
}
