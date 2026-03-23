// Nombre: Jesús Alfonso Guerrero García
// C.I: 30.960.664

#include <unistd.h> // Para sbrk
#include <string.h> // Para memset y memcpy
#include "mm_malloc.h"

// Inicio de la lista enlazada del heap
void *base = NULL;

// Esta función recibe un tamaño size y utiliza sbrk para solicitar al sistema operativo un espacio de size + META_SIZE
// Retorna un apuntador al nuevo bloque o NULL si sbrk falla
block_meta *request_space(size_t size)
{
    void *request = sbrk(size + META_SIZE);

    if (request == (void*)-1) // Si sbrk falla retorna (void*)-1
    {
        return NULL;
    }

    block_meta *new_block = (block_meta*) request;

    new_block->size = size;
    new_block->next = NULL;
    new_block->free = 0; 
    new_block->magic = 0x12345678;

    return new_block;
}

// Recorre toda la lista enlazada del heap buscando bloques libres adyacentes.
// Si encuentra dos bloques libres juntos, los une en un solo bloque libre.
void coalescing()
{
    block_meta *actual_block = (block_meta*) base;

    while (actual_block && actual_block->next)
    {
        if (actual_block->free && actual_block->next->free)
        {
            actual_block->size += actual_block->next->size;
            actual_block->size += META_SIZE; 
            actual_block->next = actual_block->next->next; 
        }
        else // Solo se avanza al siguiente bloque en el caso de que no haya unión (Esto garantiza unir tres o mas bloques libres seguidos)
        {
            actual_block = actual_block->next;
        }
    }
}

// Recibe un bloque de memoria y lo divide en dos de la siguiente manera: 
//      - Un bloque de memoria de size bytes 
//      - Un bloque de memoria libre de tamaño original_block->size - META_SIZE - size
// Si no es posible dividir, solo actualiza el estado del bloque a ocupado
void split(block_meta *original_block, size_t size)
{
    original_block->free = 0; 

    long int new_block_size = original_block->size - META_SIZE - size; 

    if (new_block_size < 1) // No hay espacio suficiente para hacer una división libre de por lo menos un byte
    {
        return; 
    }

    char *aux_ptr = (char*) original_block; //Para moverse por la memoria byte a byte
    block_meta *new_block = (block_meta*) (aux_ptr + META_SIZE + size); 

    new_block->free = 1; 
    new_block->next = original_block->next; // El next del nuevo bloque es el next del bloque original
    new_block->size = (size_t) new_block_size; 

    original_block->next = new_block; // El next del bloque original es el nuevo bloque
    original_block->size = size; 
}

void *my_malloc(size_t size) 
{
    if (size <= 0)
    {
        return NULL; 
    }

    block_meta *block = NULL; 
    block_meta *actual_block = base;
    block_meta *last = NULL; 

    // First-Fit
    while (actual_block)
    {
        if (actual_block->free)
        {
            if (actual_block->size >= size)
            {
                block = actual_block; 
                break; 
            }
        }

        last = actual_block; // Pensado para guardar el último bloque (Su next es NULL)
        actual_block = actual_block->next;
    }

    if (!block)
    {
        block = request_space(size);

        if (!block)
        {
            return NULL; 
        }

        if (!base)
        {
            base = block; // En la primera llamada, el puntero al bloque creado es el base
        }
        else
        {
            last->next = block; // El next del último bloque es el bloque creado
        }
    }
    else
    {
        split(block, size);
    }

    return block + 1; // Asegura que el apuntador retornado va al inicio de los datos y no al inicio del bloque
}

void my_free(void *ptr) 
{
    if (!ptr)
    {
        return; 
    }

    block_meta *block_ptr = (block_meta*) ptr;
    block_ptr--; 
    block_ptr->free = 1; 

    coalescing(); 
}

void *my_calloc(size_t nmemb, size_t size) 
{
    if (nmemb <= 0 || size <= 0)
    {
        return NULL; 
    }

    void* array = my_malloc(nmemb * size);

    if (!array)
    {
        return NULL; 
    }

    memset(array, 0, nmemb * size); 

    return array;
}

void *my_realloc(void *ptr, size_t size) 
{
    if (!ptr)
    {
        return my_malloc(size); // Si ptr es NULL, realloc se comporta exactamente igual que malloc(size)
    } 

    if (size <= 0)
    {
        my_free(ptr); // Si el tamaño es 0, realloc se comporta como un free(ptr) y devuelve NULL
        return NULL; 
    }

    block_meta *block_ptr = (block_meta*) ptr; 
    block_ptr--;

    if (block_ptr->next)
    {
        if (block_ptr->next->free)
        {
            block_ptr->size += block_ptr->next->size;
            block_ptr->size += META_SIZE; 
            block_ptr->next = block_ptr->next->next; 
        }
    }

    if (block_ptr->size >= size) // Si el tamaño del bloque actual es mayor que el solicitado, se truncan los datos haciendo un split
    {
        split(block_ptr, size);
        return ptr; 
    }

    void* new_block = my_malloc(size); 

    if (new_block)
    {
        memcpy(new_block, ptr, block_ptr->size); // Copia los datos desde ptr a new_block
        my_free(ptr); 

        return new_block;
    }

    return NULL;
}
